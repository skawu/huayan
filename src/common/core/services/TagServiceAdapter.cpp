#include "TagServiceAdapter.h"

#include <QDebug>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMetaType>
#include <QSet>

#include "core/services/tagquality.h"

namespace {

// Canonical (domain::tag) and legacy (global) quality enums share identical
// enumerator values, so a static_cast through int is a faithful conversion.
inline huayan::domain::tag::SampleQuality toDomSample(::SampleQuality q)
{
    return static_cast<huayan::domain::tag::SampleQuality>(static_cast<int>(q));
}
inline huayan::domain::tag::TagFreshness toDomFresh(::TagFreshness f)
{
    return static_cast<huayan::domain::tag::TagFreshness>(static_cast<int>(f));
}
inline huayan::domain::tag::TagConnectivity toDomConn(::TagConnectivity c)
{
    return static_cast<huayan::domain::tag::TagConnectivity>(static_cast<int>(c));
}

QString timestampString(const QDateTime& timestamp)
{
    return timestamp.toUTC().toString(Qt::ISODateWithMs);
}

TagQuality parseTagQuality(const QVariantMap& tagObject)
{
    const QVariant quality = tagObject.value(QStringLiteral("quality"));
    if (quality.isValid()) {
        bool ok = false;
        const int numericQuality = quality.toInt(&ok);
        if (ok && numericQuality >= static_cast<int>(TagQuality::Good)
            && numericQuality <= static_cast<int>(TagQuality::Disconnected)) {
            return static_cast<TagQuality>(numericQuality);
        }
        const QString qualityText = quality.toString().trimmed().toLower();
        if (!qualityText.isEmpty()) {
            return tagQualityFromString(qualityText);
        }
    }
    const QString qualityString =
        tagObject.value(QStringLiteral("qualityString")).toString().trimmed().toLower();
    if (!qualityString.isEmpty()) {
        return tagQualityFromString(qualityString);
    }
    return TagQuality::Unknown;
}

}  // namespace

TagServiceAdapter::TagServiceAdapter(huayan::application::tag::ITagQueryService& query,
                                     huayan::application::tag::ITagCommandService& command,
                                     QObject* parent)
    : ITagService(parent)
    , m_query(query)
    , m_command(command)
{
}

TagServiceAdapter::~TagServiceAdapter() = default;

QStringList TagServiceAdapter::allowedDataTypes()
{
    return {QStringLiteral("number"), QStringLiteral("double"), QStringLiteral("float"),
            QStringLiteral("int"),    QStringLiteral("bool"),   QStringLiteral("string"),
            QStringLiteral("array"),  QStringLiteral("object"), QStringLiteral("status")};
}

bool TagServiceAdapter::isValidDataType(const QString& dataType)
{
    return allowedDataTypes().contains(dataType);
}

huayan::domain::tag::TagDataType TagServiceAdapter::mapDataType(const QString& dt) const
{
    if (dt == QStringLiteral("int")) {
        return huayan::domain::tag::TagDataType::Int64;
    }
    if (dt == QStringLiteral("bool")) {
        return huayan::domain::tag::TagDataType::Bool;
    }
    if (dt == QStringLiteral("string") || dt == QStringLiteral("status")
        || dt == QStringLiteral("array") || dt == QStringLiteral("object")) {
        return huayan::domain::tag::TagDataType::String;
    }
    // double / float / number / unknown → Double
    return huayan::domain::tag::TagDataType::Double;
}

huayan::domain::tag::TagValue TagServiceAdapter::toTagValue(const QString& dataType,
                                                          const QVariant& value) const
{
    if (dataType == QStringLiteral("bool")) {
        return value.toBool();
    }
    if (dataType == QStringLiteral("int")) {
        return static_cast<std::int64_t>(value.toLongLong());
    }
    if (dataType == QStringLiteral("double") || dataType == QStringLiteral("float")
        || dataType == QStringLiteral("number")) {
        return value.toDouble();
    }
    if (dataType == QStringLiteral("string") || dataType == QStringLiteral("status")) {
        return value.toString().toStdString();
    }
    // array / object → persist as JSON text (canonical TagValue has no structured type)
    if (value.canConvert<QVariantMap>()) {
        return QJsonDocument(QJsonObject::fromVariantMap(value.toMap()))
            .toJson(QJsonDocument::Compact)
            .toStdString();
    }
    if (value.canConvert<QVariantList>()) {
        return QJsonDocument(QJsonArray::fromVariantList(value.toList()))
            .toJson(QJsonDocument::Compact)
            .toStdString();
    }
    return value.toString().toStdString();
}

QVariant TagServiceAdapter::fromTagValue(const huayan::domain::tag::TagValue& value)
{
    if (std::holds_alternative<bool>(value)) {
        return QVariant(std::get<bool>(value));
    }
    if (std::holds_alternative<std::int64_t>(value)) {
        return QVariant(static_cast<qint64>(std::get<std::int64_t>(value)));
    }
    if (std::holds_alternative<double>(value)) {
        return QVariant(std::get<double>(value));
    }
    if (std::holds_alternative<std::string>(value)) {
        return QVariant(QString::fromStdString(std::get<std::string>(value)));
    }
    return QVariant();
}

QVariant TagServiceAdapter::decodeByName(const QString& name,
                                         const huayan::domain::tag::TagValue& value) const
{
    // The canonical TagValue variant has no map/list type: object/array tags are
    // persisted as JSON text. Reconstruct the legacy QVariantMap/QVariantList on
    // read so nested sourcePath binding (RuntimeDataBridge::readTagValue) and
    // direct consumers keep working exactly as with StaticTagService/MockTagService.
    const QVariant base = fromTagValue(value);
    const QString dataType = m_dataType.value(name);
    if ((dataType == QStringLiteral("object") || dataType == QStringLiteral("array"))
        && base.metaType().id() == QMetaType::QString) {
        QJsonParseError parseError;
        const QJsonDocument document =
            QJsonDocument::fromJson(base.toString().toUtf8(), &parseError);
        if (parseError.error == QJsonParseError::NoError && !document.isNull()) {
            if (dataType == QStringLiteral("array") && document.isArray()) {
                return QVariant(document.array().toVariantList());
            }
            if (dataType == QStringLiteral("object") && document.isObject()) {
                return QVariant(document.object().toVariantMap());
            }
        }
    }
    return base;
}

bool TagServiceAdapter::reload()
{
    if (m_sourcePath.isEmpty()) {
        return false;
    }
    return loadFromFile(m_sourcePath, nullptr);
}

std::chrono::system_clock::time_point TagServiceAdapter::toChrono(const QDateTime& dt)
{
    if (!dt.isValid()) {
        return {};
    }
    return std::chrono::system_clock::time_point(
        std::chrono::milliseconds(dt.toMSecsSinceEpoch()));
}

QVariant TagServiceAdapter::defaultValueForType(const QString& dataType)
{
    if (dataType == QStringLiteral("int")) {
        return 0;
    }
    if (dataType == QStringLiteral("bool")) {
        return false;
    }
    if (dataType == QStringLiteral("string")) {
        return QString();
    }
    if (dataType == QStringLiteral("array")) {
        return QVariantList{};
    }
    if (dataType == QStringLiteral("object")) {
        return QVariantMap{};
    }
    if (dataType == QStringLiteral("status")) {
        return QStringLiteral("unknown");
    }
    return QVariant();
}

QVariant TagServiceAdapter::normalizeValueForType(const QString& dataType, const QVariant& value)
{
    if (dataType == QStringLiteral("int")) {
        return value.toInt();
    }
    if (dataType == QStringLiteral("double") || dataType == QStringLiteral("float")
        || dataType == QStringLiteral("number")) {
        return value.toDouble();
    }
    if (dataType == QStringLiteral("bool")) {
        return value.toBool();
    }
    if (dataType == QStringLiteral("string")) {
        return value.toString();
    }
    if (dataType == QStringLiteral("array")) {
        return value.canConvert<QVariantList>() ? value.toList() : QVariantList{};
    }
    if (dataType == QStringLiteral("object")) {
        return value.canConvert<QVariantMap>() ? value.toMap() : QVariantMap{};
    }
    if (dataType == QStringLiteral("status")) {
        return value.toString();
    }
    return QVariant();
}

bool TagServiceAdapter::registerTag(const QString& name, const QString& dataType)
{
    if (name.isEmpty() || hasTag(name)) {
        return false;
    }
    if (!isValidDataType(dataType)) {
        qWarning("TagServiceAdapter::registerTag: unknown dataType '%s' for tag '%s'",
                 qPrintable(dataType), qPrintable(name));
        return false;
    }

    auto def = huayan::domain::tag::TagDefinition{};
    def.id.value = name.toStdString();
    def.name = name.toStdString();
    def.dataType = mapDataType(dataType);
    def.description = ("Static tag: " + name).toStdString();
    def.source = "static";

    auto snap = huayan::domain::tag::TagSnapshot{};
    snap.definition = def;
    snap.value = toTagValue(dataType, defaultValueForType(dataType));
    snap.sampleQuality = huayan::domain::tag::SampleQuality::Unknown;
    snap.freshness = huayan::domain::tag::TagFreshness::NeverObserved;
    snap.connectivity = huayan::domain::tag::TagConnectivity::Unknown;
    snap.timestamp = toChrono(QDateTime::currentDateTimeUtc());

    if (!m_command.updateSnapshot(snap)) {
        return false;
    }

    m_dataType[name] = dataType;
    m_legacyQuality[name] = TagQuality::Unknown;
    m_sequence[name] = 0;
    m_isValid[name] = true;
    m_lastUpdate[name] = QDateTime::currentDateTimeUtc();

    emit tagAdded(name);
    emit tagValueChanged(name, defaultValueForType(dataType));
    return true;
}

bool TagServiceAdapter::updateTagValue(const QString& name, const QVariant& value)
{
    auto snap = m_query.findById(name.toStdString());
    if (!snap) {
        return false;
    }
    auto s = *snap;
    s.value = toTagValue(m_dataType.value(name, QStringLiteral("double")), value);
    s.sampleQuality = huayan::domain::tag::SampleQuality::Good;
    s.freshness = huayan::domain::tag::TagFreshness::Fresh;
    s.connectivity = huayan::domain::tag::TagConnectivity::Connected;
    s.timestamp = toChrono(QDateTime::currentDateTimeUtc());
    if (!m_command.updateSnapshot(s)) {
        return false;
    }

    const TagQuality oldQuality = m_legacyQuality.value(name, TagQuality::Unknown);
    m_legacyQuality[name] = TagQuality::Good;
    m_sequence[name]++;
    m_lastUpdate[name] = QDateTime::currentDateTimeUtc();

    const QVariant emitted = decodeByName(name, s.value);
    emit tagValueChanged(name, emitted);
    if (oldQuality != TagQuality::Good) {
        emit tagQualityChanged(name, TagQuality::Good, tagQualityToString(TagQuality::Good));
    }
    return true;
}

bool TagServiceAdapter::updateTagValueWithQuality(const QString& name, const QVariant& value,
                                                 TagQuality quality)
{
    return updateTagSample(name, value, quality, 0, QString());
}

bool TagServiceAdapter::updateTagSample(const QString& name, const QVariant& value,
                                       TagQuality quality, qint64 timestampMs,
                                       const QString& source)
{
    auto snap = m_query.findById(name.toStdString());
    if (!snap) {
        return false;
    }
    auto s = *snap;
    s.value = toTagValue(m_dataType.value(name, QStringLiteral("double")), value);
    s.sampleQuality = toDomSample(sampleQualityFromLegacy(quality));
    // StaticTagService parity: a legacy sample-quality update supersedes the
    // canonical axes in the presentation view (its sequence bump invalidates
    // them), so freshness/connectivity are derived from the legacy quality
    // exactly as StaticTagService::legacyPresentationQuality does.
    s.freshness = (quality == TagQuality::Stale)
                      ? huayan::domain::tag::TagFreshness::Stale
                      : huayan::domain::tag::TagFreshness::Fresh;
    s.connectivity = (quality == TagQuality::Disconnected)
                         ? huayan::domain::tag::TagConnectivity::Disconnected
                         : huayan::domain::tag::TagConnectivity::Unknown;
    s.timestamp = toChrono(timestampMs > 0
                               ? QDateTime::fromMSecsSinceEpoch(timestampMs, Qt::UTC)
                               : QDateTime::currentDateTimeUtc());
    if (!source.isEmpty()) {
        s.definition.source = source.toStdString();
    }
    if (!m_command.updateSnapshot(s)) {
        return false;
    }

    const TagQuality oldQuality = m_legacyQuality.value(name, TagQuality::Unknown);
    m_legacyQuality[name] = quality;
    m_sequence[name]++;
    m_lastUpdate[name] = QDateTime::currentDateTimeUtc();

    const QVariant emitted = decodeByName(name, s.value);
    emit tagValueChanged(name, emitted);
    if (oldQuality != quality) {
        emit tagQualityChanged(name, quality, tagQualityToString(quality));
    }
    return true;
}

bool TagServiceAdapter::updateRuntimeSample(const QString& name, const QVariant& value,
                                           SampleQuality quality, qint64 timestampMs,
                                           const QString& source)
{
    auto snap = m_query.findById(name.toStdString());
    if (!snap) {
        return false;
    }
    auto s = *snap;
    s.value = toTagValue(m_dataType.value(name, QStringLiteral("double")), value);
    s.sampleQuality = toDomSample(quality);
    s.freshness = huayan::domain::tag::TagFreshness::Fresh;
    s.connectivity = huayan::domain::tag::TagConnectivity::Connected;
    s.timestamp = toChrono(timestampMs > 0
                               ? QDateTime::fromMSecsSinceEpoch(timestampMs, Qt::UTC)
                               : QDateTime::currentDateTimeUtc());
    if (!source.isEmpty()) {
        s.definition.source = source.toStdString();
    }
    if (!m_command.updateSnapshot(s)) {
        return false;
    }

    const TagQuality projection = presentationTagQuality(quality, TagFreshness::Fresh,
                                                         TagConnectivity::Connected);
    const TagQuality oldQuality = m_legacyQuality.value(name, TagQuality::Unknown);
    m_legacyQuality[name] = projection;
    m_sequence[name]++;
    m_lastUpdate[name] = QDateTime::currentDateTimeUtc();
    m_sourceTimestamp[name] = timestampMs > 0
                                  ? QDateTime::fromMSecsSinceEpoch(timestampMs, Qt::UTC)
                                  : QDateTime();
    m_receivedAt[name] = QDateTime::currentDateTimeUtc();

    const QVariant emitted = decodeByName(name, s.value);
    emit tagValueChanged(name, emitted);
    if (oldQuality != projection) {
        emit tagQualityChanged(name, projection, tagQualityToString(projection));
    }
    emit tagRuntimeStateChanged(name);
    return true;
}

bool TagServiceAdapter::updateTagFreshness(const QString& name, TagFreshness freshness)
{
    auto snap = m_query.findById(name.toStdString());
    if (!snap) {
        return false;
    }
    auto s = *snap;
    s.freshness = toDomFresh(freshness);
    if (!m_command.updateSnapshot(s)) {
        return false;
    }

    const TagQuality projection = presentationTagQuality(
        static_cast<::SampleQuality>(static_cast<int>(s.sampleQuality)), freshness,
        static_cast<::TagConnectivity>(static_cast<int>(s.connectivity)));
    const TagQuality oldQuality = m_legacyQuality.value(name, TagQuality::Unknown);
    m_legacyQuality[name] = projection;
    emit tagRuntimeStateChanged(name);
    if (oldQuality != projection) {
        emit tagQualityChanged(name, projection, tagQualityToString(projection));
    }
    return true;
}

bool TagServiceAdapter::updateTagConnectivity(const QString& name, TagConnectivity connectivity)
{
    auto snap = m_query.findById(name.toStdString());
    if (!snap) {
        return false;
    }
    auto s = *snap;
    s.connectivity = toDomConn(connectivity);
    if (!m_command.updateSnapshot(s)) {
        return false;
    }

    const TagQuality projection = presentationTagQuality(
        static_cast<::SampleQuality>(static_cast<int>(s.sampleQuality)),
        static_cast<::TagFreshness>(static_cast<int>(s.freshness)), connectivity);
    const TagQuality oldQuality = m_legacyQuality.value(name, TagQuality::Unknown);
    m_legacyQuality[name] = projection;
    emit tagRuntimeStateChanged(name);
    if (oldQuality != projection) {
        emit tagQualityChanged(name, projection, tagQualityToString(projection));
    }
    return true;
}

bool TagServiceAdapter::updateTagQuality(const QString& name, TagQuality quality)
{
    auto snap = m_query.findById(name.toStdString());
    if (!snap) {
        return false;
    }
    auto s = *snap;
    s.sampleQuality = toDomSample(sampleQualityFromLegacy(quality));
    // StaticTagService parity: a legacy quality update supersedes the canonical
    // axes in the presentation view, so freshness/connectivity are derived from
    // the legacy quality (Stale ⇒ stale freshness; Disconnected ⇒ disconnected).
    s.freshness = (quality == TagQuality::Stale)
                      ? huayan::domain::tag::TagFreshness::Stale
                      : huayan::domain::tag::TagFreshness::Fresh;
    s.connectivity = (quality == TagQuality::Disconnected)
                         ? huayan::domain::tag::TagConnectivity::Disconnected
                         : huayan::domain::tag::TagConnectivity::Unknown;
    if (!m_command.updateSnapshot(s)) {
        return false;
    }

    const TagQuality oldQuality = m_legacyQuality.value(name, TagQuality::Unknown);
    m_legacyQuality[name] = quality;
    m_sequence[name]++;
    m_lastUpdate[name] = QDateTime::currentDateTimeUtc();
    if (oldQuality != quality) {
        emit tagQualityChanged(name, quality, tagQualityToString(quality));
    }
    return true;
}

QVariant TagServiceAdapter::getTagValue(const QString& name) const
{
    auto snap = m_query.findById(name.toStdString());
    if (!snap) {
        return QVariant();
    }
    return decodeByName(name, snap->value);
}

QString TagServiceAdapter::getTagQuality(const QString& name) const
{
    return m_legacyQuality.contains(name)
               ? QString::number(static_cast<int>(m_legacyQuality.value(name)))
               : QString();
}

QVariantMap TagServiceAdapter::getTagInfo(const QString& name) const
{
    QVariantMap info;
    auto snap = m_query.findById(name.toStdString());
    if (!snap) {
        return info;
    }
    const QDateTime lastUpd = m_lastUpdate.value(name, QDateTime());
    info[QStringLiteral("name")] = name;
    info[QStringLiteral("value")] = decodeByName(name, snap->value);
    info[QStringLiteral("dataType")] = m_dataType.value(name, QStringLiteral("double"));
    info[QStringLiteral("lastUpdate")] = lastUpd;
    info[QStringLiteral("timestamp")] = timestampString(lastUpd);
    info[QStringLiteral("isValid")] = m_isValid.value(name, true);
    const TagQuality q = m_legacyQuality.value(name, TagQuality::Unknown);
    info[QStringLiteral("quality")] = static_cast<int>(q);
    info[QStringLiteral("qualityString")] = tagQualityToString(q);
    info[QStringLiteral("qualityState")] = tagQualityState(q);
    info[QStringLiteral("stale")] = (q == TagQuality::Stale);
    info[QStringLiteral("offline")] = (q == TagQuality::Disconnected);
    info[QStringLiteral("source")] = QString::fromStdString(snap->definition.source);
    info[QStringLiteral("sequence")] = QVariant::fromValue<qulonglong>(m_sequence.value(name, 0));
    info[QStringLiteral("description")] = QString::fromStdString(snap->definition.description);
    return info;
}

QVariantMap TagServiceAdapter::getTagCurrentState(const QString& name) const
{
    QVariantMap state = getTagInfo(name);
    auto snap = m_query.findById(name.toStdString());
    if (!snap) {
        return state;
    }

    const bool neverObserved = (m_sequence.value(name, 0) == 0);
    state[QStringLiteral("observation")] =
        neverObserved ? QStringLiteral("never-observed") : QStringLiteral("observed");
    state[QStringLiteral("sampleQuality")] = QString::fromUtf8(
        huayan::domain::tag::toString(snap->sampleQuality).data(),
        static_cast<int>(huayan::domain::tag::toString(snap->sampleQuality).size()));
    state[QStringLiteral("freshness")] = QString::fromUtf8(
        huayan::domain::tag::toString(snap->freshness).data(),
        static_cast<int>(huayan::domain::tag::toString(snap->freshness).size()));
    state[QStringLiteral("connectivity")] = QString::fromUtf8(
        huayan::domain::tag::toString(snap->connectivity).data(),
        static_cast<int>(huayan::domain::tag::toString(snap->connectivity).size()));
    state[QStringLiteral("sourceTimestamp")] = m_sourceTimestamp.value(name, QDateTime());
    state[QStringLiteral("receivedAt")] = m_receivedAt.value(name, QDateTime());
    const TagQuality projection = m_legacyQuality.value(name, TagQuality::Unknown);
    state[QStringLiteral("qualityString")] = tagQualityToString(projection);
    state[QStringLiteral("qualityState")] = tagQualityState(projection);
    state[QStringLiteral("stale")] = (snap->freshness == huayan::domain::tag::TagFreshness::Stale);
    state[QStringLiteral("offline")] =
        (snap->connectivity == huayan::domain::tag::TagConnectivity::Disconnected
         || snap->connectivity == huayan::domain::tag::TagConnectivity::Error);
    return state;
}

bool TagServiceAdapter::hasTag(const QString& name) const
{
    return m_query.findById(name.toStdString()).has_value();
}

QStringList TagServiceAdapter::getAllTags() const
{
    // Enumerate from the adapter's own registration bookkeeping rather than the
    // store port (ITagQueryService exposes only findById), keeping a single source
    // of truth for the tag set this adapter owns.
    return m_dataType.keys();
}

bool TagServiceAdapter::loadFromVariantList(const QVariantList& tags, QString* errorMessage)
{
    struct Entry {
        QString name;
        QString dataType;
        QVariant value;
        TagQuality quality;
        QString description;
        bool isValid;
        QString source;
        quint64 sequence;
    };

    QList<Entry> parsed;
    parsed.reserve(tags.size());
    for (qsizetype index = 0; index < tags.size(); ++index) {
        const QVariantMap tagObject = tags.at(index).toMap();
        const QString name = tagObject.value(QStringLiteral("name")).toString().trimmed();
        if (name.isEmpty()) {
            if (errorMessage) {
                *errorMessage =
                    QString("Tag entry at index %1 is missing a valid name.").arg(index);
            }
            return false;
        }
        const QString dataType =
            tagObject.value(QStringLiteral("dataType"), QStringLiteral("double")).toString();
        if (!isValidDataType(dataType)) {
            if (errorMessage) {
                *errorMessage = QString("Tag entry at index %1 has unknown dataType '%2'.")
                                   .arg(index)
                                   .arg(dataType);
            }
            return false;
        }
        Entry entry;
        entry.name = name;
        entry.dataType = dataType;
        entry.description = tagObject.value(QStringLiteral("description")).toString();
        entry.isValid = tagObject.value(QStringLiteral("isValid"), true).toBool();
        entry.source = tagObject.value(QStringLiteral("source"), QStringLiteral("static")).toString();
        entry.sequence = tagObject.value(QStringLiteral("sequence"), 0).toULongLong();
        entry.quality = parseTagQuality(tagObject);
        const QVariant raw = tagObject.contains(QStringLiteral("value"))
                                 ? tagObject.value(QStringLiteral("value"))
                                 : defaultValueForType(dataType);
        entry.value = normalizeValueForType(dataType, raw);
        parsed.append(entry);
    }

    QSet<QString> seen;
    for (const auto& entry : parsed) {
        if (seen.contains(entry.name)) {
            if (errorMessage) {
                *errorMessage = QString("Duplicate tag name found: '%1'.").arg(entry.name);
            }
            return false;
        }
        seen.insert(entry.name);
    }

    const QStringList oldNames = getAllTags();
    for (const QString& oldName : oldNames) {
        if (!seen.contains(oldName)) {
            emit tagRemoved(oldName);
        }
    }

    for (const auto& entry : parsed) {
        auto def = huayan::domain::tag::TagDefinition{};
        def.id.value = entry.name.toStdString();
        def.name = entry.name.toStdString();
        def.dataType = mapDataType(entry.dataType);
        def.description = entry.description.toStdString();
        def.source = entry.source.toStdString();

        auto snap = huayan::domain::tag::TagSnapshot{};
        snap.definition = def;
        snap.value = toTagValue(entry.dataType, entry.value);
        snap.sampleQuality = toDomSample(sampleQualityFromLegacy(entry.quality));
        snap.freshness = (entry.quality == TagQuality::Stale)
                             ? huayan::domain::tag::TagFreshness::Stale
                             : (entry.sequence == 0 ? huayan::domain::tag::TagFreshness::NeverObserved
                                                    : huayan::domain::tag::TagFreshness::Fresh);
        snap.connectivity = (entry.quality == TagQuality::Disconnected)
                                ? huayan::domain::tag::TagConnectivity::Disconnected
                                : huayan::domain::tag::TagConnectivity::Unknown;
        snap.timestamp = toChrono(QDateTime::currentDateTimeUtc());

        // Fail closed: if the authoritative store rejects the snapshot, do not
        // register the tag in local lookup tables or announce it as loaded.
        if (!m_command.updateSnapshot(snap)) {
            if (errorMessage) {
                *errorMessage = QString("Failed to persist tag '%1'.").arg(entry.name);
            }
            return false;
        }
        m_dataType[entry.name] = entry.dataType;
        m_legacyQuality[entry.name] = entry.quality;
        m_sequence[entry.name] = entry.sequence;
        m_isValid[entry.name] = entry.isValid;
        m_lastUpdate[entry.name] = QDateTime::currentDateTimeUtc();

        emit tagAdded(entry.name);
        emit tagValueChanged(entry.name, decodeByName(entry.name, snap.value));
    }
    return true;
}

bool TagServiceAdapter::loadFromFile(const QString& filePath, QString* errorMessage)
{
    QFile file(filePath);
    if (!file.exists()) {
        if (errorMessage) {
            *errorMessage = QString("Tag source file does not exist: %1").arg(filePath);
        }
        return false;
    }
    if (!file.open(QIODevice::ReadOnly)) {
        if (errorMessage) {
            *errorMessage = QString("Failed to open tag source file: %1").arg(file.errorString());
        }
        return false;
    }

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError) {
        if (errorMessage) {
            *errorMessage =
                QString("Failed to parse tag source JSON: %1").arg(parseError.errorString());
        }
        return false;
    }

    QJsonArray tagArray;
    if (document.isArray()) {
        tagArray = document.array();
    } else if (document.isObject()) {
        const QJsonObject rootObject = document.object();
        if (!rootObject.value("tags").isArray()) {
            if (errorMessage) {
                *errorMessage = QStringLiteral("Tag source JSON must contain a 'tags' array.");
            }
            return false;
        }
        tagArray = rootObject.value("tags").toArray();
    } else {
        if (errorMessage) {
            *errorMessage = QStringLiteral("Tag source JSON must be an object or array.");
        }
        return false;
    }

    QVariantList variantTags;
    variantTags.reserve(tagArray.size());
    for (const QJsonValue& tagValue : tagArray) {
        variantTags.append(tagValue.toObject().toVariantMap());
    }
    const bool loaded = loadFromVariantList(variantTags, errorMessage);
    if (loaded) {
        m_sourcePath = filePath;
    }
    return loaded;
}

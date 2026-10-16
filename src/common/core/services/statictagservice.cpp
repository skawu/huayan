#include "statictagservice.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

namespace {

QString timestampString(const QDateTime &timestamp)
{
    return timestamp.toUTC().toString(Qt::ISODateWithMs);
}

TagQuality parseTagQuality(const QVariantMap &tagObject)
{
    const QVariant quality = tagObject.value(QStringLiteral("quality"));
    if (quality.isValid()) {
        bool ok = false;
        const int numericQuality = quality.toInt(&ok);
        if (ok
            && numericQuality >= static_cast<int>(TagQuality::Good)
            && numericQuality <= static_cast<int>(TagQuality::Disconnected)) {
            return static_cast<TagQuality>(numericQuality);
        }

        const QString qualityText = quality.toString().trimmed().toLower();
        if (!qualityText.isEmpty()) {
            return tagQualityFromString(qualityText);
        }
    }

    const QString qualityString = tagObject.value(QStringLiteral("qualityString")).toString().trimmed().toLower();
    if (!qualityString.isEmpty()) {
        return tagQualityFromString(qualityString);
    }

    return TagQuality::Unknown;
}

} // namespace

QStringList StaticTagService::allowedDataTypes()
{
    return {
        QStringLiteral("number"),
        QStringLiteral("double"),
        QStringLiteral("float"),
        QStringLiteral("int"),
        QStringLiteral("bool"),
        QStringLiteral("string"),
        QStringLiteral("array"),
        QStringLiteral("object"),
        QStringLiteral("status")
    };
}

bool StaticTagService::isValidDataType(const QString &dataType)
{
    return allowedDataTypes().contains(dataType);
}

StaticTagService::StaticTagService(QObject *parent)
    : ITagService(parent)
{
}

StaticTagService::~StaticTagService() = default;

bool StaticTagService::registerTag(const QString &name, const QString &dataType)
{
    if (name.isEmpty() || m_tags.contains(name)) {
        return false;
    }

    if (!isValidDataType(dataType)) {
        qWarning("StaticTagService::registerTag: unknown dataType '%s' for tag '%s'",
                 qPrintable(dataType), qPrintable(name));
        return false;
    }

    TagInfo info;
    info.name = name;
    info.dataType = dataType;
    info.value = defaultValueForType(dataType);
    info.lastUpdate = QDateTime::currentDateTimeUtc();
    info.isValid = true;
    info.description = QString("Static tag: %1").arg(name);
    info.source = QStringLiteral("static");
    info.sequence = 0;

    m_tags.insert(name, info);
    emit tagAdded(name);
    emit tagValueChanged(name, info.value);
    return true;
}

bool StaticTagService::updateTagValue(const QString &name, const QVariant &value)
{
    auto it = m_tags.find(name);
    if (it == m_tags.end()) {
        return false;
    }

    const TagQuality oldQuality = it->quality;
    it->value = normalizeValueForType(it->dataType, value);
    it->lastUpdate = QDateTime::currentDateTimeUtc();
    it->quality = TagQuality::Good;
    ++it->sequence;
    emit tagValueChanged(name, it->value);
    if (oldQuality != it->quality) {
        emit tagQualityChanged(name, it->quality, tagQualityToString(it->quality));
    }
    return true;
}

bool StaticTagService::updateTagValueWithQuality(const QString &name, const QVariant &value, TagQuality quality)
{
    // 兼容入口：无样本时间戳/来源 ⇒ 由 updateTagSample 以接收时刻与本服务默认来源补齐。
    return updateTagSample(name, value, quality, 0, QString());
}

bool StaticTagService::updateTagSample(const QString &name, const QVariant &value,
                                       TagQuality quality, qint64 timestampMs,
                                       const QString &source)
{
    auto it = m_tags.find(name);
    if (it == m_tags.end()) return false;
    const TagQuality oldQuality = it->quality;
    it->value = normalizeValueForType(it->dataType, value);
    it->quality = quality;
    // TD-08 / #2715：样本时间戳必须保真；timestampMs<=0 表示调用方未提供 ⇒ 退回接收时刻。
    it->lastUpdate = timestampMs > 0
        ? QDateTime::fromMSecsSinceEpoch(timestampMs, Qt::UTC)
        : QDateTime::currentDateTimeUtc();
    if (!source.isEmpty()) {
        it->source = source;
    }
    ++it->sequence;
    emit tagValueChanged(name, it->value);
    if (oldQuality != it->quality) {
        emit tagQualityChanged(name, it->quality, tagQualityToString(it->quality));
    }
    return true;
}

bool StaticTagService::updateTagQuality(const QString &name, TagQuality quality)
{
    auto it = m_tags.find(name);
    if (it == m_tags.end()) return false;
    if (it->quality == quality) return true;
    it->quality = quality;
    it->lastUpdate = QDateTime::currentDateTimeUtc();
    ++it->sequence;
    emit tagQualityChanged(name, it->quality, tagQualityToString(it->quality));
    return true;
}

QString StaticTagService::getTagQuality(const QString &name) const
{
    auto it = m_tags.find(name);
    return (it != m_tags.end()) ? QString::number(static_cast<int>(it->quality)) : QString();
}

QVariant StaticTagService::getTagValue(const QString &name) const
{
    return m_tags.contains(name) ? m_tags.value(name).value : QVariant();
}

// #1438: Canonical Runtime state is owned by this TagService. The legacy
// TagInfo cache remains a compatibility projection, never an independent
// authority for SampleQuality, Freshness or Connectivity.
QVariantMap StaticTagService::getTagCurrentState(const QString &name) const
{
    QVariantMap info = getTagInfo(name);
    if (info.isEmpty()) return info;

    const bool observed = m_canonicalSequence.contains(name);
    const SampleQuality sample = m_sampleQuality.value(name, SampleQuality::Unknown);
    const TagFreshness freshness = m_freshness.value(name, TagFreshness::NeverObserved);
    const TagConnectivity connectivity = m_connectivity.value(name, TagConnectivity::Unknown);
    info.insert(QStringLiteral("sampleQuality"), sampleQualityToString(sample));
    info.insert(QStringLiteral("freshness"), tagFreshnessToString(freshness));
    info.insert(QStringLiteral("connectivity"), tagConnectivityToString(connectivity));
    info.insert(QStringLiteral("observation"),
                observed ? QStringLiteral("observed") : QStringLiteral("never-observed"));
    info.insert(QStringLiteral("sourceTimestamp"),
                m_sourceTimestamp.contains(name)
                    ? timestampString(m_sourceTimestamp.value(name)) : QString{});
    info.insert(QStringLiteral("receivedAt"),
                m_receivedAt.contains(name)
                    ? timestampString(m_receivedAt.value(name)) : QString{});
    info.insert(QStringLiteral("quality"),
                static_cast<int>(observed
                    ? presentationTagQuality(sample, freshness, connectivity)
                    : TagQuality::Unknown));
    info.insert(QStringLiteral("qualityString"),
                tagQualityToString(observed
                    ? presentationTagQuality(sample, freshness, connectivity)
                    : TagQuality::Unknown));
    return info;
}

TagQuality StaticTagService::legacyPresentationQuality(const QString &name) const
{
    if (!m_tags.contains(name)) return TagQuality::Unknown;
    if (!m_canonicalSequence.contains(name)) return m_tags.value(name).quality;
    return presentationTagQuality(m_sampleQuality.value(name, SampleQuality::Unknown),
                                  m_freshness.value(name, TagFreshness::NeverObserved),
                                  m_connectivity.value(name, TagConnectivity::Unknown));
}

TagQuality StaticTagService::refreshLegacyProjection(const QString &name)
{
    auto it = m_tags.find(name);
    if (it == m_tags.end()) return TagQuality::Unknown;
    const TagQuality projected = legacyPresentationQuality(name);
    const TagQuality before = it->quality;
    it->quality = projected;
    if (before != projected)
        emit tagQualityChanged(name, projected, tagQualityToString(projected));
    emit tagRuntimeStateChanged(name);
    return projected;
}

bool StaticTagService::canonicalStateCurrent(const QString &name,
                                             quint64 sequence) const
{
    return m_tags.contains(name)
        && m_canonicalSequence.contains(name)
        && m_canonicalSequence.value(name) == sequence;
}

bool StaticTagService::updateRuntimeSample(const QString &name,
                                           const QVariant &value,
                                           SampleQuality quality,
                                           qint64 timestampMs,
                                           const QString &source)
{
    auto it = m_tags.find(name);
    if (it == m_tags.end() || !it->isValid) return false;

    // Bad quality must not replace the previous accepted measurement with
    // the transport parser's default 0. Uncertain remains an explicitly
    // received sample but never displays as Good.
    const bool hasUsableValue =
        quality == SampleQuality::Good || quality == SampleQuality::Uncertain;
    const bool hadUsableValue =
        m_freshness.value(name, TagFreshness::NeverObserved)
            != TagFreshness::NeverObserved;
    if (hasUsableValue)
        it->value = normalizeValueForType(it->dataType, value);
    if (!source.isEmpty()) it->source = source;

    const QDateTime received = QDateTime::currentDateTimeUtc();
    // Runtime transport timestamp may be Unix seconds (wire) or milliseconds
    // (domain). Preserve that distinction when accepting source provenance.
    const qint64 sourceMilliseconds =
        timestampMs > 0 && timestampMs < 100000000000LL
            ? timestampMs * 1000 : timestampMs;
    const QDateTime sourceTime = sourceMilliseconds > 0
        ? QDateTime::fromMSecsSinceEpoch(sourceMilliseconds, Qt::UTC) : received;
    it->lastUpdate = received;
    m_sourceTimestamp[name] = sourceTime;
    m_receivedAt[name] = received;
    m_sampleQuality[name] = quality;
    m_freshness[name] = hasUsableValue
        ? TagFreshness::Fresh
        : (hadUsableValue ? TagFreshness::Stale : TagFreshness::NeverObserved);
    ++it->sequence;
    m_canonicalSequence[name] = it->sequence;
    if (hasUsableValue)
        emit tagValueChanged(name, it->value);
    refreshLegacyProjection(name);
    return true;
}

bool StaticTagService::updateTagFreshness(const QString &name,
                                          TagFreshness freshness)
{
    if (!m_tags.contains(name)) return false;
    if (freshness == TagFreshness::Fresh
        && !m_canonicalSequence.contains(name)) return false;
    // A transport reconnect cannot invent a Fresh sample: only an accepted
    // updateRuntimeSample may set that value.
    if (freshness == TagFreshness::Fresh
        && m_freshness.value(name, TagFreshness::NeverObserved)
               != TagFreshness::Fresh) return false;
    if (m_freshness.value(name, TagFreshness::NeverObserved) == freshness)
        return true;
    m_freshness[name] = freshness;
    refreshLegacyProjection(name);
    return true;
}

bool StaticTagService::updateTagConnectivity(
    const QString &name, TagConnectivity connectivity)
{
    if (!m_tags.contains(name)) return false;
    if (m_connectivity.value(name, TagConnectivity::Unknown) == connectivity)
        return true;
    m_connectivity[name] = connectivity;
    refreshLegacyProjection(name);
    return true;
}

QVariantMap StaticTagService::getTagInfo(const QString &name) const
{
    QVariantMap info;
    const auto it = m_tags.constFind(name);
    if (it == m_tags.constEnd()) {
        return info;
    }

    info["name"] = it->name;
    info["value"] = it->value;
    info["dataType"] = it->dataType;
    info["lastUpdate"] = it->lastUpdate;
    info["timestamp"] = timestampString(it->lastUpdate);
    info["isValid"] = it->isValid;
    info["quality"] = static_cast<int>(it->quality);
    info["qualityString"] = tagQualityToString(it->quality);
    info["qualityState"] = tagQualityState(it->quality);
    info["stale"] = it->quality == TagQuality::Stale;
    info["offline"] = it->quality == TagQuality::Disconnected;
    info["source"] = it->source;
    info["sequence"] = QVariant::fromValue<qulonglong>(it->sequence);
    info["description"] = it->description;
    return info;
}

bool StaticTagService::hasTag(const QString &name) const
{
    return m_tags.contains(name);
}

QStringList StaticTagService::getAllTags() const
{
    return QStringList(m_tags.keys());
}

bool StaticTagService::loadFromFile(const QString &filePath, QString *errorMessage)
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
            *errorMessage = QString("Failed to parse tag source JSON: %1").arg(parseError.errorString());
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
    for (const QJsonValue &tagValue : tagArray) {
        variantTags.append(tagValue.toObject().toVariantMap());
    }

    if (!loadFromVariantList(variantTags, errorMessage)) {
        return false;
    }

    m_sourcePath = filePath;
    return true;
}

bool StaticTagService::loadFromVariantList(const QVariantList &tags, QString *errorMessage)
{
    QList<TagInfo> parsedTags;
    parsedTags.reserve(tags.size());

    for (qsizetype index = 0; index < tags.size(); ++index) {
        const QVariantMap tagObject = tags.at(index).toMap();
        const QString name = tagObject.value("name").toString().trimmed();
        if (name.isEmpty()) {
            if (errorMessage) {
                *errorMessage = QString("Tag entry at index %1 is missing a valid name.").arg(index);
            }
            return false;
        }

        const QString dataType = tagObject.value("dataType", QStringLiteral("double")).toString();
        if (!isValidDataType(dataType)) {
            if (errorMessage) {
                *errorMessage = QString("Tag entry at index %1 has unknown dataType '%2'.")
                    .arg(index).arg(dataType);
            }
            return false;
        }

        TagInfo info;
        info.name = name;
        info.dataType = dataType;
        info.description = tagObject.value("description").toString();
        info.isValid = tagObject.value("isValid", true).toBool();
        info.source = tagObject.value("source", QStringLiteral("static")).toString();
        info.sequence = tagObject.value("sequence", 0).toULongLong();
        info.lastUpdate = QDateTime::currentDateTimeUtc();
        info.quality = parseTagQuality(tagObject);
        const QVariant rawValue = tagObject.contains("value")
            ? tagObject.value("value")
            : defaultValueForType(info.dataType);
        info.value = normalizeValueForType(info.dataType, rawValue);
        parsedTags.append(info);
    }

    QString conflictName;
    if (!replaceTags(parsedTags, &conflictName)) {
        if (errorMessage) {
            if (!conflictName.isEmpty()) {
                *errorMessage = QString("Duplicate tag name found: '%1'.").arg(conflictName);
            } else {
                *errorMessage = QStringLiteral("Tag source contains duplicate tag names.");
            }
        }
        return false;
    }

    return true;
}

bool StaticTagService::reload()
{
    if (m_sourcePath.isEmpty()) {
        return false;
    }

    QString errorMessage;
    return loadFromFile(m_sourcePath, &errorMessage);
}

QString StaticTagService::sourcePath() const
{
    return m_sourcePath;
}

QVariant StaticTagService::convertValue(const QString &dataType, const QJsonValue &value) const
{
    if (dataType == "int") {
        return value.toInt();
    }
    if (dataType == "bool") {
        return value.toBool();
    }
    if (dataType == "string") {
        return value.toString();
    }
    if (dataType == "double" || dataType == "float" || dataType == "number") {
        return value.toDouble();
    }
    return value.toVariant();
}

QVariant StaticTagService::defaultValueForType(const QString &dataType) const
{
    if (dataType == "int") {
        return 0;
    }
    if (dataType == "bool") {
        return false;
    }
    if (dataType == "string") {
        return QString();
    }
    if (dataType == "array") {
        return QVariantList{};
    }
    if (dataType == "object") {
        return QVariantMap{};
    }
    if (dataType == "status") {
        return QStringLiteral("unknown");
    }
    return QVariant();
}

QVariant StaticTagService::normalizeValueForType(const QString &dataType, const QVariant &value) const
{
    if (dataType == "int") {
        return value.toInt();
    }
    if (dataType == "double" || dataType == "float" || dataType == "number") {
        return value.toDouble();
    }
    if (dataType == "bool") {
        return value.toBool();
    }
    if (dataType == "string") {
        return value.toString();
    }
    if (dataType == "array") {
        return value.canConvert<QVariantList>() ? value.toList() : QVariantList{};
    }
    if (dataType == "object") {
        return value.canConvert<QVariantMap>() ? value.toMap() : QVariantMap{};
    }
    if (dataType == "status") {
        return value.toString();
    }
    return QVariant();
}

bool StaticTagService::replaceTags(const QList<TagInfo> &tags, QString *conflictName)
{
    QMap<QString, TagInfo> replacement;
    for (const TagInfo &tag : tags) {
        if (replacement.contains(tag.name)) {
            if (conflictName) {
                *conflictName = tag.name;
            }
            return false;
        }
        replacement.insert(tag.name, tag);
    }

    const QStringList oldNames = m_tags.keys();
    const QStringList newNames = replacement.keys();

    for (const QString &oldName : oldNames) {
        if (!replacement.contains(oldName)) {
            emit tagRemoved(oldName);
        }
    }

    m_tags = replacement;

    for (const QString &name : newNames) {
        emit tagAdded(name);
        emit tagValueChanged(name, m_tags.value(name).value);
    }

    return true;
}

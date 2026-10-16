#include "mocktagservice.h"

#include <QDebug>
#include <QRandomGenerator>

namespace {

QString timestampString(const QDateTime &timestamp)
{
    return timestamp.isValid()
        ? timestamp.toUTC().toString(Qt::ISODateWithMs)
        : QString();
}

} // namespace

MockTagService::MockTagService(QObject *parent, bool autoSimulate)
    : ITagService(parent)
    , m_simulationTimer(new QTimer(this))
{
    m_simulationTimer->setInterval(1000);
    connect(m_simulationTimer, &QTimer::timeout, this, &MockTagService::simulateDataUpdate);
    if (autoSimulate)
        m_simulationTimer->start();

    registerTag("temperature", "double");
    registerTag("pressure", "double");
    registerTag("flow_rate", "double");
    registerTag("motor_status", "string");
    registerTag("valve_position", "int");

    qDebug() << "MockTagService initialized with" << m_tags.size() << "tags";
}

MockTagService::~MockTagService()
{
    m_simulationTimer->stop();
}

bool MockTagService::registerTag(const QString &name, const QString &dataType)
{
    if (m_tags.contains(name)) {
        qDebug() << "Tag already exists:" << name;
        return false;
    }

    TagInfo info;
    info.name = name;
    info.dataType = dataType;
    info.isValid = true;
    info.sampleQuality = SampleQuality::Unknown;
    info.freshness = TagFreshness::NeverObserved;
    info.connectivity = TagConnectivity::Unknown;
    info.source = QStringLiteral("mock");
    info.sequence = 0;
    info.description = QString("Auto-generated tag: %1").arg(name);

    if (dataType == "double") {
        info.value = 0.0;
    } else if (dataType == "int") {
        info.value = 0;
    } else if (dataType == "string") {
        info.value = "";
    } else if (dataType == "bool") {
        info.value = false;
    }

    m_tags.insert(name, info);
    emit tagAdded(name);
    emit tagRuntimeStateChanged(name);
    qDebug() << "Registered tag:" << name << "type:" << dataType;
    return true;
}

bool MockTagService::updateTagValue(const QString &name, const QVariant &value)
{
    return updateRuntimeSample(name, value, SampleQuality::Good, 0, QString());
}

bool MockTagService::updateTagValueWithQuality(const QString &name, const QVariant &value,
                                               TagQuality quality)
{
    return updateTagSample(name, value, quality, 0, QString());
}

bool MockTagService::updateTagSample(const QString &name, const QVariant &value,
                                     TagQuality quality, qint64 timestampMs,
                                     const QString &source)
{
    return updateRuntimeSample(name, value, sampleQualityFromLegacy(quality),
                               timestampMs, source);
}

bool MockTagService::updateRuntimeSample(const QString &name, const QVariant &value,
                                         SampleQuality quality, qint64 timestampMs,
                                         const QString &source)
{
    if (!m_tags.contains(name)) {
        qDebug() << "Tag not found:" << name;
        return false;
    }

    TagInfo &tagInfo = m_tags[name];
    const TagQuality oldPresentation = legacyPresentationQuality(tagInfo);
    // Match the production StaticTagService: a Bad/Unknown wire sample
    // records its quality and provenance but never overwrites a previously
    // accepted Good/Uncertain measurement (or fabricates a first value).
    const bool usable = quality == SampleQuality::Good
                     || quality == SampleQuality::Uncertain;
    const bool hadUsableValue =
        tagInfo.freshness != TagFreshness::NeverObserved;
    if (usable)
        tagInfo.value = value;
    tagInfo.sampleQuality = quality;
    tagInfo.freshness = usable ? TagFreshness::Fresh
        : (hadUsableValue ? TagFreshness::Stale : TagFreshness::NeverObserved);
    tagInfo.sourceTimestamp = timestampMs > 0
        ? QDateTime::fromMSecsSinceEpoch(timestampMs, Qt::UTC)
        : QDateTime();
    tagInfo.receivedAt = QDateTime::currentDateTimeUtc();
    if (!source.isEmpty()) {
        tagInfo.source = source;
    }
    ++tagInfo.sequence;

    const TagQuality newPresentation = legacyPresentationQuality(tagInfo);
    if (usable)
        emit tagValueChanged(name, tagInfo.value);
    emit tagRuntimeStateChanged(name);
    if (oldPresentation != newPresentation) {
        emit tagQualityChanged(name, newPresentation,
                               tagQualityToString(newPresentation));
    }

    qDebug() << "Updated runtime sample:" << name << "value:" << value
             << "sampleQuality:" << sampleQualityToString(quality)
             << "freshness:" << tagFreshnessToString(tagInfo.freshness)
             << "connectivity:" << tagConnectivityToString(tagInfo.connectivity)
             << "source:" << tagInfo.source;
    return true;
}

bool MockTagService::updateTagFreshness(const QString &name, TagFreshness freshness)
{
    auto it = m_tags.find(name);
    if (it == m_tags.end()) {
        return false;
    }
    if (freshness == TagFreshness::Fresh
        && it->freshness != TagFreshness::Fresh) {
        // Reconnect or legacy callers cannot transform a Stale measurement
        // into Fresh. Only a newly accepted Runtime sample can do so.
        return false;
    }
    if (it->freshness == freshness) {
        return true;
    }
    const TagQuality oldPresentation = legacyPresentationQuality(*it);
    it->freshness = freshness;
    const TagQuality newPresentation = legacyPresentationQuality(*it);
    emit tagRuntimeStateChanged(name);
    if (oldPresentation != newPresentation) {
        emit tagQualityChanged(name, newPresentation,
                               tagQualityToString(newPresentation));
    }
    return true;
}

bool MockTagService::updateTagConnectivity(const QString &name,
                                           TagConnectivity connectivity)
{
    auto it = m_tags.find(name);
    if (it == m_tags.end()) {
        return false;
    }
    if (it->connectivity == connectivity) {
        return true;
    }
    const TagQuality oldPresentation = legacyPresentationQuality(*it);
    it->connectivity = connectivity;
    const TagQuality newPresentation = legacyPresentationQuality(*it);
    emit tagRuntimeStateChanged(name);
    if (oldPresentation != newPresentation) {
        emit tagQualityChanged(name, newPresentation,
                               tagQualityToString(newPresentation));
    }
    return true;
}

bool MockTagService::updateTagQuality(const QString &name, TagQuality quality)
{
    auto it = m_tags.find(name);
    if (it == m_tags.end()) {
        return false;
    }

    switch (quality) {
    case TagQuality::Good:
        it->sampleQuality = SampleQuality::Good;
        it->freshness = TagFreshness::Fresh;
        break;
    case TagQuality::Bad:
        it->sampleQuality = SampleQuality::Bad;
        break;
    case TagQuality::Stale:
        it->freshness = TagFreshness::Stale;
        break;
    case TagQuality::Disconnected:
        it->connectivity = TagConnectivity::Disconnected;
        break;
    case TagQuality::Unknown:
        it->sampleQuality = SampleQuality::Unknown;
        break;
    }
    emit tagRuntimeStateChanged(name);
    const TagQuality presentation = legacyPresentationQuality(*it);
    emit tagQualityChanged(name, presentation, tagQualityToString(presentation));
    return true;
}

TagQuality MockTagService::legacyPresentationQuality(const TagInfo &info) const
{
    return presentationTagQuality(info.sampleQuality, info.freshness,
                                  info.connectivity);
}

QString MockTagService::getTagQuality(const QString &name) const
{
    const auto it = m_tags.constFind(name);
    if (it == m_tags.constEnd()) {
        return QString();
    }
    return tagQualityToString(legacyPresentationQuality(*it));
}

QVariant MockTagService::getTagValue(const QString &name) const
{
    return m_tags.contains(name) ? m_tags.value(name).value : QVariant();
}

QVariantMap MockTagService::getTagInfo(const QString &name) const
{
    return getTagCurrentState(name);
}

QVariantMap MockTagService::getTagCurrentState(const QString &name) const
{
    QVariantMap info;
    const auto it = m_tags.constFind(name);
    if (it == m_tags.constEnd()) {
        return info;
    }

    const TagQuality presentation = legacyPresentationQuality(*it);
    info["name"] = it->name;
    info["value"] = it->value;
    info["dataType"] = it->dataType;
    info["observation"] = it->sequence == 0
        ? QStringLiteral("never-observed")
        : QStringLiteral("observed");
    info["sampleQuality"] = sampleQualityToString(it->sampleQuality);
    info["freshness"] = tagFreshnessToString(it->freshness);
    info["connectivity"] = tagConnectivityToString(it->connectivity);
    info["sourceTimestamp"] = it->sourceTimestamp;
    info["receivedAt"] = it->receivedAt;
    info["lastUpdate"] = it->sourceTimestamp.isValid()
        ? QVariant::fromValue(it->sourceTimestamp)
        : QVariant::fromValue(it->receivedAt);
    info["timestamp"] = timestampString(it->sourceTimestamp);
    info["isValid"] = it->isValid;
    info["quality"] = tagQualityToString(presentation);
    info["qualityString"] = tagQualityToString(presentation);
    info["qualityState"] = tagQualityState(presentation);
    info["stale"] = it->freshness == TagFreshness::Stale;
    info["offline"] = it->connectivity == TagConnectivity::Disconnected
        || it->connectivity == TagConnectivity::Error;
    info["source"] = it->source;
    info["sequence"] = QVariant::fromValue<qulonglong>(it->sequence);
    info["description"] = it->description;
    return info;
}

bool MockTagService::hasTag(const QString &name) const
{
    return m_tags.contains(name);
}

QStringList MockTagService::getAllTags() const
{
    return QStringList(m_tags.keys());
}

void MockTagService::simulateDataUpdate()
{
    const double temp = 50.0 + QRandomGenerator::global()->bounded(150.0);
    updateTagValue("temperature", temp);

    const double pressure = 5.0 + QRandomGenerator::global()->bounded(10.0);
    updateTagValue("pressure", pressure);

    const double flow = QRandomGenerator::global()->bounded(1000.0);
    updateTagValue("flow_rate", flow);

    const QStringList statuses = {"运行", "停止", "故障"};
    const QString status = statuses.at(QRandomGenerator::global()->bounded(statuses.size()));
    updateTagValue("motor_status", status);

    const int position = QRandomGenerator::global()->bounded(101);
    updateTagValue("valve_position", position);
}

#include "runtimedatabridge.h"

#include "itagservice.h"

#include <QDebug>
#include <QDateTime>
#include <QMetaType>
#include <QVariantList>

RuntimeDataBridge::RuntimeDataBridge(ITagService *tagService, QObject *parent)
    : QObject(parent)
    , m_tagService(tagService)
{
    if (!m_tagService) {
        qWarning() << "RuntimeDataBridge created without tag service";
        return;
    }

    syncAllTags();

    connect(m_tagService, &ITagService::tagValueChanged,
            this, &RuntimeDataBridge::handleTagValueChanged);
    connect(m_tagService, &ITagService::tagAdded,
            this, &RuntimeDataBridge::handleTagAdded);
    connect(m_tagService, &ITagService::tagRemoved,
            this, &RuntimeDataBridge::handleTagRemoved);
    connect(m_tagService, &ITagService::tagQualityChanged,
            this, [this](const QString &name, TagQuality, const QString &) {
                syncSingleTag(name);
            });
    connect(m_tagService, &ITagService::tagRuntimeStateChanged,
            this, [this](const QString &name) {
                syncSingleTag(name);
            });

    qInfo() << "RuntimeDataBridge initialized with" << m_tagCache.size() << "tag(s)";
    logTagTypeSummary();
}

void RuntimeDataBridge::connectProtocolQuality(QObject *adapter)
{
    if (!adapter) return;
    QObject::connect(adapter, SIGNAL(tagQualityReceived(QString,int,QString)),
                     this, SLOT(handleTagQualityReceived(QString,int,QString)));
}

void RuntimeDataBridge::handleTagQualityReceived(const QString &tagName, int quality,
                                                 const QString &)
{
    // Transitional legacy signal domain: values are presentation TagQuality ints.
    // The canonical #1438 sample path is applySample() -> SampleQuality and keeps
    // freshness/connectivity independent.
    if (quality < static_cast<int>(TagQuality::Good)
        || quality > static_cast<int>(TagQuality::Disconnected)) {
        quality = static_cast<int>(TagQuality::Unknown);
    }
    const TagQuality q = static_cast<TagQuality>(quality);

    if (!m_tagService->updateTagQuality(tagName, q)) {
        return;
    }

    auto it = m_tagCache.find(tagName);
    if (it != m_tagCache.end()) {
        syncSingleTag(tagName);
    }
}

bool RuntimeDataBridge::hasTag(const QString &name) const
{
    return m_tagCache.contains(name);
}

QVariant RuntimeDataBridge::getTagValue(const QString &name) const
{
    return m_tagCache.value(name).value(QStringLiteral("value"));
}

QVariantMap RuntimeDataBridge::getTagInfo(const QString &name) const
{
    if (m_tagService && m_tagService->hasTag(name)) {
        QVariantMap info = m_tagService->getTagCurrentState(name);
        if (!info.isEmpty()) {
            if (!info.contains(QStringLiteral("name"))) {
                info.insert(QStringLiteral("name"), name);
            }
            if (!info.contains(QStringLiteral("value"))) {
                info.insert(QStringLiteral("value"), m_tagService->getTagValue(name));
            }
            return info;
        }
    }

    return m_tagCache.value(name);
}

QVariant RuntimeDataBridge::readTagValue(const QString &name,
                                         const QString &sourcePath,
                                         const QVariant &fallback) const
{
    if (!m_tagCache.contains(name)) {
        return fallback;
    }

    return resolveValueByPath(m_tagCache.value(name), sourcePath, fallback);
}

TagQuality RuntimeDataBridge::tagQuality(const QString &name) const
{
    const QVariantMap info = m_tagCache.value(name);
    if (info.isEmpty()) {
        return TagQuality::Unknown;
    }

    const QVariant q = info.value(QStringLiteral("quality"));
    if (q.metaType().id() == QMetaType::QString) {
        return tagQualityFromString(q.toString());
    }

    bool ok = false;
    const int numeric = q.toInt(&ok);
    if (ok
        && numeric >= static_cast<int>(TagQuality::Good)
        && numeric <= static_cast<int>(TagQuality::Disconnected)) {
        return static_cast<TagQuality>(numeric);
    }
    return TagQuality::Unknown;
}

QStringList RuntimeDataBridge::getAllTags() const
{
    return m_tagCache.keys();
}

bool RuntimeDataBridge::updateTagValue(const QString &name, const QVariant &value)
{
    if (!m_tagService) {
        return false;
    }
    return m_tagService->updateTagValue(name, value);
}

SampleQuality RuntimeDataBridge::mapAdapterQuality(int qualityCode)
{
    switch (qualityCode) {
    case 0:
        return SampleQuality::Good;
    case 1:
        return SampleQuality::Bad;
    case 2:
        return SampleQuality::Uncertain;
    default:
        return SampleQuality::Unknown;
    }
}

bool RuntimeDataBridge::applySample(const QString &name, const QVariant &value,
                                    int qualityCode, qint64 timestampMs,
                                    const QString &source)
{
    if (!m_tagService) {
        return false;
    }

    const SampleQuality quality = mapAdapterQuality(qualityCode);
    if (!m_tagService->updateRuntimeSample(name, value, quality, timestampMs, source)) {
        qWarning().noquote()
            << "[RuntimeDataBridge] sample rejected: tag is not registered in the authoritative "
               "tag service; tag='" << name << "' sampleQuality="
            << sampleQualityToString(quality) << "source='" << source << "'";
        return false;
    }
    return true;
}

int RuntimeDataBridge::expireObservedSamples(qint64 nowUtcMs, qint64 staleAfterMs)
{
    if (!m_tagService || nowUtcMs <= 0 || staleAfterMs <= 0)
        return 0;

    int expired = 0;
    for (const QString &name : m_tagService->getAllTags()) {
        const QVariantMap state = m_tagService->getTagCurrentState(name);
        if (state.value(QStringLiteral("observation")).toString()
                != QStringLiteral("observed")
            || state.value(QStringLiteral("freshness")).toString()
                != QStringLiteral("fresh"))
            continue;

        const QVariant received = state.value(QStringLiteral("receivedAt"));
        // Some canonical ITagService implementations expose QDateTime, while
        // StaticTagService serializes an ISO-8601 string. Accept both without
        // lossy locale-dependent QVariant::toString() conversion.
        QDateTime acceptedAt = received.toDateTime();
        if (!acceptedAt.isValid()) {
            acceptedAt = QDateTime::fromString(
                received.toString(), Qt::ISODateWithMs);
        }
        acceptedAt = acceptedAt.toUTC();
        if (!acceptedAt.isValid()) {
            // Missing provenance must never be presented as Fresh indefinitely.
            if (m_tagService->updateTagFreshness(name, TagFreshness::Stale))
                ++expired;
            continue;
        }
        const qint64 age = nowUtcMs - acceptedAt.toMSecsSinceEpoch();
        if (age >= staleAfterMs
            && m_tagService->updateTagFreshness(name, TagFreshness::Stale))
            ++expired;
        // Future-dated receive clocks do not produce negative-time expiry.
    }
    return expired;
}

void RuntimeDataBridge::applySourceConnectivity(TagConnectivity connectivity)
{
    if (!m_tagService) {
        return;
    }

    const bool sourceUnavailable =
        connectivity == TagConnectivity::Disconnected
        || connectivity == TagConnectivity::Error;

    const QStringList tagNames = m_tagService->getAllTags();
    for (const QString &tagName : tagNames) {
        const QVariantMap before = m_tagService->getTagCurrentState(tagName);
        // "observed" includes a first Bad/Unknown quality event with NO
        // accepted numeric measurement. Do not turn such a tag's NeverObserved
        // freshness into Stale, or the S0 view will fabricate a last value.
        // Only a prior Good/Uncertain accepted measurement can be retained.
        const QString freshness =
            before.value(QStringLiteral("freshness")).toString();
        const bool hasUsableLastValue =
            before.value(QStringLiteral("observation")).toString()
                == QStringLiteral("observed")
            && (freshness == QStringLiteral("fresh")
                || freshness == QStringLiteral("stale"));

        m_tagService->updateTagConnectivity(tagName, connectivity);

        // Transport loss invalidates only previously usable measurements.
        // First-Bad remains NeverObserved; reconnect alone never invents Fresh.
        if (sourceUnavailable && hasUsableLastValue) {
            m_tagService->updateTagFreshness(tagName, TagFreshness::Stale);
        }
    }
}

QVariantMap RuntimeDataBridge::snapshot() const
{
    QVariantMap result;
    for (auto it = m_tagCache.cbegin(); it != m_tagCache.cend(); ++it) {
        result.insert(it.key(), it.value());
    }
    return result;
}

void RuntimeDataBridge::handleTagValueChanged(const QString &name, const QVariant &newValue)
{
    syncSingleTag(name);
    emit tagValueChanged(name, newValue);
}

void RuntimeDataBridge::handleTagAdded(const QString &name)
{
    syncSingleTag(name);
    emit tagAdded(name);
}

void RuntimeDataBridge::handleTagRemoved(const QString &name)
{
    m_tagCache.remove(name);
    emit tagRemoved(name);
}

void RuntimeDataBridge::syncAllTags()
{
    if (!m_tagService) {
        return;
    }

    m_tagCache.clear();
    const QStringList tagNames = m_tagService->getAllTags();
    for (const QString &tagName : tagNames) {
        syncSingleTag(tagName);
    }
}

void RuntimeDataBridge::syncSingleTag(const QString &name)
{
    if (!m_tagService || name.isEmpty()) {
        return;
    }

    if (!m_tagService->hasTag(name)) {
        m_tagCache.remove(name);
        return;
    }

    QVariantMap info = m_tagService->getTagCurrentState(name);
    if (info.isEmpty()) {
        info.insert(QStringLiteral("name"), name);
        info.insert(QStringLiteral("value"), m_tagService->getTagValue(name));
    }

    if (!info.contains(QStringLiteral("name"))) {
        info.insert(QStringLiteral("name"), name);
    }
    if (!info.contains(QStringLiteral("value"))) {
        info.insert(QStringLiteral("value"), m_tagService->getTagValue(name));
    }

    m_tagCache.insert(name, info);
}

QVariant RuntimeDataBridge::resolveValueByPath(const QVariantMap &tagInfo,
                                               const QString &sourcePath,
                                               const QVariant &fallback) const
{
    if (sourcePath.isEmpty() || sourcePath == QStringLiteral("value")) {
        return tagInfo.value(QStringLiteral("value"), fallback);
    }

    const QStringList pathSegments = sourcePath.split('.', Qt::SkipEmptyParts);
    if (pathSegments.isEmpty()) {
        return tagInfo.value(QStringLiteral("value"), fallback);
    }

    return extractByPath(tagInfo, pathSegments, fallback);
}

QVariant RuntimeDataBridge::extractByPath(const QVariant &root,
                                          const QStringList &segments,
                                          const QVariant &fallback) const
{
    QVariant current = root;
    for (const QString &segment : segments) {
        if (current.metaType().id() == QMetaType::QVariantMap) {
            const QVariantMap map = current.toMap();
            if (!map.contains(segment)) {
                return fallback;
            }
            current = map.value(segment);
            continue;
        }

        if (current.metaType().id() == QMetaType::QVariantList) {
            bool ok = false;
            const int index = segment.toInt(&ok);
            const QVariantList list = current.toList();
            if (!ok || index < 0 || index >= list.size()) {
                return fallback;
            }
            current = list.at(index);
            continue;
        }

        return fallback;
    }

    return current.isValid() ? current : fallback;
}

void RuntimeDataBridge::logTagTypeSummary() const
{
    int stringCount = 0;
    int numberCount = 0;
    int boolCount = 0;
    int arrayCount = 0;
    int objectCount = 0;
    int otherCount = 0;

    for (auto it = m_tagCache.cbegin(); it != m_tagCache.cend(); ++it) {
        const QVariant value = it.value().value(QStringLiteral("value"));
        switch (value.metaType().id()) {
        case QMetaType::QString:
            ++stringCount;
            break;
        case QMetaType::Int:
        case QMetaType::UInt:
        case QMetaType::LongLong:
        case QMetaType::ULongLong:
        case QMetaType::Double:
        case QMetaType::Float:
            ++numberCount;
            break;
        case QMetaType::Bool:
            ++boolCount;
            break;
        case QMetaType::QVariantList:
            ++arrayCount;
            break;
        case QMetaType::QVariantMap:
            ++objectCount;
            break;
        default:
            ++otherCount;
            break;
        }
    }

    qInfo() << "RuntimeDataBridge tag type summary"
            << "string:" << stringCount
            << "number:" << numberCount
            << "bool:" << boolCount
            << "array:" << arrayCount
            << "object:" << objectCount
            << "other:" << otherCount;
}

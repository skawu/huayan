#include "runtimedatabridge.h"

#include "itagservice.h"

#include <QDebug>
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

    qInfo() << "RuntimeDataBridge initialized with" << m_tagCache.size() << "tag(s)";
    logTagTypeSummary();
}

void RuntimeDataBridge::connectProtocolQuality(QObject *adapter)
{
    if (!adapter) return;
    QObject::connect(adapter, SIGNAL(tagQualityReceived(QString,int,QString)),
                     this, SLOT(handleTagQualityReceived(QString,int,QString)));
}

void RuntimeDataBridge::handleTagQualityReceived(const QString &tagName, int quality, const QString &)
{
    // 质量**域**说明（#2715 取证结论，勿混淆两个域）：
    //   本信号 = `IProtocolAdapter::tagQualityReceived(QString,int,QString)`，
    //   携带 **canonical `TagQuality` 的 int 值**（依据：`tagquality.h::dataQualityToInt()`
    //   把 Good/Bad/Uncertain → Good/Bad/Stale；`MockProtocolAdapter` 的质量轮转注释为
    //   "TagQuality 的 int 值"；`test_runtimedatabridge` 亦按 canonical 断言）。
    //   ⇒ 此处"范围裁剪 + static_cast"是正确的，**不得**改用 `mapAdapterQuality()`
    //   （那是 MQTT 投影路径 `applySample()` 使用的 OPC UA/Sparkplug 适配器域：
    //     适配器 0/1/2 = Good/Bad/Uncertain，canonical 0/1/2 = Good/Stale/Bad，两者不可互换）。
    if (quality < static_cast<int>(TagQuality::Good)
        || quality > static_cast<int>(TagQuality::Disconnected)) {
        quality = static_cast<int>(TagQuality::Unknown);
    }
    const TagQuality q = static_cast<TagQuality>(quality);

    if (!m_tagService->updateTagQuality(tagName, q)) {
        return;
    }

    // 同步本地缓存：如果 tag 已在缓存中，更新 quality 字段。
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
        QVariantMap info = m_tagService->getTagInfo(name);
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

QStringList RuntimeDataBridge::getAllTags() const
{
    return m_tagCache.keys();
}

bool RuntimeDataBridge::updateTagValue(const QString &name, const QVariant &value)
{
    // 兼容入口（无质量/时间戳/来源）：保留给既有 QML/测试；真实样本必须走 applySample，
    // 否则样本四要素会在入口处丢失（#2715）。
    if (!m_tagService) {
        return false;
    }
    return m_tagService->updateTagValue(name, value);
}

TagQuality RuntimeDataBridge::mapAdapterQuality(int qualityCode)
{
    // 适配器/投影层质量码（MqttDataBridge::TagQuality：0=Good、1=Bad、2=Uncertain）与
    // canonical TagQuality（Good=0/Stale=1/Bad=2/Unknown=3/Disconnected=4）**数值语义不同**：
    // 直接 static_cast 会把 Bad(1) 静默读成 Stale(1)。故此处必须显式映射。
    switch (qualityCode) {
    case 0:
        return TagQuality::Good;
    case 1:
        return TagQuality::Bad;
    default:
        // Uncertain 与任何未知码都不得伪装成 Good；canonical 当前无 Uncertain 档，
        // 因此归入 Unknown（不为其发明新档位，避免契约扩张）。
        return TagQuality::Unknown;
    }
}

bool RuntimeDataBridge::applySample(const QString &name, const QVariant &value,
                                    int qualityCode, qint64 timestampMs,
                                    const QString &source)
{
    if (!m_tagService) {
        return false;
    }

    const TagQuality quality = mapAdapterQuality(qualityCode);
    if (!m_tagService->updateTagSample(name, value, quality, timestampMs, source)) {
        // TD-08 fail-closed：未知 tag 既不得静默丢弃，也不得伪装成 0+Good。
        qWarning().noquote()
            << "[RuntimeDataBridge] sample rejected: tag is not registered in the authoritative "
               "tag service; tag='" << name << "' quality=" << tagQualityToString(quality)
            << "source='" << source << "'";
        return false;
    }
    return true;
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

    QVariantMap info = m_tagService->getTagInfo(name);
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

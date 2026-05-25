#include "memorytrendservice.h"

#include <QDebug>
#include <QFile>
#include <QTextStream>

// ═══════════════════════════════════════════════════════════════
//  RingBuffer — 环形缓冲区
// ═══════════════════════════════════════════════════════════════

void MemoryTrendService::RingBuffer::append(const DataPoint &point)
{
    data.append(point);
    if (data.size() > maxSize) {
        data.removeFirst();
    }
}

QList<DataPoint> MemoryTrendService::RingBuffer::query(
    const QDateTime &start, const QDateTime &end) const
{
    QList<DataPoint> result;
    for (const auto &dp : data) {
        if (dp.timestamp >= start && dp.timestamp <= end) {
            result.append(dp);
        }
    }
    return result;
}

QList<DataPoint> MemoryTrendService::RingBuffer::latest(int count) const
{
    if (count <= 0 || data.isEmpty()) {
        return {};
    }
    if (count >= data.size()) {
        return data;
    }
    return data.mid(data.size() - count, count);
}

void MemoryTrendService::RingBuffer::clear()
{
    data.clear();
}

// ═══════════════════════════════════════════════════════════════
//  MemoryTrendService
// ═══════════════════════════════════════════════════════════════

MemoryTrendService::MemoryTrendService(ITagService *tagService, QObject *parent)
    : IHistoryService(parent)
    , m_tagService(tagService)
{
    if (m_tagService) {
        connect(m_tagService, &ITagService::tagValueChanged,
                this, &MemoryTrendService::onTagValueChanged);
    }

    qDebug().noquote() << "[MemoryTrendService] created: tagService =" << m_tagService;
}

MemoryTrendService::~MemoryTrendService() = default;

// ── 数据查询 ─────────────────────────────────────────────

QList<DataPoint> MemoryTrendService::queryHistory(
    const QString &tagName,
    const QDateTime &startTime,
    const QDateTime &endTime,
    SampleMode mode)
{
    Q_UNUSED(mode);
    // V0.2 仅支持 Raw 模式，聚合模式（Average/Min/Max/Last）预留 V1.2+
    auto it = m_buffers.find(tagName);
    if (it == m_buffers.end()) {
        return {};
    }
    return it->query(startTime, endTime);
}

QMap<QString, QList<DataPoint>> MemoryTrendService::queryMultiHistory(
    const QStringList &tagNames,
    const QDateTime &startTime,
    const QDateTime &endTime,
    SampleMode mode)
{
    QMap<QString, QList<DataPoint>> results;
    for (const auto &tagName : tagNames) {
        auto points = queryHistory(tagName, startTime, endTime, mode);
        if (!points.isEmpty() || m_buffers.contains(tagName)) {
            results.insert(tagName, std::move(points));
        }
    }
    return results;
}

// ── 趋势配置管理 ─────────────────────────────────────────

void MemoryTrendService::addTrendConfig(const TrendConfig &config)
{
    m_configs.append(config);

    // 未配置的 tag 自动创建缓冲区
    if (!m_buffers.contains(config.tagName)) {
        RingBuffer buf;
        buf.maxSize = config.maxSamples;
        m_buffers.insert(config.tagName, buf);
    }

    qDebug().noquote()
        << "[MemoryTrendService] addTrendConfig: id='" << config.id
        << "'tag='" << config.tagName
        << "'interval=" << config.sampleIntervalMs
        << "maxSamples=" << config.maxSamples;

    emit trendConfigChanged();
}

void MemoryTrendService::addTrendConfigs(const QList<TrendConfig> &configs)
{
    for (const auto &config : configs) {
        addTrendConfig(config);
    }
    qDebug().noquote()
        << "[MemoryTrendService] addTrendConfigs:" << configs.size() << "configs added";
}

void MemoryTrendService::removeTrendConfig(const QString &configId)
{
    auto it = std::find_if(m_configs.begin(), m_configs.end(),
        [&](const TrendConfig &c) { return c.id == configId; });

    if (it == m_configs.end()) {
        qWarning().noquote()
            << "[MemoryTrendService] removeTrendConfig: config not found - id='" << configId << "'";
        return;
    }

    // 不删除缓冲区以免丢失已有的数据；由 clearHistory 显式清理
    m_configs.erase(it);
    qDebug().noquote()
        << "[MemoryTrendService] removeTrendConfig: id='" << configId << "'";

    emit trendConfigChanged();
}

QList<TrendConfig> MemoryTrendService::trendConfigs() const
{
    return m_configs;
}

// ── 数据导出 ─────────────────────────────────────────────

bool MemoryTrendService::exportToCsv(
    const QString &filePath,
    const QStringList &tagNames,
    const QDateTime &startTime,
    const QDateTime &endTime)
{
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        qWarning().noquote()
            << "[MemoryTrendService] exportToCsv: cannot open file" << filePath;
        return false;
    }

    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);

    // CSV header
    out << "timestamp,tagName,value,quality\n";

    for (const auto &tagName : tagNames) {
        const auto points = queryHistory(tagName, startTime, endTime, SampleMode::Raw);
        for (const auto &dp : points) {
            out << dp.timestamp.toUTC().toString(Qt::ISODateWithMs) << ","
                << dp.tagName << ","
                << dp.value << ","
                << static_cast<int>(dp.quality) << "\n";
        }
    }

    file.close();
    qDebug().noquote()
        << "[MemoryTrendService] exportToCsv:" << filePath
        << "-" << tagNames.size() << "tags exported";
    return true;
}

// ── 数据清理 ─────────────────────────────────────────────

void MemoryTrendService::clearHistory(const QString &tagName)
{
    auto it = m_buffers.find(tagName);
    if (it != m_buffers.end()) {
        it->clear();
        emit historyCleared(tagName);
        qDebug().noquote()
            << "[MemoryTrendService] clearHistory: tag='" << tagName << "'";
    }
}

void MemoryTrendService::clearAll()
{
    m_buffers.clear();
    m_configs.clear();

    emit historyCleared(QString());
    qDebug().noquote()
        << "[MemoryTrendService] clearAll";
}

// ── 最近 N 点查询 ───────────────────────────────────────

QList<DataPoint> MemoryTrendService::queryLatest(const QString &tagName, int count) const
{
    auto it = m_buffers.find(tagName);
    if (it == m_buffers.end()) {
        return {};
    }
    return it->latest(count);
}

// ── 采样间隔门控 ─────────────────────────────────────────

bool MemoryTrendService::hasIntervalElapsedAndUpdate(const QString &tagName, qint64 nowMs)
{
    bool anySatisfied = false;
    for (auto &cfg : m_configs) {
        if (cfg.tagName != tagName || !cfg.enabled) continue;

        auto lastIt = m_lastSampleTimeByConfig.find(cfg.id);
        const bool neverSampled = (lastIt == m_lastSampleTimeByConfig.end());
        const bool intervalElapsed = neverSampled
            || cfg.sampleIntervalMs <= 0
            || (nowMs - lastIt.value()) >= cfg.sampleIntervalMs;

        if (intervalElapsed) {
            m_lastSampleTimeByConfig[cfg.id] = nowMs;
            anySatisfied = true;
        }
    }
    return anySatisfied;
}

// ── Tag 值变化处理 ───────────────────────────────────────

void MemoryTrendService::onTagValueChanged(const QString &tagName, const QVariant &newValue)
{
    auto bufIt = m_buffers.find(tagName);
    if (bufIt == m_buffers.end()) {
        return;
    }

    const int typeId = newValue.typeId();
    if (typeId != QMetaType::Double && typeId != QMetaType::Float
        && typeId != QMetaType::Int && typeId != QMetaType::UInt
        && typeId != QMetaType::LongLong && typeId != QMetaType::ULongLong) {
        return;
    }

    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    if (!hasIntervalElapsedAndUpdate(tagName, now)) {
        qDebug().noquote()
            << "[MemoryTrendService] skip (interval gate): tag='" << tagName << "'";
        return;
    }

    const double value = newValue.toDouble();
    m_lastValues[tagName] = value;

    DataPoint point;
    point.timestamp = QDateTime::fromMSecsSinceEpoch(now);
    point.tagName = tagName;
    point.value = value;
    point.quality = resolveDataQuality(tagName);

    bufIt->append(point);
    emit newDataPoint(point);

    qDebug().noquote()
        << "[MemoryTrendService] sampled: tag='" << tagName
        << "'value=" << value
        << "quality=" << static_cast<int>(point.quality)
        << "bufferSize=" << bufIt->data.size();
}

// ── 质量解析 ─────────────────────────────────────────────

DataQuality MemoryTrendService::resolveDataQuality(const QString &tagName) const
{
    if (!m_tagService) {
        return DataQuality::Uncertain;
    }

    const QString qStr = m_tagService->getTagQuality(tagName);
    const TagQuality tq = tagQualityFromString(qStr);

    switch (tq) {
    case TagQuality::Good:         return DataQuality::Good;
    case TagQuality::Stale:        return DataQuality::Uncertain;
    case TagQuality::Bad:          return DataQuality::Bad;
    case TagQuality::Disconnected: return DataQuality::Bad;
    case TagQuality::Unknown:      [[fallthrough]];
    default:                       return DataQuality::Uncertain;
    }
}

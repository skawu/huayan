#include "historyservice.h"

#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTextStream>

// ═══════════════════════════════════════════════════════════════
//  RingBuffer — 环形缓冲区
// ═══════════════════════════════════════════════════════════════

void HistoryService::RingBuffer::append(const DataPoint &point)
{
    data.append(point);
    ++totalAppended;
    if (data.size() > maxSize) {
        data.removeFirst();
    }
}

QList<DataPoint> HistoryService::RingBuffer::query(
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

QList<DataPoint> HistoryService::RingBuffer::latest(int count) const
{
    if (count <= 0 || data.isEmpty()) {
        return {};
    }
    if (count >= data.size()) {
        return data;
    }
    return data.mid(data.size() - count, count);
}

void HistoryService::RingBuffer::clear()
{
    data.clear();
    totalAppended = 0;
}

// ═══════════════════════════════════════════════════════════════
//  JsonlFileBackend — JSON Lines 文件持久化后端
// ═══════════════════════════════════════════════════════════════

JsonlFileBackend::JsonlFileBackend(const QString &historyDir)
    : m_historyDir(historyDir)
{
}

void JsonlFileBackend::init()
{
    QDir().mkpath(m_historyDir);
}

QString JsonlFileBackend::dataFilePath(const QString &tagName) const
{
    QString safeName = tagName;
    safeName.replace(QLatin1Char('/'), QLatin1Char('_'));
    safeName.replace(QLatin1Char('\\'), QLatin1Char('_'));
    return m_historyDir + QLatin1Char('/') + safeName + QStringLiteral(".jsonl");
}

QList<DataPoint> JsonlFileBackend::load(const QString &tagName, int maxEntries)
{
    QList<DataPoint> result;
    const QString filePath = dataFilePath(tagName);

    QFile file(filePath);
    if (!file.exists()) {
        return result;
    }

    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning().noquote()
            << "[JsonlFileBackend] load: cannot open" << filePath;
        return result;
    }

    QTextStream in(&file);
    in.setEncoding(QStringConverter::Utf8);

    // 读取所有条目，按时间排序（文件按追加顺序写入，但为了安全也排序）
    QList<DataPoint> allPoints;
    while (!in.atEnd()) {
        const QString line = in.readLine().trimmed();
        if (line.isEmpty()) {
            continue;
        }

        QJsonParseError parseError;
        const QJsonDocument doc = QJsonDocument::fromJson(line.toUtf8(), &parseError);
        if (parseError.error != QJsonParseError::NoError) {
            qWarning().noquote()
                << "[JsonlFileBackend] load: JSON parse error in"
                << filePath << ":" << parseError.errorString();
            continue;
        }

        const QJsonObject obj = doc.object();
        DataPoint dp;
        dp.tagName = tagName;
        dp.timestamp = QDateTime::fromMSecsSinceEpoch(
            static_cast<qint64>(obj.value(QStringLiteral("t")).toDouble()));
        dp.value = obj.value(QStringLiteral("v")).toDouble();
        dp.quality = static_cast<DataQuality>(obj.value(QStringLiteral("q")).toInt(0));

        allPoints.append(dp);
    }

    file.close();

    // 按时间戳排序
    std::sort(allPoints.begin(), allPoints.end(),
              [](const DataPoint &a, const DataPoint &b) {
                  return a.timestamp < b.timestamp;
              });

    // 只加载最近 maxEntries 条（从尾部截取）
    const int loaded = qMin(allPoints.size(), maxEntries);
    if (loaded > 0) {
        result = allPoints.mid(allPoints.size() - loaded, loaded);
        m_writeCount[tagName] = allPoints.size(); // 记录已写入总数
    }

    if (loaded > 0) {
        qDebug().noquote()
            << "[JsonlFileBackend] load: tag='" << tagName
            << "'loaded=" << loaded
            << "totalOnDisk=" << allPoints.size();
    }

    return result;
}

void JsonlFileBackend::append(const QString &tagName, const DataPoint &point)
{
    appendBatch(tagName, {point});
}

void JsonlFileBackend::appendBatch(const QString &tagName, const QList<DataPoint> &points)
{
    if (points.isEmpty()) {
        return;
    }

    const QString filePath = dataFilePath(tagName);
    QFile file(filePath);

    // 使用 Append 模式写入，保持 JSON Lines 逐行可解析
    if (!file.open(QIODevice::Append | QIODevice::Text)) {
        qWarning().noquote()
            << "[JsonlFileBackend] appendBatch: cannot open" << filePath;
        return;
    }

    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);

    for (const DataPoint &dp : points) {
        QJsonObject obj;
        obj[QStringLiteral("t")] = static_cast<double>(dp.timestamp.toMSecsSinceEpoch());
        obj[QStringLiteral("v")] = dp.value;
        obj[QStringLiteral("q")] = static_cast<int>(dp.quality);

        out << QJsonDocument(obj).toJson(QJsonDocument::Compact) << Qt::endl;
    }

    file.close();
    m_writeCount[tagName] += points.size();

    qDebug().noquote()
        << "[JsonlFileBackend] appendBatch: tag='" << tagName
        << "'written=" << points.size()
        << "file=" << filePath;
}

void JsonlFileBackend::remove(const QString &tagName)
{
    const QString filePath = dataFilePath(tagName);
    if (QFile::exists(filePath)) {
        QFile::remove(filePath);
        m_writeCount.remove(tagName);
    }
}

void JsonlFileBackend::removeAll()
{
    QDir dir(m_historyDir);
    if (dir.exists()) {
        const auto entries = dir.entryList({QStringLiteral("*.jsonl")}, QDir::Files);
        for (const auto &entry : entries) {
            QFile::remove(dir.filePath(entry));
        }
    }
    m_writeCount.clear();
}

// ═══════════════════════════════════════════════════════════════
//  HistoryService
// ═══════════════════════════════════════════════════════════════

HistoryService::HistoryService(ITagService *tagService, QObject *parent)
    : IHistoryService(parent)
    , m_tagService(tagService)
{
    m_sampleTimer = new QTimer(this);
    m_sampleTimer->setTimerType(Qt::PreciseTimer);
    connect(m_sampleTimer, &QTimer::timeout,
            this, &HistoryService::sampleTick);

    // 文件持久化刷新定时器（5秒间隔）
    m_flushTimer = new QTimer(this);
    m_flushTimer->setTimerType(Qt::CoarseTimer);
    connect(m_flushTimer, &QTimer::timeout,
            this, &HistoryService::flushToDisk);

    // 应用退出时刷新剩余数据
    connect(QCoreApplication::instance(), &QCoreApplication::aboutToQuit,
            this, &HistoryService::flushToDisk);

    qDebug().noquote() << "[HistoryService] created: tagService =" << m_tagService;
}

HistoryService::~HistoryService()
{
    stopSampleTimer();
}

// ── 数据查询 ─────────────────────────────────────────────

QList<DataPoint> HistoryService::queryHistory(
    const QString &tagName,
    const QDateTime &startTime,
    const QDateTime &endTime,
    SampleMode mode)
{
    auto it = m_buffers.find(tagName);
    if (it == m_buffers.end()) {
        return {};
    }

    QList<DataPoint> raw = it->query(startTime, endTime);
    if (raw.isEmpty()) {
        return {};
    }

    // Raw 模式或采样频率为 Raw：直接返回原始数据
    if (mode == SampleMode::Raw || m_samplingFrequency == SamplingFrequency::Raw) {
        return raw;
    }

    // 降采样聚合
    return aggregateSamples(raw, mode);
}

QMap<QString, QList<DataPoint>> HistoryService::queryMultiHistory(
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

void HistoryService::addTrendConfig(const TrendConfig &config)
{
    m_configs.append(config);

    // 未配置的 tag 自动创建缓冲区
    if (!m_buffers.contains(config.tagName)) {
        RingBuffer buf;
        buf.maxSize = config.maxSamples;
        m_buffers.insert(config.tagName, buf);
    }

    qDebug().noquote()
        << "[HistoryService] addTrendConfig: id='" << config.id
        << "'tag='" << config.tagName
        << "'interval=" << config.sampleIntervalMs
        << "maxSamples=" << config.maxSamples;

    startSampleTimer();
    emit trendConfigChanged();
}

void HistoryService::addTrendConfigs(const QList<TrendConfig> &configs)
{
    for (const auto &config : configs) {
        addTrendConfig(config);
    }
    qDebug().noquote()
        << "[HistoryService] addTrendConfigs:" << configs.size() << "configs added";
}

void HistoryService::removeTrendConfig(const QString &configId)
{
    auto it = std::find_if(m_configs.begin(), m_configs.end(),
        [&](const TrendConfig &c) { return c.id == configId; });

    if (it == m_configs.end()) {
        qWarning().noquote()
            << "[HistoryService] removeTrendConfig: config not found - id='" << configId << "'";
        return;
    }

    m_configs.erase(it);
    qDebug().noquote()
        << "[HistoryService] removeTrendConfig: id='" << configId << "'";

    stopSampleTimer();
    emit trendConfigChanged();
}

QList<TrendConfig> HistoryService::trendConfigs() const
{
    return m_configs;
}

// ── 数据导出 ─────────────────────────────────────────────

bool HistoryService::exportToCsv(
    const QString &filePath,
    const QStringList &tagNames,
    const QDateTime &startTime,
    const QDateTime &endTime)
{
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        qWarning().noquote()
            << "[HistoryService] exportToCsv: cannot open file" << filePath;
        return false;
    }

    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);

    out << "timestamp,tagName,value,quality\n";
    // CSV injection hardening: tag names come from a project document and must
    // never be interpreted as spreadsheet formulas. Generated timestamps and
    // numeric fields stay numeric; only engineering text is escaped.
    const auto csvTagField = [](QString field) {
        const bool formula = !field.isEmpty()
            && QStringLiteral("=+-@\t\r").contains(field.at(0));
        const bool needsQuote = formula
            || field.contains(QLatin1Char(','))
            || field.contains(QLatin1Char('"'))
            || field.contains(QLatin1Char('\n'))
            || field.contains(QLatin1Char('\r'));
        if (formula) field.prepend(QLatin1Char(0x27));
        if (!needsQuote) return field;
        field.replace(QLatin1Char('"'), QStringLiteral("\"\""));
        return QStringLiteral("\"") + field + QStringLiteral("\"");
    };

    for (const auto &tagName : tagNames) {
        const auto points = queryHistory(tagName, startTime, endTime, SampleMode::Raw);
        for (const auto &dp : points) {
            out << dp.timestamp.toUTC().toString(Qt::ISODateWithMs) << ","
                << csvTagField(dp.tagName) << ","
                << QString::number(dp.value) << ","
                << static_cast<int>(dp.quality) << "\n";
        }
    }

    file.close();
    qDebug().noquote()
        << "[HistoryService] exportToCsv:" << filePath
        << "-" << tagNames.size() << "tags exported";
    return true;
}

// ── 数据清理 ─────────────────────────────────────────────

void HistoryService::clearHistory(const QString &tagName)
{
    auto it = m_buffers.find(tagName);
    if (it != m_buffers.end()) {
        it->clear();
        m_flushedTotals.remove(tagName);

        // 删除持久化数据
        if (m_backend) {
            m_backend->remove(tagName);
        }

        emit historyCleared(tagName);
        qDebug().noquote()
            << "[HistoryService] clearHistory: tag='" << tagName << "'";
    }
}

void HistoryService::clearAll()
{
    stopSampleTimer();
    m_buffers.clear();
    m_configs.clear();
    m_lastSampleTimeByConfig.clear();
    m_flushedTotals.clear();

    // 删除所有持久化数据
    if (m_backend) {
        m_backend->removeAll();
    }

    emit historyCleared(QString());
    qDebug().noquote()
        << "[HistoryService] clearAll";
}

// ── 最近 N 点查询 ───────────────────────────────────────

QList<DataPoint> HistoryService::queryLatest(const QString &tagName, int count) const
{
    auto it = m_buffers.find(tagName);
    if (it == m_buffers.end()) {
        return {};
    }
    return it->latest(count);
}

// ── 降采样配置 ──────────────────────────────────────────

void HistoryService::setSamplingFrequency(SamplingFrequency freq)
{
    m_samplingFrequency = freq;
    qDebug().noquote()
        << "[HistoryService] setSamplingFrequency:"
        << static_cast<int>(freq);
}

SamplingFrequency HistoryService::samplingFrequency() const
{
    return m_samplingFrequency;
}

// ── 持久化配置 ──────────────────────────────────────────

void HistoryService::setProjectDir(const QString &path)
{
    if (path.isEmpty()) {
        return;
    }

    m_projectDirPath = path;
    qDebug().noquote() << "[HistoryService] setProjectDir:" << m_projectDirPath;

    // 创建 JSONL 文件后端并初始化
    const QString histDir = m_projectDirPath + QStringLiteral("/.hy/history");
    auto backend = std::make_unique<JsonlFileBackend>(histDir);
    backend->init();
    setBackend(std::move(backend));

    // 从磁盘加载已有数据
    loadFromDisk();

    // 启动定期刷新定时器（5秒）
    m_flushTimer->start(5000);
}

void HistoryService::setBackend(std::unique_ptr<IHistoryBackend> backend)
{
    m_backend = std::move(backend);
    if (m_backend) {
        m_backend->init();
        qDebug().noquote() << "[HistoryService] backend set";
    } else {
        qDebug().noquote() << "[HistoryService] backend disabled";
    }
}

void HistoryService::setWriteOnSample(bool enabled)
{
    m_writeOnSample = enabled;
    qDebug().noquote()
        << "[HistoryService] setWriteOnSample:" << enabled;
}

int HistoryService::samplingFrequencyToMs(SamplingFrequency freq)
{
    switch (freq) {
    case SamplingFrequency::Sec1: return 1000;
    case SamplingFrequency::Sec5: return 5000;
    case SamplingFrequency::Min1: return 60000;
    case SamplingFrequency::Raw:
    default:                      return 0;
    }
}

// ── 降采样聚合 ──────────────────────────────────────────

QList<DataPoint> HistoryService::aggregateSamples(
    const QList<DataPoint> &raw,
    SampleMode mode) const
{
    if (raw.isEmpty()) {
        return {};
    }

    const int bucketMs = samplingFrequencyToMs(m_samplingFrequency);
    if (bucketMs <= 0) {
        // Raw frequency — should not reach here (handled in queryHistory)
        return raw;
    }

    // 按时间桶分组
    // bucketKey = floor(timestamp_ms / bucketMs)
    QMap<qint64, QList<DataPoint>> buckets;
    for (const auto &dp : raw) {
        const qint64 bucketKey = dp.timestamp.toMSecsSinceEpoch() / bucketMs;
        buckets[bucketKey].append(dp);
    }

    // 每个桶聚合为一个数据点
    QList<DataPoint> result;
    for (auto it = buckets.constBegin(); it != buckets.constEnd(); ++it) {
        result.append(aggregateBucket(it.value(), mode));
    }

    // 按时间戳排序
    std::sort(result.begin(), result.end(),
              [](const DataPoint &a, const DataPoint &b) {
                  return a.timestamp < b.timestamp;
              });

    return result;
}

DataPoint HistoryService::aggregateBucket(
    const QList<DataPoint> &bucket,
    SampleMode mode) const
{
    if (bucket.isEmpty()) {
        return {};
    }

    DataPoint result;
    result.tagName = bucket.first().tagName;
    result.timestamp = bucket.first().timestamp; // 使用桶内第一个点的时间戳

    switch (mode) {
    case SampleMode::Average: {
        double sum = 0.0;
        for (const auto &dp : bucket) {
            sum += dp.value;
        }
        result.value = sum / static_cast<double>(bucket.size());
        break;
    }
    case SampleMode::Min: {
        double minVal = bucket.first().value;
        for (const auto &dp : bucket) {
            if (dp.value < minVal) {
                minVal = dp.value;
            }
        }
        result.value = minVal;
        break;
    }
    case SampleMode::Max: {
        double maxVal = bucket.first().value;
        for (const auto &dp : bucket) {
            if (dp.value > maxVal) {
                maxVal = dp.value;
            }
        }
        result.value = maxVal;
        break;
    }
    case SampleMode::Last: {
        result.value = bucket.last().value;
        result.timestamp = bucket.last().timestamp;
        break;
    }
    case SampleMode::Raw:
    default:
        result.value = bucket.first().value;
        break;
    }

    // 质量取最差值（如果有任何 Bad，就是 Bad；否则如果有 Uncertain，就是 Uncertain）
    bool hasBad = false;
    bool hasUncertain = false;
    for (const auto &dp : bucket) {
        if (dp.quality == DataQuality::Bad) hasBad = true;
        if (dp.quality == DataQuality::Uncertain) hasUncertain = true;
    }
    if (hasBad) {
        result.quality = DataQuality::Bad;
    } else if (hasUncertain) {
        result.quality = DataQuality::Uncertain;
    } else {
        result.quality = DataQuality::Good;
    }

    return result;
}

// ── 文件持久化 ──────────────────────────────────────────

void HistoryService::loadFromDisk()
{
    if (!m_backend) {
        return;
    }

    int totalLoaded = 0;

    for (auto it = m_buffers.begin(); it != m_buffers.end(); ++it) {
        const QString &tagName = it.key();
        RingBuffer &buf = it.value();

        const QList<DataPoint> loaded = m_backend->load(tagName, buf.maxSize);
        for (const auto &dp : loaded) {
            buf.append(dp);
        }

        // 已从磁盘加载的点视为已落盘，避免下一轮 flush 重复写入
        m_flushedTotals[tagName] = buf.totalAppended;

        if (!loaded.isEmpty()) {
            totalLoaded += loaded.size();
            qDebug().noquote()
                << "[HistoryService] loadFromDisk: tag='" << tagName
                << "'loaded=" << loaded.size()
                << "bufferSize=" << buf.data.size();
        }
    }

    if (totalLoaded > 0) {
        qDebug().noquote()
            << "[HistoryService] loadFromDisk: total loaded" << totalLoaded
            << "points";
    }
}

void HistoryService::flushToDisk()
{
    if (!m_backend) {
        return;
    }

    int totalFlushed = 0;

    for (auto it = m_buffers.begin(); it != m_buffers.end(); ++it) {
        const QString &tagName = it.key();
        const RingBuffer &buf = it.value();

        // 游标必须是单调递增的“已落盘样本总数”。
        // 禁止改用 buf.data.size()：环形缓冲区满员后 size() 恒定，
        // 会让判据 (currentSize <= flushedCount) 永久成立 ⇒ 历史永久停写。
        const quint64 appended = buf.totalAppended;
        const quint64 flushedTotal = m_flushedTotals.value(tagName, 0);

        // 没有新数据
        if (appended <= flushedTotal) {
            continue;
        }

        // 当前缓冲区窗口覆盖的绝对序号下界（更早的样本已被环形淘汰）
        const quint64 window = static_cast<quint64>(buf.data.size());
        const quint64 windowBase = appended - window;

        quint64 start = flushedTotal;
        if (start < windowBase) {
            const quint64 lost = windowBase - start;
            qWarning().noquote()
                << "[HistoryService] flushToDisk: samples overwritten before flush"
                << "tag='" << tagName << "' lost=" << lost;
            start = windowBase;
        }

        // 收集新数据点（绝对序号 → 窗口内偏移）
        QList<DataPoint> pending;
        for (quint64 seq = start; seq < appended; ++seq) {
            pending.append(buf.data.at(static_cast<int>(seq - windowBase)));
        }

        if (!pending.isEmpty()) {
            m_backend->appendBatch(tagName, pending);
            totalFlushed += pending.size();
        }
        m_flushedTotals[tagName] = appended;
    }

    if (totalFlushed > 0) {
        qDebug().noquote()
            << "[HistoryService] flushToDisk: total flushed" << totalFlushed
            << "points";
    }
}

// ── 定时器管理 ──────────────────────────────────────────

void HistoryService::startSampleTimer()
{
    if (!m_sampleTimer->isActive()) {
        m_sampleTimer->start(50); // 基底轮询间隔 50ms
        qDebug().noquote() << "[HistoryService] sampler started (50ms base tick)";
    }
}

void HistoryService::stopSampleTimer()
{
    if (m_configs.isEmpty()) {
        m_sampleTimer->stop();
        qDebug().noquote() << "[HistoryService] sampler stopped (no configs)";
    }
}

// ── 定时采样 ─────────────────────────────────────────────

void HistoryService::sampleTick()
{
    const qint64 now = QDateTime::currentMSecsSinceEpoch();

    for (const auto &cfg : m_configs) {
        if (!cfg.enabled) continue;

        // 检查采样间隔
        auto lastIt = m_lastSampleTimeByConfig.find(cfg.id);
        const bool neverSampled = (lastIt == m_lastSampleTimeByConfig.end());
        const bool intervalElapsed = neverSampled
            || cfg.sampleIntervalMs <= 0
            || (now - lastIt.value()) >= cfg.sampleIntervalMs;

        if (!intervalElapsed) continue;

        // 从 ITagService 轮询当前值
        if (!m_tagService) continue;
        const QVariant value = m_tagService->getTagValue(cfg.tagName);

        // 检查是否为数值类型
        const int typeId = value.typeId();
        if (typeId != QMetaType::Double && typeId != QMetaType::Float
            && typeId != QMetaType::Int && typeId != QMetaType::UInt
            && typeId != QMetaType::LongLong && typeId != QMetaType::ULongLong) {
            continue;
        }

        m_lastSampleTimeByConfig[cfg.id] = now;

        DataPoint point;
        point.timestamp = QDateTime::fromMSecsSinceEpoch(now);
        point.tagName = cfg.tagName;
        point.value = value.toDouble();
        point.quality = resolveDataQuality(cfg.tagName);

        auto bufIt = m_buffers.find(cfg.tagName);
        if (bufIt != m_buffers.end()) {
            bufIt->append(point);
            emit newDataPoint(point);

            // 如果启用了采样即写入，立即持久化
            if (m_writeOnSample && m_backend) {
                m_backend->append(cfg.tagName, point);
                m_flushedTotals[cfg.tagName] = bufIt->totalAppended;
            }

            qDebug().noquote()
                << "[HistoryService] sampled: tag='" << cfg.tagName
                << "'value=" << point.value
                << "quality=" << static_cast<int>(point.quality)
                << "bufferSize=" << bufIt->data.size();
        }
    }
}

// ── 质量解析 ─────────────────────────────────────────────

DataQuality HistoryService::resolveDataQuality(const QString &tagName) const
{
    if (!m_tagService) {
        return DataQuality::Uncertain;
    }

    const QString qStr = m_tagService->getTagQuality(tagName);
    TagQuality tq = tagQualityFromString(qStr);
    if (tq == TagQuality::Unknown) {
        // StaticTagService 与 canonical TagServiceAdapter 暴露的是数值呈现质量
        // (QString::number(int));名称解析失败时回退到数值契约,两种契约都接受。
        bool ok = false;
        const int numeric = qStr.toInt(&ok);
        if (ok && numeric >= static_cast<int>(TagQuality::Good)
            && numeric <= static_cast<int>(TagQuality::Disconnected)) {
            tq = static_cast<TagQuality>(numeric);
        }
    }

    switch (tq) {
    case TagQuality::Good:         return DataQuality::Good;
    case TagQuality::Stale:        return DataQuality::Uncertain;
    case TagQuality::Bad:          return DataQuality::Bad;
    case TagQuality::Disconnected: return DataQuality::Bad;
    case TagQuality::Unknown:      [[fallthrough]];
    default:                       return DataQuality::Uncertain;
    }
}

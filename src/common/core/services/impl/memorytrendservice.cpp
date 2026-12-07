#include "memorytrendservice.h"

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

void MemoryTrendService::RingBuffer::append(const DataPoint &point)
{
    data.append(point);
    ++totalAppended;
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
    totalAppended = 0;
}

// ═══════════════════════════════════════════════════════════════
//  MemoryTrendService
// ═══════════════════════════════════════════════════════════════

MemoryTrendService::MemoryTrendService(ITagService *tagService, QObject *parent)
    : IHistoryService(parent)
    , m_tagService(tagService)
{
    m_sampleTimer = new QTimer(this);
    m_sampleTimer->setTimerType(Qt::PreciseTimer);
    connect(m_sampleTimer, &QTimer::timeout,
            this, &MemoryTrendService::sampleTick);

    // 文件持久化刷新定时器（5秒间隔）
    m_flushTimer = new QTimer(this);
    m_flushTimer->setTimerType(Qt::CoarseTimer);
    connect(m_flushTimer, &QTimer::timeout,
            this, &MemoryTrendService::flushToDisk);

    // 应用退出时刷新剩余数据
    connect(QCoreApplication::instance(), &QCoreApplication::aboutToQuit,
            this, &MemoryTrendService::flushToDisk);

    qDebug().noquote() << "[MemoryTrendService] created: tagService =" << m_tagService;
}

MemoryTrendService::~MemoryTrendService()
{
    stopSampleTimer();
}

// ── 数据查询 ─────────────────────────────────────────────

QList<DataPoint> MemoryTrendService::queryHistory(
    const QString &tagName,
    const QDateTime &startTime,
    const QDateTime &endTime,
    SampleMode mode)
{
    Q_UNUSED(mode);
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

    startSampleTimer();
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

    m_configs.erase(it);
    qDebug().noquote()
        << "[MemoryTrendService] removeTrendConfig: id='" << configId << "'";

    stopSampleTimer();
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
        m_flushedTotal.remove(tagName);

        // 删除磁盘文件（如果启用了持久化）
        if (!m_projectDirPath.isEmpty()) {
            QFile::remove(dataFilePath(tagName));
        }

        emit historyCleared(tagName);
        qDebug().noquote()
            << "[MemoryTrendService] clearHistory: tag='" << tagName << "'";
    }
}

void MemoryTrendService::clearAll()
{
    stopSampleTimer();
    m_buffers.clear();
    m_configs.clear();
    m_lastSampleTimeByConfig.clear();
    m_flushedTotal.clear();

    // 删除所有磁盘文件（如果启用了持久化）
    if (!m_projectDirPath.isEmpty()) {
        QDir histDir(historyDir());
        if (histDir.exists()) {
            const auto entries = histDir.entryList({QStringLiteral("*.jsonl")}, QDir::Files);
            for (const auto &entry : entries) {
                QFile::remove(histDir.filePath(entry));
            }
        }
    }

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

// ── 定时器管理 ──────────────────────────────────────────

void MemoryTrendService::startSampleTimer()
{
    if (!m_sampleTimer->isActive()) {
        m_sampleTimer->start(50); // 基底轮询间隔 50ms
        qDebug().noquote() << "[MemoryTrendService] sampler started (50ms base tick)";
    }
}

void MemoryTrendService::stopSampleTimer()
{
    if (m_configs.isEmpty()) {
        m_sampleTimer->stop();
        qDebug().noquote() << "[MemoryTrendService] sampler stopped (no configs)";
    }
}

// ── 定时采样 ─────────────────────────────────────────────

void MemoryTrendService::sampleTick()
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

            qDebug().noquote()
                << "[MemoryTrendService] sampled: tag='" << cfg.tagName
                << "'value=" << point.value
                << "quality=" << static_cast<int>(point.quality)
                << "bufferSize=" << bufIt->data.size();
        }
    }
}

// ── 质量解析 ─────────────────────────────────────────────

DataQuality MemoryTrendService::resolveDataQuality(const QString &tagName) const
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

// ═══════════════════════════════════════════════════════════════
//  文件持久化
// ═══════════════════════════════════════════════════════════════

QString MemoryTrendService::historyDir() const
{
    return m_projectDirPath + QStringLiteral("/.hy/history");
}

QString MemoryTrendService::dataFilePath(const QString &tagName) const
{
    // 将 tag 名中的特殊字符替换为下划线，确保文件名安全
    QString safeName = tagName;
    safeName.replace(QLatin1Char('/'), QLatin1Char('_'));
    safeName.replace(QLatin1Char('\\'), QLatin1Char('_'));
    return historyDir() + QLatin1Char('/') + safeName + QStringLiteral(".jsonl");
}

void MemoryTrendService::setProjectDir(const QString &path)
{
    if (path.isEmpty()) {
        return;
    }

    m_projectDirPath = path;
    qDebug().noquote() << "[MemoryTrendService] setProjectDir:" << m_projectDirPath;

    // 确保目录存在
    QDir().mkpath(historyDir());

    // 从磁盘加载已有数据
    loadFromDisk();

    // 启动定期刷新定时器（5秒）
    m_flushTimer->start(5000);
}

void MemoryTrendService::loadFromDisk()
{
    if (m_projectDirPath.isEmpty()) {
        return;
    }

    int totalLoaded = 0;

    // 遍历所有已知的缓冲区 tag（运行时可能还不知道有哪些 tag，
    // 此处仅加载已通过 addTrendConfig 设置了缓冲区的 tag）
    for (auto it = m_buffers.begin(); it != m_buffers.end(); ++it) {
        const QString &tagName = it.key();
        const QString filePath = dataFilePath(tagName);

        QFile file(filePath);
        if (!file.exists()) {
            continue;
        }

        if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            qWarning().noquote()
                << "[MemoryTrendService] loadFromDisk: cannot open" << filePath;
            continue;
        }

        int loaded = 0;
        QTextStream in(&file);
        in.setEncoding(QStringConverter::Utf8);

        while (!in.atEnd()) {
            const QString line = in.readLine().trimmed();
            if (line.isEmpty()) {
                continue;
            }

            QJsonParseError parseError;
            const QJsonDocument doc = QJsonDocument::fromJson(line.toUtf8(), &parseError);
            if (parseError.error != QJsonParseError::NoError) {
                qWarning().noquote()
                    << "[MemoryTrendService] loadFromDisk: JSON parse error in"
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

            it->append(dp);
            ++loaded;
        }

        file.close();

        if (loaded > 0) {
            // All points currently in the buffer came from disk, so they are
            // already flushed. Use the absolute cursor, not the array size:
            // once the ring wraps, size stays at maxSize while appends continue.
            m_flushedTotal[tagName] = it->totalAppended;
            totalLoaded += loaded;
            qDebug().noquote()
                << "[MemoryTrendService] loadFromDisk: tag='" << tagName
                << "'loaded=" << loaded
                << "bufferSize=" << it->data.size();
        }
    }

    if (totalLoaded > 0) {
        qDebug().noquote()
            << "[MemoryTrendService] loadFromDisk: total loaded" << totalLoaded
            << "points across" << m_flushedTotal.size() << "tags";
    }
}

void MemoryTrendService::flushToDisk()
{
    if (m_projectDirPath.isEmpty()) {
        return;
    }

    const QString dir = historyDir();
    if (!QDir().mkpath(dir)) {
        qWarning().noquote()
            << "[MemoryTrendService] flushToDisk: cannot create directory" << dir;
        return;
    }

    int totalFlushed = 0;

    for (auto it = m_buffers.begin(); it != m_buffers.end(); ++it) {
        const QString &tagName = it.key();
        const RingBuffer &buf = it.value();
        const int currentSize = buf.data.size();
        const quint64 flushedTotal = m_flushedTotal.value(tagName, 0);

        // 没有新数据：绝对游标已追上单调写入总数
        if (flushedTotal >= buf.totalAppended || currentSize == 0) {
            continue;
        }

        // 环形缓冲已满并左移时，data[i] 的绝对序号从
        // (totalAppended - currentSize) 开始。旧实现把 flushedCount 当数组下标，
        // 满员后 flushedCount == size 永久成立，历史再也不会落盘。
        const quint64 bufferStart = buf.totalAppended - static_cast<quint64>(currentSize);
        if (flushedTotal < bufferStart) {
            // 请求刷新的点已被环形覆盖，无法再取得；直接跳到当前最老点，
            // 不重复写入、不伪造数据。
            m_flushedTotal[tagName] = bufferStart;
        }
        const int startIndex = static_cast<int>(m_flushedTotal.value(tagName) - bufferStart);
        if (startIndex >= currentSize) {
            continue;
        }

        const QString filePath = dataFilePath(tagName);
        QFile file(filePath);
        if (!file.open(QIODevice::Append | QIODevice::Text)) {
            qWarning().noquote()
                << "[MemoryTrendService] flushToDisk: cannot open" << filePath;
            continue;
        }

        QTextStream out(&file);
        out.setEncoding(QStringConverter::Utf8);

        int written = 0;
        for (int i = startIndex; i < currentSize; ++i) {
            const DataPoint &dp = buf.data.at(i);

            QJsonObject obj;
            obj[QStringLiteral("t")] = static_cast<double>(
                dp.timestamp.toMSecsSinceEpoch());
            obj[QStringLiteral("v")] = dp.value;
            obj[QStringLiteral("q")] = static_cast<int>(dp.quality);

            out << QJsonDocument(obj).toJson(QJsonDocument::Compact) << Qt::endl;
            ++written;
        }

        file.close();
        m_flushedTotal[tagName] = bufferStart + static_cast<quint64>(currentSize);
        totalFlushed += written;

        if (written > 0) {
            qDebug().noquote()
                << "[MemoryTrendService] flushToDisk: tag='" << tagName
                << "'written=" << written
                << "file=" << filePath;
        }
    }

    if (totalFlushed > 0) {
        qDebug().noquote()
            << "[MemoryTrendService] flushToDisk: total flushed" << totalFlushed
            << "points";
    }
}

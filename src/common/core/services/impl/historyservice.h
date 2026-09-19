#ifndef HUAYAN_CORE_SERVICES_IMPL_HISTORYSERVICE_H
#define HUAYAN_CORE_SERVICES_IMPL_HISTORYSERVICE_H

#include "huayanshared_export.h"

#include "../ihistoryservice.h"
#include "../itagservice.h"

#include <QDir>
#include <QHash>
#include <QMap>
#include <QTimer>
#include <memory>

// ─────────────────────────────────────────────────────────────
//  采样频率（用于降采样聚合）
// ─────────────────────────────────────────────────────────────

/// @brief 采样频率配置
enum class SamplingFrequency {
    Raw,   ///< 不聚合，保留原始数据
    Sec1,  ///< 1 秒桶聚合
    Sec5,  ///< 5 秒桶聚合
    Min1   ///< 1 分钟桶聚合
};

// ─────────────────────────────────────────────────────────────
//  可替换持久化后端接口
// ─────────────────────────────────────────────────────────────

/// @brief 历史数据持久化后端抽象接口
///
/// 支持运行时替换持久化策略（文件、数据库等），
/// 当前默认实现为 JSON Lines 文件后端。
///
class IHistoryBackend
{
public:
    virtual ~IHistoryBackend() = default;

    /// @brief 初始化后端（创建目录等）
    virtual void init() = 0;

    /// @brief 加载指定 tag 的历史数据（最多 maxEntries 条）
    virtual QList<DataPoint> load(const QString &tagName, int maxEntries) = 0;

    /// @brief 追加单条数据点
    virtual void append(const QString &tagName, const DataPoint &point) = 0;

    /// @brief 批量追加数据点
    virtual void appendBatch(const QString &tagName, const QList<DataPoint> &points) = 0;

    /// @brief 删除指定 tag 的持久化数据
    virtual void remove(const QString &tagName) = 0;

    /// @brief 删除所有持久化数据
    virtual void removeAll() = 0;
};

// ─────────────────────────────────────────────────────────────
//  JSON Lines 文件持久化后端
// ─────────────────────────────────────────────────────────────

/// @brief JSON Lines 文件持久化后端
///
/// 文件格式（.jsonl，每行一个 JSON 对象）：
///   {"t":<epoch_ms>,"v":<value>,"q":<quality>}
///
/// 文件路径：<projectDir>/.hy/history/<tagName>.jsonl
///
class JsonlFileBackend : public IHistoryBackend
{
public:
    /// @param historyDir 历史数据目录路径（如 .hy/history/）
    explicit JsonlFileBackend(const QString &historyDir);
    ~JsonlFileBackend() override = default;

    void init() override;
    QList<DataPoint> load(const QString &tagName, int maxEntries) override;
    void append(const QString &tagName, const DataPoint &point) override;
    void appendBatch(const QString &tagName, const QList<DataPoint> &points) override;
    void remove(const QString &tagName) override;
    void removeAll() override;

private:
    QString dataFilePath(const QString &tagName) const;

    QString m_historyDir;                   ///< 历史数据目录
    QHash<QString, int> m_writeCount;       ///< tagName → 已写入条数（用于增量追加位置）
};

// ─────────────────────────────────────────────────────────────
//  HistoryService
// ─────────────────────────────────────────────────────────────

/// @brief 历史数据持久化服务
///
/// 为每个 tag 维护环形缓冲区，支持时间范围查询、标签过滤、
/// 可配置采样频率（raw/1s/5s/1m）和采样模式聚合
/// （Average/Min/Max/Last），以及可替换的 JSON Lines 文件持久化。
///
/// 数据流：
///   QTimer 定时 → HistoryService::sampleTick()
///     → ITagService::getTagValue / getTagQuality
///     → RingBuffer → IHistoryBackend
///
/// V0.3.1 范围：
/// - 内存环形缓冲区（FIFO，可配置容量）
/// - 时间范围查询 + 标签过滤
/// - 采样频率降采样（raw / 1s / 5s / 1m 聚合桶）
/// - 采样模式聚合（Average / Min / Max / Last）
/// - 可替换的 JSON Lines 文件持久化后端
/// - CSV 导出
///
class HUAYANSHARED_EXPORT HistoryService : public IHistoryService
{
    Q_OBJECT

public:
    explicit HistoryService(ITagService *tagService, QObject *parent = nullptr);
    ~HistoryService() override;

    // ── IHistoryService 接口 ─────────────────────────────────

    QList<DataPoint> queryHistory(
        const QString &tagName,
        const QDateTime &startTime,
        const QDateTime &endTime,
        SampleMode mode = SampleMode::Raw) override;

    QMap<QString, QList<DataPoint>> queryMultiHistory(
        const QStringList &tagNames,
        const QDateTime &startTime,
        const QDateTime &endTime,
        SampleMode mode = SampleMode::Raw) override;

    void addTrendConfig(const TrendConfig &config) override;
    void addTrendConfigs(const QList<TrendConfig> &configs) override;
    void removeTrendConfig(const QString &configId) override;
    QList<TrendConfig> trendConfigs() const override;

    bool exportToCsv(
        const QString &filePath,
        const QStringList &tagNames,
        const QDateTime &startTime,
        const QDateTime &endTime) override;

    void clearHistory(const QString &tagName) override;
    void clearAll() override;

    // ── 扩展查询 ───────────────────────────────────────────

    /// @brief 查询指定 tag 的最近 N 个数据点
    QList<DataPoint> queryLatest(const QString &tagName, int count) const;

    /// @brief 手动触发一轮采样（测试用）
    Q_INVOKABLE void sampleTick();

    // ── 降采样配置 ─────────────────────────────────────────

    /// @brief 设置全局采样频率（用于 queryHistory 的降采样聚合）
    /// @param freq 采样频率（默认 Raw，不聚合）
    void setSamplingFrequency(SamplingFrequency freq);

    /// @brief 获取当前采样频率
    SamplingFrequency samplingFrequency() const;

    // ── 持久化配置 ─────────────────────────────────────────

    /// @brief 设置项目目录以启用文件持久化
    /// @param path 项目目录路径（.hy 文件所在目录或项目根目录）
    void setProjectDir(const QString &path);

    /// @brief 替换持久化后端（调用方拥有所有权）
    /// @param backend 新后端实例，传递 nullptr 则禁用持久化
    void setBackend(std::unique_ptr<IHistoryBackend> backend);

    /// @brief 手动触发一次磁盘刷新
    Q_INVOKABLE void flushToDisk();

    /// @brief 从磁盘加载历史数据（服务启动时调用）
    void loadFromDisk();

    // ── 持久化写入策略配置 ────────────────────────────────

    /// @brief 设置持久化写入方式
    /// @param writeOnSample true = 每次采样立即写入，false = 仅定时刷新时写入
    void setWriteOnSample(bool enabled);

signals:
    // IHistoryService::newDataPoint inherited

private:
    /// @brief 环形缓冲区
    struct RingBuffer {
        QList<DataPoint> data;  ///< 数据点列表（FIFO 顺序）
        int maxSize = 3600;     ///< 容量上限
        quint64 totalAppended = 0;  ///< 累计追加样本数（单调递增；增量落盘游标的唯一正确基准）

        void append(const DataPoint &point);

        QList<DataPoint> query(const QDateTime &start, const QDateTime &end) const;

        QList<DataPoint> latest(int count) const;

        void clear();
    };

    /// @brief 获取采样频率对应的桶大小（毫秒）
    static int samplingFrequencyToMs(SamplingFrequency freq);

    /// @brief 将原始数据点按采样频率聚合
    QList<DataPoint> aggregateSamples(
        const QList<DataPoint> &raw,
        SampleMode mode) const;

    /// @brief 将 ITagService 的质量字符串转为 DataQuality
    DataQuality resolveDataQuality(const QString &tagName) const;

    /// @brief 将 bucket 内数据点按 SampleMode 聚合为单个 DataPoint
    DataPoint aggregateBucket(
        const QList<DataPoint> &bucket,
        SampleMode mode) const;

    /// @brief 启动基底定时器（首个配置添加时）
    void startSampleTimer();

    /// @brief 停止基底定时器（无配置时）
    void stopSampleTimer();

    ITagService *m_tagService;                      ///< tag 服务（非拥有）
    QList<TrendConfig> m_configs;                    ///< 趋势配置列表
    QMap<QString, RingBuffer> m_buffers;             ///< tagName → 环形缓冲区
    QHash<QString, qint64> m_lastSampleTimeByConfig; ///< configId → 上次采样时间戳
    QTimer *m_sampleTimer = nullptr;                 ///< 基底定时器（50ms 轮询）

    // ── 降采样配置 ─────────────────────────────────────────
    SamplingFrequency m_samplingFrequency = SamplingFrequency::Raw;

    // ── 持久化 ─────────────────────────────────────────────
    QString m_projectDirPath;                        ///< 项目目录路径（空 = 禁用持久化）
    std::unique_ptr<IHistoryBackend> m_backend;      ///< 持久化后端
    QTimer *m_flushTimer = nullptr;                  ///< 定期刷新定时器（5s）
    QHash<QString, quint64> m_flushedTotals;         ///< tagName → 已落盘样本总数（单调序号游标；禁止改用环形缓冲区 size()）
    bool m_writeOnSample = false;                    ///< 是否每次采样立即写入
};

#endif // HUAYAN_CORE_SERVICES_IMPL_HISTORYSERVICE_H

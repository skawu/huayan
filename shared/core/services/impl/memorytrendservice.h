#ifndef HUAYAN_CORE_SERVICES_IMPL_MEMORYTRENDSERVICE_H
#define HUAYAN_CORE_SERVICES_IMPL_MEMORYTRENDSERVICE_H

#include "../ihistoryservice.h"
#include "../itagservice.h"

#include <QMap>

/// @brief 内存趋势采样服务实现
///
/// 使用环形缓冲区为每个 tag 维护最近 N 个采样数据点。
/// 通过监听 ITagService::tagValueChanged 信号进行事件驱动采样，
/// 每次值变化都记录时间戳、值和当前数据质量。
///
/// 数据流：
///   ITagService::tagValueChanged → MemoryTrendService → RingBuffer → queryHistory
///
/// V0.2 范围：
/// - 内存环形缓冲区（基于 maxSamples 的容量上限，FIFO）
/// - 事件驱动采样（记录每个 tag 值变化）
/// - 时间范围查询 + 最近 N 点查询
/// - 质量状态记录（DataQuality 编码到 DataPoint）
/// - CSV 导出
///
/// V0.2 不纳入：
/// - 持久化存储（SQLite/时序数据库）→ V1.2+
/// - 长时间范围查询（跨会话）→ V1.2+
/// - 数据归档/压缩 → V1.2+
/// - 数据采样模式聚合（Average/Min/Max）→ V1.2+
///
class MemoryTrendService : public IHistoryService
{
    Q_OBJECT

public:
    explicit MemoryTrendService(ITagService *tagService, QObject *parent = nullptr);
    ~MemoryTrendService() override;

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

    /// @brief 查询指定 tag 的最近 N 个数据点
    /// @param tagName tag 名称
    /// @param count   返回的最大点数
    /// @return 最近 N 个数据点（按时间升序）
    QList<DataPoint> queryLatest(const QString &tagName, int count) const;

signals:
    /// @brief 新数据点（继承 IHistoryService::newDataPoint）
    /// @note 父类已声明，此处重复仅为文档说明

private slots:
    /// @brief 处理 tag 值变化，采样记录
    void onTagValueChanged(const QString &tagName, const QVariant &newValue);

private:
    /// @brief 将 ITagService 的质量字符串转为 DataQuality
    DataQuality resolveDataQuality(const QString &tagName) const;

    /// @brief 环形缓冲区（每个 tag 独立）
    struct RingBuffer {
        QList<DataPoint> data;  ///< 数据点列表（FIFO 顺序）
        int maxSize = 3600;     ///< 容量上限

        /// @brief 追加数据点，超过上限时丢弃最旧数据
        void append(const DataPoint &point);

        /// @brief 查询时间范围内的数据点
        QList<DataPoint> query(const QDateTime &start, const QDateTime &end) const;

        /// @brief 获取最近 N 个数据点
        QList<DataPoint> latest(int count) const;

        /// @brief 清空
        void clear();
    };

    bool hasIntervalElapsedAndUpdate(const QString &tagName, qint64 nowMs);

    ITagService *m_tagService;                 ///< tag 服务（非拥有）
    QList<TrendConfig> m_configs;              ///< 趋势配置列表
    QMap<QString, RingBuffer> m_buffers;       ///< tagName → 环形缓冲区
    QMap<QString, double> m_lastValues;        ///< 最近值缓存 tagName → value
    QHash<QString, qint64> m_lastSampleTimeByConfig;
};

#endif // HUAYAN_CORE_SERVICES_IMPL_MEMORYTRENDSERVICE_H

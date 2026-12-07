#ifndef HUAYAN_CORE_SERVICES_IMPL_MEMORYTRENDSERVICE_H
#define HUAYAN_CORE_SERVICES_IMPL_MEMORYTRENDSERVICE_H

#include "huayanshared_export.h"

#include "../ihistoryservice.h"
#include "../itagservice.h"

#include <QDir>
#include <QHash>
#include <QMap>
#include <QTimer>

/// @brief 内存趋势采样服务实现
///
/// 使用环形缓冲区为每个 tag 维护最近 N 个采样数据点。
/// 通过 QTimer 定时采样，每次触发时从 ITagService 轮询当前值和质量。
///
/// 数据流：
///   QTimer 定时 → MemoryTrendService::sampleTick()
///     → ITagService::getTagValue / getTagQuality
///     → RingBuffer → queryHistory
///
/// V0.2 范围：
/// - 内存环形缓冲区（基于 maxSamples 的容量上限，FIFO）
/// - 定时采样（QTimer 驱动，每秒 ~20 次基底轮询）
/// - 每配置独立采样间隔（sampleIntervalMs）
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
class HUAYANSHARED_EXPORT MemoryTrendService : public IHistoryService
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
    QList<DataPoint> queryLatest(const QString &tagName, int count) const;

    /// @brief 手动触发一轮采样（测试用）
    Q_INVOKABLE void sampleTick();

    // ── 文件持久化 ─────────────────────────────────────────

    /// @brief 设置项目目录以启用文件持久化
    /// @param path 项目目录路径（.hy 文件所在目录或项目根目录）
    void setProjectDir(const QString &path);

    /// @brief 手动触发一次磁盘刷新
    Q_INVOKABLE void flushToDisk();

    /// @brief 从磁盘加载历史数据（服务启动时调用）
    void loadFromDisk();

signals:
    // IHistoryService::newDataPoint inherited

private:
    /// @brief 将 ITagService 的质量字符串转为 DataQuality
    DataQuality resolveDataQuality(const QString &tagName) const;

    /// @brief 启动基底定时器（首个配置添加时）
    void startSampleTimer();

    /// @brief 停止基底定时器（无配置时）
    void stopSampleTimer();

    /// @brief 获取历史数据目录路径（.hy/history/）
    QString historyDir() const;

    /// @brief 获取指定 tag 的数据文件路径
    QString dataFilePath(const QString &tagName) const;

    /// @brief 环形缓冲区（每个 tag 独立）
    struct RingBuffer {
        QList<DataPoint> data;       ///< 数据点列表（FIFO 顺序）
        int maxSize = 3600;          ///< 容量上限
        quint64 totalAppended = 0;   ///< 单调写入总数；环形左移时游标不会回到已刷过的位置

        void append(const DataPoint &point);

        QList<DataPoint> query(const QDateTime &start, const QDateTime &end) const;

        QList<DataPoint> latest(int count) const;

        void clear();
    };

    ITagService *m_tagService;                 ///< tag 服务（非拥有）
    QList<TrendConfig> m_configs;              ///< 趋势配置列表
    QMap<QString, RingBuffer> m_buffers;       ///< tagName → 环形缓冲区
    QHash<QString, qint64> m_lastSampleTimeByConfig; ///< configId → 上次采样时间戳
    QTimer *m_sampleTimer = nullptr;           ///< 基底定时器（50ms 轮询）

    // ── 文件持久化 ─────────────────────────────────────────
    QString m_projectDirPath;                  ///< 项目目录路径（空 = 禁用持久化）
    QTimer *m_flushTimer = nullptr;            ///< 定期刷新定时器（5s）
    QHash<QString, quint64> m_flushedTotal;    ///< tagName → 已刷新的绝对写入序号（非数组下标）
};

#endif // HUAYAN_CORE_SERVICES_IMPL_MEMORYTRENDSERVICE_H

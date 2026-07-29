#ifndef HUAYAN_CORE_SERVICES_IHISTORYSERVICE_H
#define HUAYAN_CORE_SERVICES_IHISTORYSERVICE_H

#include "huayanshared_export.h"

#include <QObject>
#include <QString>
#include <QStringList>
#include <QDateTime>
#include <QVariant>
#include <QList>
#include <QMap>
#include "tagquality.h"

// ─────────────────────────────────────────────────────────────
//  趋势/历史数据模型
// ─────────────────────────────────────────────────────────────

/// @brief 数据采样模式
enum class SampleMode {
    Raw,       ///< 原始数据
    Average,   ///< 平均值
    Min,       ///< 最小值
    Max,       ///< 最大值
    Last       ///< 最后一个值
};

/// @brief 数据质量


/// @brief 数据点
struct DataPoint {
    QDateTime timestamp;       ///< 时间戳
    QString tagName;           ///< tag 名称
    double value = 0.0;        ///< 采样值
    DataQuality quality = DataQuality::Good;  ///< 数据质量
};

/// @brief 趋势配置
struct TrendConfig {
    QString id;                    ///< 配置唯一标识
    QString tagName;               ///< 采集的 tag 名称
    QString label;                 ///< 显示标签
    int sampleIntervalMs = 1000;   ///< 采样间隔（毫秒）
    int maxSamples = 3600;         ///< 最大样本数（环形缓冲区大小）
    QString color;                 ///< 曲线颜色
    bool enabled = true;           ///< 是否启用
    QString unit;                  ///< 单位
    double scaleMin = 0.0;         ///< 显示缩放最小值
    double scaleMax = 100.0;       ///< 显示缩放最大值
};

// ─────────────────────────────────────────────────────────────
//  历史数据服务接口
// ─────────────────────────────────────────────────────────────

/// @brief 历史数据服务接口
///
/// 负责管理趋势配置、定时采集 tag 值、提供历史数据查询。
///
/// 数据流：
///   ITagService::tagValueChanged → IHistoryService → RingBuffer → UI
///
/// V1.1 范围：
/// - 趋势配置管理（增删查）
/// - 时间驱动采样（基于间隔的定时采集）
/// - 内存环形缓冲区存储
/// - 数据查询（按时间范围）
/// - 数据采样模式（Raw / Average / Min / Max / Last）
/// - CSV 导出
///
/// V1.1 不纳入：
/// - 持久化存储（SQLite/时序数据库）→ V1.2+
/// - 长时间范围查询（跨会话）→ V1.2+
/// - 数据归档/压缩 → V1.2+
/// - 实时数据订阅（WebSocket）→ V2.0+
///
class HUAYANSHARED_EXPORT IHistoryService : public QObject
{
    Q_OBJECT

public:
    explicit IHistoryService(QObject *parent = nullptr) : QObject(parent) {}
    ~IHistoryService() override = default;

    // ── 历史数据查询 ─────────────────────────────────────────

    /// @brief 查询单个 tag 的历史数据
    /// @param tagName   tag 名称
    /// @param startTime 起始时间
    /// @param endTime   结束时间
    /// @param mode      采样模式
    /// @return 数据点列表
    Q_INVOKABLE virtual QList<DataPoint> queryHistory(
        const QString &tagName,
        const QDateTime &startTime,
        const QDateTime &endTime,
        SampleMode mode = SampleMode::Raw) = 0;

    /// @brief 批量查询多个 tag 的历史数据
    /// @param tagNames  tag 名称列表
    /// @param startTime 起始时间
    /// @param endTime   结束时间
    /// @param mode      采样模式
    /// @return tag 名称到数据点列表的映射
    Q_INVOKABLE virtual QMap<QString, QList<DataPoint>> queryMultiHistory(
        const QStringList &tagNames,
        const QDateTime &startTime,
        const QDateTime &endTime,
        SampleMode mode = SampleMode::Raw) = 0;

    // ── 趋势配置管理 ─────────────────────────────────────────

    /// @brief 添加趋势配置
    /// @param config 趋势配置
    Q_INVOKABLE virtual void addTrendConfig(const TrendConfig &config) = 0;

    /// @brief 批量添加趋势配置
    /// @param configs 趋势配置列表
    Q_INVOKABLE virtual void addTrendConfigs(const QList<TrendConfig> &configs) = 0;

    /// @brief 移除趋势配置
    /// @param configId 配置 ID
    Q_INVOKABLE virtual void removeTrendConfig(const QString &configId) = 0;

    /// @brief 获取所有趋势配置
    /// @return 趋势配置列表
    Q_INVOKABLE virtual QList<TrendConfig> trendConfigs() const = 0;

    // ── 数据导出 ─────────────────────────────────────────────

    /// @brief 导出历史数据到 CSV 文件
    /// @param filePath  导出文件路径
    /// @param tagNames  要导出的 tag 名称列表
    /// @param startTime 起始时间
    /// @param endTime   结束时间
    /// @return true 导出成功
    Q_INVOKABLE virtual bool exportToCsv(
        const QString &filePath,
        const QStringList &tagNames,
        const QDateTime &startTime,
        const QDateTime &endTime) = 0;

    // ── 数据操作 ─────────────────────────────────────────────

    /// @brief 清除指定 tag 的历史数据
    /// @param tagName tag 名称
    Q_INVOKABLE virtual void clearHistory(const QString &tagName) = 0;

    /// @brief 清除所有历史数据
    Q_INVOKABLE virtual void clearAll() = 0;

signals:
    /// @brief 新数据点
    void newDataPoint(const DataPoint &point);

    /// @brief 历史数据已清除
    void historyCleared(const QString &tagName);

    /// @brief 趋势配置变化
    void trendConfigChanged();
};

#endif // HUAYAN_CORE_SERVICES_IHISTORYSERVICE_H

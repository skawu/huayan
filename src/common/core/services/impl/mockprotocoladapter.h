#ifndef HUAYAN_CORE_SERVICES_IMPL_MOCKPROTOCOLADAPTER_H
#define HUAYAN_CORE_SERVICES_IMPL_MOCKPROTOCOLADAPTER_H

#include "huayanshared_export.h"

#include "../iprotocoladapter.h"

#include <QMap>
#include <QTimer>
#include <QVariantMap>

/// @brief 模拟协议适配器
///
/// 提供三种模拟模式，无需真实硬件即可测试协议适配器接口的全生命周期：
///   - Fixed:        返回固定值
///   - Cyclic:       在 min~max 之间正弦波变化
///   - QualityChange:循环发射不同数据质量
///
/// 自动注册到 ProtocolAdapterRegistry，type 为 "mock"。
///
class HUAYANSHARED_EXPORT MockProtocolAdapter : public IProtocolAdapter
{
    Q_OBJECT

public:
    /// @brief 模拟数据产生模式
    enum class SimulationMode {
        Fixed,           ///< 固定值
        Cyclic,          ///< 正弦波周期变化
        QualityChange    ///< 数据质量状态循环
    };
    Q_ENUM(SimulationMode)

    /// @brief 单点模拟配置
    struct MockTagConfig {
        QString name;               ///< tag 名称
        QVariant value;             ///< 初始值 / 固定值
        QString dataType;           ///< 数据类型描述
        SimulationMode mode = SimulationMode::Fixed;  ///< 模拟模式
        QString description;        ///< 描述

        // Cyclic 模式参数
        double minValue = 0.0;      ///< 最小值
        double maxValue = 100.0;    ///< 最大值
        int cyclePeriodMs = 1000;   ///< 完整周期时长（毫秒）
    };

    explicit MockProtocolAdapter(QObject *parent = nullptr);
    ~MockProtocolAdapter() override;

    // ── IProtocolAdapter 接口 ──────────────────────────────────
    bool connect() override;
    void disconnect() override;
    bool isConnected() const override;
    bool readTag(const QString &tagName) override;
    bool writeTag(const QString &tagName, const QVariant &value) override;
    void configure(const QVariantMap &config) override;
    QString adapterType() const override;

    // ── 测试辅助 ──────────────────────────────────────────────

    /// @brief 设置单点固定值（若 tag 不存在则自动添加 Fixed 模式）
    void setTagConfig(const QString &name, const QVariant &fixedValue);

    /// @brief 修改已存在 tag 的模拟模式
    void setSimulationMode(const QString &name, SimulationMode mode);

    /// @brief 添加模拟 tag 配置
    void addTag(const MockTagConfig &config);

    /// @brief 手动推进一轮模拟（用于测试确定性，不依赖 QTimer）
    void stepSimulation();

    /// @brief 获取 tag 最新缓存值
    QVariant lastValue(const QString &name) const;

private:
    void startPolling();
    void stopPolling();
    void pollCycle();

    /// @brief 生成 Cyclic 模式值（正弦波）
    QVariant generateCyclicValue(const MockTagConfig &cfg, qint64 elapsedMs);

    /// @brief 生成 QualityChange 模式值并发射质量信号
    QVariant generateQualityChangeValue(const QString &name, MockTagConfig &cfg);

    /// @brief 获取 tag 当前质量索引（用于轮转）
    int currentQualityIndex(const QString &name) const;

    bool m_connected = false;
    QTimer *m_pollTimer = nullptr;
    QMap<QString, MockTagConfig> m_tags;
    QMap<QString, QVariant> m_lastValues;
    QMap<QString, int> m_qualityIndices;
    int m_pollIntervalMs = 1000;
};

#endif // HUAYAN_CORE_SERVICES_IMPL_MOCKPROTOCOLADAPTER_H

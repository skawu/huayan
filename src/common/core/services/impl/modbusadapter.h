#ifndef HUAYAN_CORE_SERVICES_IMPL_MODBUSADAPTER_H
#define HUAYAN_CORE_SERVICES_IMPL_MODBUSADAPTER_H

#include "huayanshared_export.h"

#include "../iprotocoladapter.h"
#include "../ihistoryservice.h"
#include "modbusclient.h"

#include <QMap>
#include <QTimer>
#include <QVariantMap>
#include <vector>

/// @brief ModbusAdapter — 基于 ModbusClient 的 IProtocolAdapter 实现
///
/// 提供完整的 Modbus TCP 协议适配能力：
///   - 自动重连 + 指数退避（可配置最大重试次数）
///   - 可配置连接/读取超时
///   - 批量读取优化（合并连续地址）
///   - 连接状态跟踪（stateChanged 信号）
///   - 错误分类（NoResponse/CrcError/AddressError/ProtocolException/ConnectionError）
///   - 模拟/测试模式（无需物理设备）
///
/// 内部使用 ModbusClient 封装 libmodbus 交互，保持职责分离。
///
class HUAYANSHARED_EXPORT ModbusAdapter : public IProtocolAdapter
{
    Q_OBJECT

public:
    explicit ModbusAdapter(QObject *parent = nullptr);
    ~ModbusAdapter() override;

    // ── IProtocolAdapter 接口 ──────────────────────────────────
    bool connect() override;
    void disconnect() override;
    bool isConnected() const override;
    bool readTag(const QString &tagName) override;
    bool writeTag(const QString &tagName, const QVariant &value) override;
    void configure(const QVariantMap &config) override;
    QString adapterType() const override;

    // ── 测试辅助 ──────────────────────────────────────────────

    /// @brief 设置已连接的测试套接字（绕过网络连接）
    void setTestSocket(int fd);

    // ── 模拟模式 ──────────────────────────────────────────────

    /// @brief 启用/禁用模拟模式
    void setSimulationMode(bool enabled);
    bool simulationMode() const;

    /// @brief 配置模拟模式的测试数据
    /// @param simulatedData QVariantMap: { "tagName": { "address": int, "value": uint16, "registerType": str } }
    void configureSimulationData(const QVariantMap &simulatedData);

    // ── 诊断 ──────────────────────────────────────────────────

    /// @brief 获取最近一次错误分类
    ModbusErrorType lastErrorType() const;

    /// @brief 获取连续错误计数
    int consecutiveErrors() const;

    /// @brief 获取当前连接状态
    ModbusConnectionState connectionState() const;

    /// @brief 获取当前重连尝试次数
    int reconnectAttempts() const;

    /// @brief 获取最大重连次数（0 = 无限制）
    int maxReconnectRetries() const;

    // ── 轮询控制 ──────────────────────────────────────────────
    Q_INVOKABLE void startPolling();
    Q_INVOKABLE void stopPolling();
    bool isPolling() const;

    // ── ModbusClient 访问（测试用）─────────────────────────────

    /// @brief 获取内部 ModbusClient 引用（测试/诊断用）
    ModbusClient &client();

signals:
    /// @brief 连接状态变化
    /// @param state 新的连接状态
    void stateChanged(int state);

    /// @brief 发生可分类错误
    /// @param errorType 错误类型（对应 ModbusErrorType 枚举值）
    /// @param description 错误描述
    void errorOccurred(int errorType, const QString &description);

    /// @brief 轮询周期完成
    void pollCycleCompleted(int pointCount, int successCount);

    /// @brief 数据质量变化（转发自 IProtocolAdapter）
    void tagQualityReceived(const QString &tagName, int quality, const QString &description);

    /// @brief 重连尝试信号
    void reconnectAttempted();

private slots:
    void onPollTimer();
    void onReconnectTimer();

private:
    struct TagPoint {
        int address = 0;
        int quantity = 1;
        int slaveId = 1;
        QString registerType = QStringLiteral("holding");
        QString dataType = QStringLiteral("uint16");
        double scale = 1.0;
        double offset = 0.0;
        uint16_t simulatedValue = 0; ///< 模拟模式默认值
    };

    // ── 连接管理 ──────────────────────────────────────────────
    bool ensureConnected();
    void updateConnectionState(ModbusConnectionState newState);
    void startReconnection();
    int currentBackoffMs() const;

    // ── 寄存器读写 ────────────────────────────────────────────
    bool readHoldingRegisters(const TagPoint &point, std::vector<uint16_t> &dest);
    bool readInputRegisters(const TagPoint &point, std::vector<uint16_t> &dest);
    bool readCoils(const TagPoint &point, std::vector<uint8_t> &dest);
    QVariant convertRawValue(const std::vector<uint16_t> &raw, const TagPoint &point) const;
    void emitTagValueWithQuality(const QString &tagName, const QVariant &value, DataQuality quality);

    /// @brief 执行单点读取（含重试逻辑）
    bool readTagInternal(const QString &tagName);

    /// @brief 执行单点写入（含重试逻辑）
    bool writeTagInternal(const QString &tagName, const QVariant &value);

    /// @brief 批量读取 holding/input 寄存器（合并连续地址）
    int pollBatchRegisters();

    // ── 成员变量 ──────────────────────────────────────────────
    ModbusClient m_client;
    QTimer *m_pollTimer = nullptr;
    QTimer *m_reconnectTimer = nullptr;

    // 配置
    QString m_host;
    int m_port = 502;
    int m_timeoutMs = 1000;
    int m_retryCount = 3;
    int m_reconnectIntervalMs = 5000;
    int m_maxReconnectRetries = 10;   ///< 0 = 无限重连
    QMap<QString, TagPoint> m_points;
    bool m_simulationMode = false;
    int m_pollingIntervalMs = 1000;

    // 状态
    bool m_connecting = false;
    int m_consecutiveErrors = 0;
    int m_reconnectAttempts = 0;
    ModbusConnectionState m_lastEmittedState = ModbusConnectionState::Disconnected;

    // 常量
    static constexpr int MAX_CONSECUTIVE_ERRORS = 3;
    static constexpr int MAX_RECONNECT_DELAY_MS = 60000;
    static constexpr int MAX_REGISTER_QUANTITY_BATCH = 125;
};

#endif

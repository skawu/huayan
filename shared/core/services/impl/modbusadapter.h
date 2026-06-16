#ifndef HUAYAN_CORE_SERVICES_IMPL_MODBUSADAPTER_H
#define HUAYAN_CORE_SERVICES_IMPL_MODBUSADAPTER_H

#include "../iprotocoladapter.h"
#include "../ihistoryservice.h"

#include <QMap>
#include <QTimer>
#include <QVariantMap>
#include <vector>

struct _modbus;

/// @brief Modbus 错误分类
enum class ModbusErrorType {
    NoError,           ///< 无错误
    NoResponse,        ///< 无响应（超时）
    CrcError,          ///< CRC 校验错误
    AddressError,      ///< 地址越界
    ProtocolException, ///< 协议异常（功能码不支持等）
    ConnectionError    ///< 连接错误（连接断开、管道断）
};

/// @brief 将 libmodbus errno 值分类为 ModbusErrorType
ModbusErrorType classifyModbusError(int modbusErrno);

class ModbusAdapter : public IProtocolAdapter
{
    Q_OBJECT

public:
    explicit ModbusAdapter(QObject *parent = nullptr);
    ~ModbusAdapter() override;

    bool connect() override;
    void disconnect() override;
    bool isConnected() const override;
    bool readTag(const QString &tagName) override;
    bool writeTag(const QString &tagName, const QVariant &value) override;
    void configure(const QVariantMap &config) override;
    QString adapterType() const override;

    /// @brief Set a pre-connected socket for testing (bypasses network connect).
    /// @param fd  TCP socket file descriptor
    void setTestSocket(int fd);

    /// @brief 启用/禁用模拟模式（测试用）
    void setSimulationMode(bool enabled);
    bool simulationMode() const;

    /// @brief 获取最近一次 modbus 错误分类
    ModbusErrorType lastErrorType() const;

    /// @brief 获取连续错误计数（测试/诊断用）
    int consecutiveErrors() const;

    Q_INVOKABLE void startPolling();
    Q_INVOKABLE void stopPolling();

signals:
    void pollCycleCompleted(int pointCount, int successCount);
    void tagQualityReceived(const QString &tagName, int quality, const QString &description);
    /// @brief 重连尝试信号（测试用）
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
    };

    bool ensureConnected();
    bool readHoldingRegisters(const TagPoint &point, std::vector<uint16_t> &dest);
    bool readInputRegisters(const TagPoint &point, std::vector<uint16_t> &dest);
    bool readCoils(const TagPoint &point, std::vector<uint8_t> &dest);
    QVariant convertRawValue(const std::vector<uint16_t> &raw, const TagPoint &point) const;
    void emitTagValueWithQuality(const QString &tagName, const QVariant &value, DataQuality quality);

    /// @brief 触发重连流程（停止当前连接，启动重连定时器）
    void startReconnection();

    /// @brief 计算当前指数退避延迟（毫秒）
    int currentBackoffMs() const;

    /// @brief 执行单点读取（含重试逻辑）
    bool readTagInternal(const QString &tagName);

    /// @brief 执行单点写入（含重试逻辑）
    bool writeTagInternal(const QString &tagName, const QVariant &value);

    /// @brief 批量读取 holding/input 寄存器（合并连续地址）
    /// @return 成功读取的点位数
    int pollBatchRegisters();

    struct _modbus *m_ctx = nullptr;
    QTimer *m_pollTimer = nullptr;
    QTimer *m_reconnectTimer = nullptr;

    QString m_host;
    int m_port = 502;
    int m_timeoutMs = 1000;
    int m_retryCount = 3;
    int m_reconnectIntervalMs = 5000;
    QMap<QString, TagPoint> m_points;
    bool m_connected = false;
    bool m_connecting = false;
    int m_pollingIntervalMs = 1000;
    int m_consecutiveErrors = 0;
    int m_reconnectAttempts = 0;
    ModbusErrorType m_lastErrorType = ModbusErrorType::NoError;
    bool m_simulationMode = false;
    QMap<int, uint16_t> m_simulatedHoldingRegisters; ///< 模拟模式下存储写入值

    static constexpr int MAX_CONSECUTIVE_ERRORS = 3;
    static constexpr int MAX_RECONNECT_DELAY_MS = 60000;
    static constexpr int MAX_REGISTER_QUANTITY_BATCH = 125;
};

#endif

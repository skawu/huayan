#ifndef HUAYAN_CORE_SERVICES_IMPL_MODBUSADAPTER_H
#define HUAYAN_CORE_SERVICES_IMPL_MODBUSADAPTER_H

#include "../iprotocoladapter.h"
#include "../ihistoryservice.h"

#include <QMap>
#include <QTimer>
#include <QVariantMap>

struct _modbus;

/// @brief Modbus TCP 协议适配器
///
/// 实现 IProtocolAdapter 接口，通过 libmodbus 读取/写入 Modbus TCP 从站。
///
/// 支持：
/// - 保持寄存器（Holding Register）只读/读写
/// - 输入寄存器（Input Register）只读
/// - 线圈（Coil）读写
/// - 离散输入（Discrete Input）只读
/// - 轮询间隔配置
/// - 断线重连
/// - 数据质量状态
///
class ModbusAdapter : public IProtocolAdapter
{
    Q_OBJECT

public:
    explicit ModbusAdapter(QObject *parent = nullptr);
    ~ModbusAdapter() override;

    // ── IProtocolAdapter 接口 ──
    bool connect() override;
    void disconnect() override;
    bool isConnected() const override;
    bool readTag(const QString &tagName) override;
    bool writeTag(const QString &tagName, const QVariant &value) override;
    void configure(const QVariantMap &config) override;
    QString adapterType() const override;

    /// @brief 开始轮询所有已配置的点位
    Q_INVOKABLE void startPolling();

    /// @brief 停止轮询
    Q_INVOKABLE void stopPolling();

signals:
    /// @brief 轮询周期完成的信号
    void pollCycleCompleted(int pointCount, int successCount);

private slots:
    void onPollTimer();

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
    bool readHoldingRegisters(const TagPoint &point, uint16_t *dest);
    bool readInputRegisters(const TagPoint &point, uint16_t *dest);
    bool readCoils(const TagPoint &point, uint8_t *dest);
    QVariant convertRawValue(const uint16_t *raw, int count, const TagPoint &point) const;
    void updateTagWithQuality(const QString &tagName, const QVariant &value, DataQuality quality);

    struct _modbus *m_ctx = nullptr;
    QTimer *m_pollTimer = nullptr;

    // 连接配置
    QString m_host;
    int m_port = 502;
    int m_timeoutMs = 1000;
    int m_retryCount = 3;
    int m_reconnectIntervalMs = 5000;

    // 点位映射：tagName → TagPoint
    QMap<QString, TagPoint> m_points;

    // 状态
    bool m_connected = false;
    bool m_connecting = false;
    int m_pollingIntervalMs = 1000;
    int m_consecutiveErrors = 0;
    static constexpr int MAX_CONSECUTIVE_ERRORS = 3;
};

#endif // HUAYAN_CORE_SERVICES_IMPL_MODBUSADAPTER_H

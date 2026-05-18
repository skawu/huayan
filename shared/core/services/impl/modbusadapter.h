#ifndef HUAYAN_CORE_SERVICES_IMPL_MODBUSADAPTER_H
#define HUAYAN_CORE_SERVICES_IMPL_MODBUSADAPTER_H

#include "../iprotocoladapter.h"
#include "../ihistoryservice.h"

#include <QMap>
#include <QTimer>
#include <QVariantMap>

struct _modbus;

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

    Q_INVOKABLE void startPolling();
    Q_INVOKABLE void stopPolling();

signals:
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

    struct _modbus *m_ctx = nullptr;
    QTimer *m_pollTimer = nullptr;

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
    static constexpr int MAX_CONSECUTIVE_ERRORS = 3;
};

#endif

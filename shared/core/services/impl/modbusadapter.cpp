#include "modbusadapter.h"
#include <QDebug>

extern "C" {
#include <modbus.h>
}

ModbusAdapter::ModbusAdapter(QObject *parent)
    : IProtocolAdapter(parent)
    , m_pollTimer(new QTimer(this))
{
    QObject::connect(m_pollTimer, &QTimer::timeout, this, &ModbusAdapter::onPollTimer);
}

ModbusAdapter::~ModbusAdapter()
{
    stopPolling();
    disconnect();
}

void ModbusAdapter::configure(const QVariantMap &config)
{
    m_host = config.value(QStringLiteral("host")).toString();
    m_port = config.value(QStringLiteral("port"), 502).toInt();
    m_timeoutMs = config.value(QStringLiteral("timeoutMs"), 1000).toInt();
    m_retryCount = config.value(QStringLiteral("retryCount"), 3).toInt();
    m_reconnectIntervalMs = config.value(QStringLiteral("reconnectIntervalMs"), 5000).toInt();
    m_pollingIntervalMs = config.value(QStringLiteral("pollingIntervalMs"), 1000).toInt();

    m_points.clear();
    const QVariantList mappings = config.value(QStringLiteral("tagMappings")).toList();
    for (const QVariant &m : mappings) {
        const QVariantMap mapping = m.toMap();
        TagPoint point;
        point.address = mapping.value(QStringLiteral("address"), 0).toInt();
        point.quantity = mapping.value(QStringLiteral("quantity"), 1).toInt();
        point.slaveId = mapping.value(QStringLiteral("slaveId"), 1).toInt();
        point.registerType = mapping.value(QStringLiteral("registerType"), QStringLiteral("holding")).toString();
        point.dataType = mapping.value(QStringLiteral("dataType"), QStringLiteral("uint16")).toString();
        point.scale = mapping.value(QStringLiteral("scale"), 1.0).toDouble();
        point.offset = mapping.value(QStringLiteral("offset"), 0.0).toDouble();

        const QString tagName = mapping.value(QStringLiteral("tagName")).toString();
        if (!tagName.isEmpty()) {
            m_points.insert(tagName, point);
        }
    }
}

QString ModbusAdapter::adapterType() const { return QStringLiteral("modbusTcp"); }

bool ModbusAdapter::connect()
{
    if (m_connected) return true;
    if (m_connecting) return false;
    m_connecting = true;

    if (m_ctx) { ::modbus_free(m_ctx); m_ctx = nullptr; }

    m_ctx = ::modbus_new_tcp(m_host.toUtf8().constData(), m_port);
    if (!m_ctx) {
        m_connecting = false;
        emit connectionError(QStringLiteral("modbus_new_tcp failed"));
        return false;
    }
    ::modbus_set_slave(m_ctx, 1);
    struct timeval tv; tv.tv_sec = m_timeoutMs / 1000; tv.tv_usec = (m_timeoutMs % 1000) * 1000;
    ::modbus_set_response_timeout(m_ctx, tv.tv_sec, tv.tv_usec);

    if (::modbus_connect(m_ctx) == -1) {
        const QString err = QString::fromUtf8(::modbus_strerror(errno));
        ::modbus_free(m_ctx); m_ctx = nullptr; m_connecting = false;
        emit connectionError(err); return false;
    }
    m_connected = true; m_connecting = false; m_consecutiveErrors = 0;
    emit connected(); return true;
}

void ModbusAdapter::disconnect()
{
    if (m_ctx) { ::modbus_close(m_ctx); ::modbus_free(m_ctx); m_ctx = nullptr; }
    if (m_connected) { m_connected = false; emit disconnected(); }
    m_connecting = false;
}

bool ModbusAdapter::isConnected() const { return m_connected; }
bool ModbusAdapter::ensureConnected() { return m_connected || connect(); }

bool ModbusAdapter::readTag(const QString &tagName)
{
    auto it = m_points.find(tagName);
    if (it == m_points.end()) return false;
    if (!ensureConnected()) return false;

    const TagPoint &point = it.value();
    ::modbus_set_slave(m_ctx, point.slaveId);
    uint16_t raw[4] = {0}; bool ok = false;

    if (point.registerType == QStringLiteral("holding"))
        ok = (::modbus_read_registers(m_ctx, point.address, point.quantity, raw) != -1);
    else if (point.registerType == QStringLiteral("input"))
        ok = (::modbus_read_input_registers(m_ctx, point.address, point.quantity, raw) != -1);
    else if (point.registerType == QStringLiteral("coil")) {
        uint8_t coil = 0;
        ok = (::modbus_read_bits(m_ctx, point.address, point.quantity, &coil) != -1);
        if (ok) emit tagValueReceived(tagName, QVariant(coil ? 1 : 0));
        return ok;
    }

    if (ok) emit tagValueReceived(tagName, convertRawValue(raw, point.quantity, point));
    return ok;
}

bool ModbusAdapter::writeTag(const QString &tagName, const QVariant &value)
{
    auto it = m_points.find(tagName);
    if (it == m_points.end()) { emit tagValueWritten(tagName, false); return false; }
    if (!ensureConnected()) { emit tagValueWritten(tagName, false); return false; }

    const TagPoint &point = it.value();
    ::modbus_set_slave(m_ctx, point.slaveId);
    bool ok = false;

    if (point.registerType == QStringLiteral("coil"))
        ok = ::modbus_write_bit(m_ctx, point.address, value.toBool() ? 1 : 0) != -1;
    else if (point.registerType == QStringLiteral("holding"))
        ok = ::modbus_write_register(m_ctx, point.address, static_cast<uint16_t>(value.toUInt())) != -1;

    emit tagValueWritten(tagName, ok);
    return ok;
}

QVariant ModbusAdapter::convertRawValue(const uint16_t *raw, int count, const TagPoint &point) const
{
    Q_UNUSED(count);
    if (point.dataType == QStringLiteral("uint16"))
        return QVariant(raw[0] * point.scale + point.offset);
    if (point.dataType == QStringLiteral("int16"))
        return QVariant(static_cast<double>(static_cast<int16_t>(raw[0])) * point.scale + point.offset);
    if (point.dataType == QStringLiteral("float32") && count >= 2) {
        uint32_t u32 = (static_cast<uint32_t>(raw[0]) << 16) | raw[1]; float f;
        memcpy(&f, &u32, sizeof(f));
        return QVariant(static_cast<double>(f) * point.scale + point.offset);
    }
    if ((point.dataType == QStringLiteral("uint32") || point.dataType == QStringLiteral("int32")) && count >= 2) {
        uint32_t u32 = (static_cast<uint32_t>(raw[0]) << 16) | raw[1];
        if (point.dataType == QStringLiteral("int32"))
            return QVariant(static_cast<double>(static_cast<int32_t>(u32)) * point.scale + point.offset);
        return QVariant(static_cast<double>(u32) * point.scale + point.offset);
    }
    return QVariant(raw[0]);
}

void ModbusAdapter::startPolling() { m_pollTimer->start(m_pollingIntervalMs); }
void ModbusAdapter::stopPolling() { m_pollTimer->stop(); }

void ModbusAdapter::onPollTimer()
{
    if (m_points.isEmpty()) return;
    if (!ensureConnected()) { emit pollCycleCompleted(m_points.size(), 0); return; }
    int ok = 0;
    for (auto it = m_points.constBegin(); it != m_points.constEnd(); ++it)
        if (readTag(it.key())) ok++;
    emit pollCycleCompleted(m_points.size(), ok);
}

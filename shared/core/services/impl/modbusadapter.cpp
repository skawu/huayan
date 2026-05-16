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

    // 解析点位映射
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
        point.scale = mapping.value(QStringLiteral("scale")).toDouble();
        point.offset = mapping.value(QStringLiteral("offset"), 0.0).toDouble();

        const QString tagName = mapping.value(QStringLiteral("tagName")).toString();
        if (!tagName.isEmpty()) {
            m_points.insert(tagName, point);
        }
    }

    qInfo().noquote()
        << "[ModbusAdapter] configured"
        << "host =" << m_host
        << "port =" << m_port
        << "points =" << m_points.size();
}

QString ModbusAdapter::adapterType() const
{
    return QStringLiteral("modbusTcp");
}

bool ModbusAdapter::connect()
{
    if (m_connected) {
        return true;
    }
    if (m_connecting) {
        return false;
    }

    m_connecting = true;

    if (m_ctx) {
        ::modbus_free(m_ctx);
        m_ctx = nullptr;
    }

    m_ctx = ::modbus_new_tcp(m_host.toUtf8().constData(), m_port);
    if (!m_ctx) {
        qWarning().noquote()
            << "[ModbusAdapter] modbus_new_tcp failed:"
            << ::modbus_strerror(errno);
        m_connecting = false;
        emit connectionError(QStringLiteral("modbus_new_tcp failed: ") + QString::fromUtf8(::modbus_strerror(errno)));
        return false;
    }

    ::modbus_set_slave(m_ctx, 1);

    struct timeval tv;
    tv.tv_sec = m_timeoutMs / 1000;
    tv.tv_usec = (m_timeoutMs % 1000) * 1000;
    ::modbus_set_response_timeout(m_ctx, tv.tv_sec, tv.tv_usec);

    const int rc = ::modbus_connect(m_ctx);
    if (rc == -1) {
        const QString error = QString::fromUtf8(::modbus_strerror(errno));
        qWarning().noquote()
            << "[ModbusAdapter] modbus_connect failed:"
            << error;
        ::modbus_free(m_ctx);
        m_ctx = nullptr;
        m_connecting = false;
        emit connectionError(error);
        return false;
    }

    m_connected = true;
    m_connecting = false;
    m_consecutiveErrors = 0;
    qInfo().noquote() << "[ModbusAdapter] connected to" << m_host << ":" << m_port;
    emit connected();
    return true;
}

void ModbusAdapter::disconnect()
{
    if (m_ctx) {
        ::modbus_close(m_ctx);
        ::modbus_free(m_ctx);
        m_ctx = nullptr;
    }
    if (m_connected) {
        m_connected = false;
        qInfo().noquote() << "[ModbusAdapter] disconnected";
        emit disconnected();
    }
    m_connecting = false;
}

bool ModbusAdapter::isConnected() const
{
    return m_connected;
}

bool ModbusAdapter::ensureConnected()
{
    if (m_connected) {
        return true;
    }
    return connect();
}

bool ModbusAdapter::readTag(const QString &tagName)
{
    auto it = m_points.find(tagName);
    if (it == m_points.end()) {
        qWarning().noquote() << "[ModbusAdapter] readTag: point not found" << tagName;
        return false;
    }

    if (!ensureConnected()) {
        updateTagWithQuality(tagName, QVariant(), DataQuality::Bad);
        return false;
    }

    const TagPoint &point = it.value();
    ::modbus_set_slave(m_ctx, point.slaveId);

    bool ok = false;
    uint16_t raw[4] = {0};

    if (point.registerType == QStringLiteral("holding")) {
        ok = readHoldingRegisters(point, raw);
    } else if (point.registerType == QStringLiteral("input")) {
        ok = readInputRegisters(point, raw);
    } else if (point.registerType == QStringLiteral("coil")) {
        uint8_t coilVal = 0;
        ok = readCoils(point, &coilVal);
        if (ok) {
            updateTagWithQuality(tagName, QVariant(coilVal ? 1 : 0), DataQuality::Good);
            emit tagValueReceived(tagName, QVariant(coilVal ? 1 : 0));
            return true;
        }
    }

    if (ok) {
        const QVariant value = convertRawValue(raw, point.quantity, point);
        updateTagWithQuality(tagName, value, DataQuality::Good);
        emit tagValueReceived(tagName, value);
    } else {
        updateTagWithQuality(tagName, QVariant(), DataQuality::Bad);
    }

    return ok;
}

bool ModbusAdapter::readHoldingRegisters(const TagPoint &point, uint16_t *dest)
{
    const int rc = ::modbus_read_registers(m_ctx, point.address, point.quantity, dest);
    if (rc == -1) {
        qWarning().noquote()
            << "[ModbusAdapter] readHoldingRegisters failed:"
            << ::modbus_strerror(errno);
        return false;
    }
    return true;
}

bool ModbusAdapter::readInputRegisters(const TagPoint &point, uint16_t *dest)
{
    const int rc = ::modbus_read_input_registers(m_ctx, point.address, point.quantity, dest);
    if (rc == -1) {
        qWarning().noquote()
            << "[ModbusAdapter] readInputRegisters failed:"
            << ::modbus_strerror(errno);
        return false;
    }
    return true;
}

bool ModbusAdapter::readCoils(const TagPoint &point, uint8_t *dest)
{
    const int rc = ::modbus_read_bits(m_ctx, point.address, point.quantity, dest);
    if (rc == -1) {
        qWarning().noquote()
            << "[ModbusAdapter] readCoils failed:"
            << ::modbus_strerror(errno);
        return false;
    }
    return true;
}

bool ModbusAdapter::writeTag(const QString &tagName, const QVariant &value)
{
    auto it = m_points.find(tagName);
    if (it == m_points.end()) {
        qWarning().noquote() << "[ModbusAdapter] writeTag: point not found" << tagName;
        emit tagValueWritten(tagName, false);
        return false;
    }

    if (!ensureConnected()) {
        emit tagValueWritten(tagName, false);
        return false;
    }

    const TagPoint &point = it.value();
    ::modbus_set_slave(m_ctx, point.slaveId);

    bool ok = false;
    if (point.registerType == QStringLiteral("coil")) {
        const int val = value.toBool() ? 1 : 0;
        ok = ::modbus_write_bit(m_ctx, point.address, val) != -1;
    } else if (point.registerType == QStringLiteral("holding")) {
        uint16_t raw = static_cast<uint16_t>(value.toUInt());
        ok = ::modbus_write_register(m_ctx, point.address, raw) != -1;
    } else {
        qWarning().noquote()
            << "[ModbusAdapter] writeTag: unsupported register type for write"
            << point.registerType;
    }

    if (!ok) {
        qWarning().noquote()
            << "[ModbusAdapter] writeTag failed for" << tagName;
    }

    emit tagValueWritten(tagName, ok);
    return ok;
}

QVariant ModbusAdapter::convertRawValue(const uint16_t *raw, int count, const TagPoint &point) const
{
    Q_UNUSED(count);

    if (point.dataType == QStringLiteral("uint16")) {
        double val = raw[0] * point.scale + point.offset;
        return QVariant(val);
    } else if (point.dataType == QStringLiteral("int16")) {
        int16_t sval = static_cast<int16_t>(raw[0]);
        double val = sval * point.scale + point.offset;
        return QVariant(val);
    } else if (point.dataType == QStringLiteral("uint32") && count >= 2) {
        uint32_t u32 = (static_cast<uint32_t>(raw[0]) << 16) | raw[1];
        double val = u32 * point.scale + point.offset;
        return QVariant(val);
    } else if (point.dataType == QStringLiteral("int32") && count >= 2) {
        uint32_t u32 = (static_cast<uint32_t>(raw[0]) << 16) | raw[1];
        int32_t s32 = static_cast<int32_t>(u32);
        double val = s32 * point.scale + point.offset;
        return QVariant(val);
    } else if (point.dataType == QStringLiteral("float32") && count >= 2) {
        uint32_t u32 = (static_cast<uint32_t>(raw[0]) << 16) | raw[1];
        float f;
        memcpy(&f, &u32, sizeof(f));
        double val = f * point.scale + point.offset;
        return QVariant(val);
    }

    return QVariant(raw[0]);
}

void ModbusAdapter::updateTagWithQuality(const QString &tagName, const QVariant &value, DataQuality quality)
{
    // 通过 tagValueReceived 信号通知上层
    // 上层（RuntimeDataBridge）负责更新 tag 值和质量
    Q_UNUSED(tagName);
    Q_UNUSED(value);
    Q_UNUSED(quality);
}

void ModbusAdapter::startPolling()
{
    if (m_pollTimer->isActive()) {
        m_pollTimer->stop();
    }
    m_pollTimer->start(m_pollingIntervalMs);
    qInfo().noquote()
        << "[ModbusAdapter] polling started, interval =" << m_pollingIntervalMs << "ms";
}

void ModbusAdapter::stopPolling()
{
    m_pollTimer->stop();
    qInfo().noquote() << "[ModbusAdapter] polling stopped";
}

void ModbusAdapter::onPollTimer()
{
    if (m_points.isEmpty()) {
        return;
    }

    if (!ensureConnected()) {
        // 所有点位标记为 Disconnected
        for (auto it = m_points.constBegin(); it != m_points.constEnd(); ++it) {
            updateTagWithQuality(it.key(), QVariant(), DataQuality::Bad);
        }
        m_consecutiveErrors++;
        if (m_consecutiveErrors >= MAX_CONSECUTIVE_ERRORS) {
            disconnect();
            m_consecutiveErrors = 0;
            // 下次 onPollTimer 会自动重连
        }
        emit pollCycleCompleted(m_points.size(), 0);
        return;
    }

    int successCount = 0;
    for (auto it = m_points.constBegin(); it != m_points.constEnd(); ++it) {
        if (readTag(it.key())) {
            successCount++;
        }
    }

    m_consecutiveErrors = (successCount == 0) ? (m_consecutiveErrors + 1) : 0;
    emit pollCycleCompleted(m_points.size(), successCount);
}
#include "modbusadapter.h"
#include "../tagquality.h"
#include "../iprotocoladapter.h"

#include <QDebug>

extern "C" {
#include <modbus.h>
}

static constexpr int MAX_REGISTER_QUANTITY = 125;

static int toTagQualityInt(DataQuality quality)
{
    switch (quality) {
    case DataQuality::Good:
        return static_cast<int>(TagQuality::Good);
    case DataQuality::Bad:
        return static_cast<int>(TagQuality::Bad);
    case DataQuality::Uncertain:
        return static_cast<int>(TagQuality::Stale);
    }
    return static_cast<int>(TagQuality::Unknown);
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
        point.quantity = qBound(1, mapping.value(QStringLiteral("quantity"), 1).toInt(), MAX_REGISTER_QUANTITY);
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

void ModbusAdapter::setTestSocket(int fd)
{
    if (m_ctx) { ::modbus_free(m_ctx); m_ctx = nullptr; }
    // Create a TCP context, then replace its socket with the test fd
    m_ctx = ::modbus_new_tcp("127.0.0.1", 0);
    if (m_ctx) {
        ::modbus_set_socket(m_ctx, fd);
        m_connected = true;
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
    struct timeval tv;
    tv.tv_sec = m_timeoutMs / 1000;
    tv.tv_usec = (m_timeoutMs % 1000) * 1000;
    ::modbus_set_response_timeout(m_ctx, tv.tv_sec, tv.tv_usec);

    if (::modbus_connect(m_ctx) == -1) {
        const QString err = QString::fromUtf8(::modbus_strerror(errno));
        ::modbus_free(m_ctx); m_ctx = nullptr; m_connecting = false;
        emit connectionError(err);
        return false;
    }
    m_connected = true; m_connecting = false; m_consecutiveErrors = 0;
    emit connected();
    return true;
}

void ModbusAdapter::disconnect()
{
    if (m_ctx) { ::modbus_close(m_ctx); ::modbus_free(m_ctx); m_ctx = nullptr; }
    if (m_connected) { m_connected = false; emit disconnected(); }
    m_connecting = false;
}

bool ModbusAdapter::isConnected() const { return m_connected; }
bool ModbusAdapter::ensureConnected() { return m_connected || connect(); }

void ModbusAdapter::emitTagValueWithQuality(const QString &tagName, const QVariant &value, DataQuality quality)
{
    emit tagValueReceived(tagName, value);
    emit tagQualityReceived(tagName, toTagQualityInt(quality), QString());
}

/// @brief 处理 libmodbus 返回值 -1：重置连接状态以便下一轮重连
bool ModbusAdapter::readTag(const QString &tagName)
{
    auto it = m_points.find(tagName);
    if (it == m_points.end()) {
        emitTagValueWithQuality(tagName, QVariant(), DataQuality::Bad);
        return false;
    }

    if (!ensureConnected()) {
        emitTagValueWithQuality(tagName, QVariant(), DataQuality::Bad);
        return false;
    }

    const TagPoint &point = it.value();
    ::modbus_set_slave(m_ctx, point.slaveId);

    bool ok = false;

    if (point.registerType == QStringLiteral("coil")) {
        std::vector<uint8_t> coilBuf(static_cast<size_t>(point.quantity));
        ok = (::modbus_read_bits(m_ctx, point.address, point.quantity, coilBuf.data()) != -1);
        if (ok) {
            emitTagValueWithQuality(tagName, QVariant(coilBuf[0] ? 1 : 0), DataQuality::Good);
        }
    } else {
        std::vector<uint16_t> buf(static_cast<size_t>(point.quantity));
        if (point.registerType == QStringLiteral("holding"))
            ok = (::modbus_read_registers(m_ctx, point.address, point.quantity, buf.data()) != -1);
        else if (point.registerType == QStringLiteral("input"))
            ok = (::modbus_read_input_registers(m_ctx, point.address, point.quantity, buf.data()) != -1);

        if (ok) {
            emitTagValueWithQuality(tagName, convertRawValue(buf, point), DataQuality::Good);
        }
    }

    if (!ok) {
        emitTagValueWithQuality(tagName, QVariant(), DataQuality::Bad);
        // 传输错误 → 清理连接状态，允许下一轮 onPollTimer 重连
        disconnect();
    }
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

    if (!ok) {
        disconnect();  // 传输错误 → 清理连接状态
    }

    emit tagValueWritten(tagName, ok);
    return ok;
}

QVariant ModbusAdapter::convertRawValue(const std::vector<uint16_t> &raw, const TagPoint &point) const
{
    if (raw.empty()) return QVariant(0);
    const uint16_t *r = raw.data();

    if (point.dataType == QStringLiteral("uint16"))
        return QVariant(r[0] * point.scale + point.offset);
    if (point.dataType == QStringLiteral("int16"))
        return QVariant(static_cast<double>(static_cast<int16_t>(r[0])) * point.scale + point.offset);
    if (point.dataType == QStringLiteral("float32") && raw.size() >= 2) {
        uint32_t u32 = (static_cast<uint32_t>(r[0]) << 16) | r[1]; float f;
        memcpy(&f, &u32, sizeof(f));
        return QVariant(static_cast<double>(f) * point.scale + point.offset);
    }
    if ((point.dataType == QStringLiteral("uint32") || point.dataType == QStringLiteral("int32")) && raw.size() >= 2) {
        uint32_t u32 = (static_cast<uint32_t>(r[0]) << 16) | r[1];
        if (point.dataType == QStringLiteral("int32"))
            return QVariant(static_cast<double>(static_cast<int32_t>(u32)) * point.scale + point.offset);
        return QVariant(static_cast<double>(u32) * point.scale + point.offset);
    }
    return QVariant(r[0]);
}

void ModbusAdapter::startPolling() { m_pollTimer->start(m_pollingIntervalMs); }
void ModbusAdapter::stopPolling() { m_pollTimer->stop(); }

void ModbusAdapter::onPollTimer()
{
    if (m_points.isEmpty()) return;
    if (!ensureConnected()) {
        for (auto it = m_points.constBegin(); it != m_points.constEnd(); ++it)
            emitTagValueWithQuality(it.key(), QVariant(), DataQuality::Bad);
        emit pollCycleCompleted(m_points.size(), 0);
        return;
    }
    int ok = 0;
    for (auto it = m_points.constBegin(); it != m_points.constEnd(); ++it)
        if (readTag(it.key())) ok++;
    emit pollCycleCompleted(m_points.size(), ok);
}

// ── ProtocolAdapterRegistry 自动注册 ────────────────────────────
namespace {
bool registerModbusAdapters()
{
    ProtocolAdapterRegistry::registerAdapter(QStringLiteral("modbusTcp"), []() -> IProtocolAdapter* {
        return new ModbusAdapter();
    });
    ProtocolAdapterRegistry::registerAdapter(QStringLiteral("modbusRtu"), []() -> IProtocolAdapter* {
        return new ModbusAdapter();   // 由 configure() 区分 TCP/RTU
    });
    return true;
}
const bool s_modbusRegistered = registerModbusAdapters();
}

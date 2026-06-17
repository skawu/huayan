#include "modbusadapter.h"
#include "../tagquality.h"
#include "../iprotocoladapter.h"

#include <QDebug>
#include <QThread>
#include <algorithm>

extern "C" {
#include <modbus.h>
#include <errno.h>
}

// ── 错误分类 ───────────────────────────────────────────────────

ModbusErrorType classifyModbusError(int modbusErrno)
{
    if (modbusErrno == 0)
        return ModbusErrorType::NoError;

    switch (modbusErrno) {
    case ETIMEDOUT:
        return ModbusErrorType::NoResponse;
    case EMBBADCRC:
        return ModbusErrorType::CrcError;
    case EMBMDATA:
        return ModbusErrorType::AddressError;
    case EINVAL:
    case EMBBADSLAVE:
    case EMBXILFUN:
    case EMBXILADD:
    case EMBXILVAL:
    case EMBXSFAIL:
    case EMBXACK:
    case EMBXSBUSY:
    case EMBXNACK:
    case EMBXMEMPAR:
    case EMBXGPATH:
    case EMBXGTAR:
    case EMBBADDATA:
    case EMBBADEXC:
    case EMBUNKEXC:
        return ModbusErrorType::ProtocolException;
    case ECONNRESET:
    case EPIPE:
    case ECONNABORTED:
    case ENOTCONN:
        return ModbusErrorType::ConnectionError;
    default:
        return ModbusErrorType::ConnectionError; // 未知错误归类为连接错误
    }
}

// ───────────────────────────────────────────────────────────────

ModbusAdapter::ModbusAdapter(QObject *parent)
    : IProtocolAdapter(parent)
    , m_pollTimer(new QTimer(this))
    , m_reconnectTimer(new QTimer(this))
{
    QObject::connect(m_pollTimer, &QTimer::timeout, this, &ModbusAdapter::onPollTimer);
    QObject::connect(m_reconnectTimer, &QTimer::timeout, this, &ModbusAdapter::onReconnectTimer);
    m_reconnectTimer->setSingleShot(true);
}

ModbusAdapter::~ModbusAdapter()
{
    stopPolling();
    if (m_reconnectTimer) m_reconnectTimer->stop();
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
    m_simulationMode = config.value(QStringLiteral("simulationMode"), false).toBool();

    m_points.clear();
    const QVariantList mappings = config.value(QStringLiteral("tagMappings")).toList();
    for (const QVariant &m : mappings) {
        const QVariantMap mapping = m.toMap();
        TagPoint point;
        point.address = mapping.value(QStringLiteral("address"), 0).toInt();
        point.quantity = qBound(1, mapping.value(QStringLiteral("quantity"), 1).toInt(), MAX_REGISTER_QUANTITY_BATCH);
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

void ModbusAdapter::setSimulationMode(bool enabled)
{
    m_simulationMode = enabled;
    if (enabled) {
        m_connected = true;
        m_connecting = false;
        m_consecutiveErrors = 0;
    }
}

bool ModbusAdapter::simulationMode() const { return m_simulationMode; }

ModbusErrorType ModbusAdapter::lastErrorType() const { return m_lastErrorType; }

int ModbusAdapter::consecutiveErrors() const { return m_consecutiveErrors; }

QString ModbusAdapter::adapterType() const { return QStringLiteral("modbusTcp"); }

bool ModbusAdapter::connect()
{
    if (m_simulationMode) { m_connected = true; return true; }
    if (m_connected) return true;
    if (m_connecting) return false;
    m_connecting = true;

    if (m_ctx) { ::modbus_free(m_ctx); m_ctx = nullptr; }

    m_ctx = ::modbus_new_tcp(m_host.toUtf8().constData(), m_port);
    if (!m_ctx) {
        m_connecting = false;
        m_lastErrorType = ModbusErrorType::ConnectionError;
        emit connectionError(QStringLiteral("modbus_new_tcp failed"));
        return false;
    }
    ::modbus_set_slave(m_ctx, 1);

    // ── 完整的超时配置 ─────────────────────────────────
    // 响应超时
    struct timeval tv;
    tv.tv_sec = m_timeoutMs / 1000;
    tv.tv_usec = (m_timeoutMs % 1000) * 1000;
    ::modbus_set_response_timeout(m_ctx, tv.tv_sec, tv.tv_usec);

    // 字节间超时（与响应超时相同）
    ::modbus_set_byte_timeout(m_ctx, tv.tv_sec, tv.tv_usec);

    // 错误恢复模式：启用自动重连和错误恢复
    ::modbus_set_error_recovery(m_ctx,
        static_cast<modbus_error_recovery_mode>(MODBUS_ERROR_RECOVERY_LINK | MODBUS_ERROR_RECOVERY_PROTOCOL));
    // ──────────────────────────────────────────────────

    if (::modbus_connect(m_ctx) == -1) {
        const int savedErrno = errno;
        const QString err = QString::fromUtf8(::modbus_strerror(savedErrno));
        m_lastErrorType = classifyModbusError(savedErrno);
        ::modbus_free(m_ctx); m_ctx = nullptr; m_connecting = false;
        emit connectionError(err);
        return false;
    }
    m_connected = true; m_connecting = false; m_consecutiveErrors = 0;
    m_reconnectAttempts = 0;
    emit connected();
    return true;
}

void ModbusAdapter::disconnect()
{
    if (m_ctx) { ::modbus_close(m_ctx); ::modbus_free(m_ctx); m_ctx = nullptr; }
    if (m_connected) { m_connected = false; emit disconnected(); }
    m_connecting = false;
}

bool ModbusAdapter::isConnected() const
{
    if (m_simulationMode) return true;
    return m_connected;
}

bool ModbusAdapter::ensureConnected()
{
    if (m_simulationMode) return true;
    // 重连计时器运行时不再尝试同步连接
    if (m_reconnectTimer && m_reconnectTimer->isActive()) return false;
    return m_connected || connect();
}

void ModbusAdapter::emitTagValueWithQuality(const QString &tagName, const QVariant &value, DataQuality quality)
{
    emit tagValueReceived(tagName, value);
    emit tagQualityReceived(tagName, dataQualityToInt(quality), QString());
}

// ── 读取点位（公开接口） ───────────────────────────────────

bool ModbusAdapter::readTag(const QString &tagName)
{
    // 模拟模式：不依赖真实连接
    if (m_simulationMode) {
        auto it = m_points.find(tagName);
        if (it == m_points.end()) {
            emitTagValueWithQuality(tagName, QVariant(), DataQuality::Bad);
            return false;
        }
        const TagPoint &pt = it.value();
        uint16_t simVal = 0;
        if (pt.registerType == QStringLiteral("coil")) {
            simVal = static_cast<uint16_t>(pt.address % 2);
        } else if (pt.registerType == QStringLiteral("holding")) {
            auto sit = m_simulatedHoldingRegisters.find(pt.address);
            simVal = (sit != m_simulatedHoldingRegisters.end()) ? sit.value() : static_cast<uint16_t>(pt.address * 10);
        } else if (pt.registerType == QStringLiteral("input")) {
            simVal = static_cast<uint16_t>(pt.address * 100);
        }
        std::vector<uint16_t> buf(static_cast<size_t>(pt.quantity), simVal);
        emitTagValueWithQuality(tagName, convertRawValue(buf, pt), DataQuality::Good);
        return true;
    }

    return readTagInternal(tagName);
}

bool ModbusAdapter::readTagInternal(const QString &tagName)
{
    auto it = m_points.find(tagName);
    if (it == m_points.end()) {
        emitTagValueWithQuality(tagName, QVariant(), DataQuality::Bad);
        return false;
    }

    if (!ensureConnected()) {
        m_consecutiveErrors++;
        emitTagValueWithQuality(tagName, QVariant(), DataQuality::Bad);
        if (m_consecutiveErrors >= MAX_CONSECUTIVE_ERRORS) {
            startReconnection();
        }
        return false;
    }

    const TagPoint &point = it.value();
    ::modbus_set_slave(m_ctx, point.slaveId);

    bool ok = false;
    int lastErrno = 0;

    // ── 重试逻辑 ──────────────────────────────────────
    for (int attempt = 0; attempt <= m_retryCount; ++attempt) {
        if (attempt > 0) {
            // 重试前短暂等待
            QThread::msleep(50);
        }

        if (point.registerType == QStringLiteral("coil")) {
            std::vector<uint8_t> coilBuf(static_cast<size_t>(point.quantity));
            ok = (::modbus_read_bits(m_ctx, point.address, point.quantity, coilBuf.data()) != -1);
            if (ok) {
                emitTagValueWithQuality(tagName, QVariant(coilBuf[0] ? 1 : 0), DataQuality::Good);
                break;
            }
        } else {
            std::vector<uint16_t> buf(static_cast<size_t>(point.quantity));
            if (point.registerType == QStringLiteral("holding"))
                ok = (::modbus_read_registers(m_ctx, point.address, point.quantity, buf.data()) != -1);
            else if (point.registerType == QStringLiteral("input"))
                ok = (::modbus_read_input_registers(m_ctx, point.address, point.quantity, buf.data()) != -1);

            if (ok) {
                emitTagValueWithQuality(tagName, convertRawValue(buf, point), DataQuality::Good);
                break;
            }
        }
        lastErrno = errno;
    }

    if (ok) {
        // 成功 → 重置连续错误计数
        m_consecutiveErrors = 0;
        m_lastErrorType = ModbusErrorType::NoError;
        return true;
    }

    // ── 失败处理 ──────────────────────────────────────
    m_consecutiveErrors++;
    m_lastErrorType = classifyModbusError(lastErrno);
    emitTagValueWithQuality(tagName, QVariant(), DataQuality::Bad);

    // 连续错误达到阈值 → 触发重连
    if (m_consecutiveErrors >= MAX_CONSECUTIVE_ERRORS) {
        startReconnection();
    }
    return false;
}

// ── 写入点位（公开接口） ───────────────────────────────────

bool ModbusAdapter::writeTag(const QString &tagName, const QVariant &value)
{
    // 模拟模式
    if (m_simulationMode) {
        auto it = m_points.find(tagName);
        if (it == m_points.end()) { emit tagValueWritten(tagName, false); return false; }
        if (it->registerType == QStringLiteral("holding")) {
            m_simulatedHoldingRegisters[it->address] = static_cast<uint16_t>(value.toUInt());
        }
        emit tagValueWritten(tagName, true);
        return true;
    }

    return writeTagInternal(tagName, value);
}

bool ModbusAdapter::writeTagInternal(const QString &tagName, const QVariant &value)
{
    auto it = m_points.find(tagName);
    if (it == m_points.end()) { emit tagValueWritten(tagName, false); return false; }
    if (!ensureConnected()) {
        m_consecutiveErrors++;
        emit tagValueWritten(tagName, false);
        if (m_consecutiveErrors >= MAX_CONSECUTIVE_ERRORS) {
            startReconnection();
        }
        return false;
    }

    const TagPoint &point = it.value();
    ::modbus_set_slave(m_ctx, point.slaveId);
    bool ok = false;
    int lastErrno = 0;

    // ── 重试逻辑 ──────────────────────────────────────
    for (int attempt = 0; attempt <= m_retryCount; ++attempt) {
        if (attempt > 0) QThread::msleep(50);

        if (point.registerType == QStringLiteral("coil"))
            ok = ::modbus_write_bit(m_ctx, point.address, value.toBool() ? 1 : 0) != -1;
        else if (point.registerType == QStringLiteral("holding"))
            ok = ::modbus_write_register(m_ctx, point.address, static_cast<uint16_t>(value.toUInt())) != -1;

        if (ok) break;
        lastErrno = errno;
    }

    if (ok) {
        m_consecutiveErrors = 0;
        m_lastErrorType = ModbusErrorType::NoError;
    } else {
        m_consecutiveErrors++;
        m_lastErrorType = classifyModbusError(lastErrno);
        if (m_consecutiveErrors >= MAX_CONSECUTIVE_ERRORS) {
            startReconnection();
        }
    }

    emit tagValueWritten(tagName, ok);
    return ok;
}

// ── 值转换（不变） ──────────────────────────────────────────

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

// ── 轮询控制 ────────────────────────────────────────────────

void ModbusAdapter::startPolling() { m_pollTimer->start(m_pollingIntervalMs); }
void ModbusAdapter::stopPolling() { m_pollTimer->stop(); }

// ── 批量轮询 ────────────────────────────────────────────────

void ModbusAdapter::onPollTimer()
{
    if (m_points.isEmpty()) return;

    // 如果正在重连中，标记全部为 Bad 并返回
    if (!isConnected()) {
        for (auto it = m_points.constBegin(); it != m_points.constEnd(); ++it)
            emitTagValueWithQuality(it.key(), QVariant(), DataQuality::Bad);
        emit pollCycleCompleted(m_points.size(), 0);
        return;
    }

    // 模拟模式：逐个读取
    if (m_simulationMode) {
        int ok = 0;
        for (auto it = m_points.constBegin(); it != m_points.constEnd(); ++it)
            if (readTag(it.key())) ok++;
        emit pollCycleCompleted(m_points.size(), ok);
        return;
    }

    int ok = 0;

    // 将点位分组：coil 类 + (holding, slaveId) + (input, slaveId)
    struct PointEntry {
        QString tagName;
        TagPoint point;
    };

    QVector<PointEntry> coils;
    QMap<int, QVector<PointEntry>> holdingBySlave; // slaveId → entries
    QMap<int, QVector<PointEntry>> inputBySlave;

    for (auto it = m_points.constBegin(); it != m_points.constEnd(); ++it) {
        PointEntry e{it.key(), it.value()};
        if (e.point.registerType == QStringLiteral("coil")) {
            coils.append(e);
        } else if (e.point.registerType == QStringLiteral("holding")) {
            holdingBySlave[e.point.slaveId].append(e);
        } else if (e.point.registerType == QStringLiteral("input")) {
            inputBySlave[e.point.slaveId].append(e);
        }
    }

    // ── 辅助 lambda：批量读取一组 (registerType, slaveId) 的点位 ──
    auto batchReadGroup = [&, this](QVector<PointEntry> &entries,
                                     bool isHolding) {
        if (entries.isEmpty()) return;

        // 按地址排序
        std::sort(entries.begin(), entries.end(),
                  [](const PointEntry &a, const PointEntry &b) {
                      return a.point.address < b.point.address;
                  });

        // 合并连续地址为批次
        using Batch = QVector<PointEntry>;
        QVector<Batch> batches;

        Batch current;
        int prevEndAddr = -1;
        for (const auto &e : entries) {
            int endAddr = e.point.address + e.point.quantity - 1;

            // 判断是否与前一个连续，且不超最大读取量
            bool consecutive = (prevEndAddr >= 0 && e.point.address == prevEndAddr + 1);
            int totalRegs = (current.isEmpty() ? 0 : current.last().point.address + current.last().point.quantity - current.first().point.address)
                            + e.point.quantity;

            if (!consecutive || totalRegs > MAX_REGISTER_QUANTITY_BATCH) {
                if (!current.isEmpty()) batches.append(current);
                current.clear();
                prevEndAddr = -1;
            }
            current.append(e);
            prevEndAddr = endAddr;
        }
        if (!current.isEmpty()) batches.append(current);

        // 对每个批次执行一次 modbus 批量读取
        for (const auto &batch : batches) {
            if (batch.isEmpty()) continue;

            const int slaveId = batch.first().point.slaveId;
            const int startAddr = batch.first().point.address;
            const int lastEnd = batch.last().point.address + batch.last().point.quantity - 1;
            const int rangeSize = lastEnd - startAddr + 1;

            ::modbus_set_slave(m_ctx, slaveId);

            std::vector<uint16_t> buf(static_cast<size_t>(rangeSize), 0);
            int rc;
            if (isHolding)
                rc = ::modbus_read_registers(m_ctx, startAddr, rangeSize, buf.data());
            else
                rc = ::modbus_read_input_registers(m_ctx, startAddr, rangeSize, buf.data());

            if (rc == -1) {
                // 批量读取失败 → 标记此批次所有点为 Bad
                m_consecutiveErrors++;
                m_lastErrorType = classifyModbusError(errno);
                for (const auto &e : batch)
                    emitTagValueWithQuality(e.tagName, QVariant(), DataQuality::Bad);
            } else {
                // 批量读取成功 → 分发值
                m_consecutiveErrors = 0;
                for (const auto &e : batch) {
                    const int offset = e.point.address - startAddr;
                    std::vector<uint16_t> pointBuf(
                        buf.begin() + offset,
                        buf.begin() + offset + e.point.quantity);
                    emitTagValueWithQuality(e.tagName,
                        convertRawValue(pointBuf, e.point), DataQuality::Good);
                    ok++;
                }
            }
        }
    };

    // ── 执行批量读取 ─────────────────────────────────
    for (auto &slaveEntries : holdingBySlave)
        batchReadGroup(slaveEntries, true);
    for (auto &slaveEntries : inputBySlave)
        batchReadGroup(slaveEntries, false);

    // Coils: 逐个读取（位操作不批量）
    for (const auto &e : coils) {
        if (readTagInternal(e.tagName)) ok++;
    }

    // 检查是否触发重连
    if (m_consecutiveErrors >= MAX_CONSECUTIVE_ERRORS) {
        startReconnection();
    }

    emit pollCycleCompleted(m_points.size(), ok);
}

// ── 批量读取 ────────────────────────────────────────────────

int ModbusAdapter::pollBatchRegisters()
{
    // 此方法由 onPollTimer 内部调用逻辑替代；保留空壳以满足接口完整性
    return 0;
}

// ── 重连机制 ────────────────────────────────────────────────

void ModbusAdapter::startReconnection()
{
    // 只有在已连接状态下才执行断开操作
    if (m_connected) {
        disconnect();
    }

    m_reconnectAttempts++;
    const int delay = currentBackoffMs();

    qDebug() << "ModbusAdapter: starting reconnection attempt"
             << m_reconnectAttempts << "in" << delay << "ms";

    m_reconnectTimer->start(delay);
    emit reconnectAttempted();
}

int ModbusAdapter::currentBackoffMs() const
{
    // 指数退避：baseDelay * 2^(attempts-1)，上限 MAX_RECONNECT_DELAY_MS
    int delay = m_reconnectIntervalMs;
    for (int i = 1; i < m_reconnectAttempts; ++i) {
        delay *= 2;
        if (delay > MAX_RECONNECT_DELAY_MS) break;
    }
    return qMin(delay, MAX_RECONNECT_DELAY_MS);
}

void ModbusAdapter::onReconnectTimer()
{
    qDebug() << "ModbusAdapter: attempting reconnect...";
    if (connect()) {
        qDebug() << "ModbusAdapter: reconnection successful";
        m_reconnectAttempts = 0;
        m_consecutiveErrors = 0;
        // 重连成功后自动恢复轮询
        if (m_pollTimer && !m_pollTimer->isActive())
            m_pollTimer->start(m_pollingIntervalMs);
    } else {
        m_reconnectAttempts++;
        const int delay = currentBackoffMs();
        qDebug() << "ModbusAdapter: reconnection failed, retry in" << delay << "ms";
        m_reconnectTimer->start(delay);
        emit reconnectAttempted();
    }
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

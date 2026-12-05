#include "modbusadapter.h"
#include "../tagquality.h"
#include "../iprotocoladapter.h"

#include <QDebug>
#include <QThread>
#include <algorithm>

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
    m_maxReconnectRetries = config.value(QStringLiteral("maxReconnectRetries"), 10).toInt();

    // 解析 tag 映射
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
        point.simulatedValue = static_cast<uint16_t>(mapping.value(QStringLiteral("simulatedValue"), 0).toUInt());

        const QString tagName = mapping.value(QStringLiteral("tagName")).toString();
        if (!tagName.isEmpty()) {
            m_points.insert(tagName, point);
        }
    }

    // 解析模拟数据（必须在 tag 映射之后，才能覆盖 simulatedValue）
    const QVariantMap simData = config.value(QStringLiteral("simulatedData")).toMap();
    if (!simData.isEmpty()) {
        configureSimulationData(simData);
    }
}

void ModbusAdapter::configureSimulationData(const QVariantMap &simulatedData)
{
    for (auto it = simulatedData.constBegin(); it != simulatedData.constEnd(); ++it) {
        const QString tagName = it.key();
        const QVariantMap entry = it.value().toMap();

        auto pt = m_points.find(tagName);
        if (pt == m_points.end()) {
            // 不在映射表中，跳过
            continue;
        }

        if (entry.contains(QStringLiteral("value"))) {
            pt->simulatedValue = static_cast<uint16_t>(entry.value(QStringLiteral("value")).toUInt());
        }
        // 如果指定了 registerType，可以覆盖
        if (entry.contains(QStringLiteral("registerType"))) {
            pt->registerType = entry.value(QStringLiteral("registerType")).toString();
        }
        if (entry.contains(QStringLiteral("address"))) {
            pt->address = entry.value(QStringLiteral("address")).toInt();
        }
    }
}

void ModbusAdapter::setTestSocket(int fd)
{
    disconnect();
    m_client.setSocketFd(fd);
    updateConnectionState(ModbusConnectionState::Connected);
}

void ModbusAdapter::setSimulationMode(bool enabled)
{
    m_simulationMode = enabled;
    if (enabled) {
        m_connecting = false;
        m_consecutiveErrors = 0;
        m_reconnectAttempts = 0;
        updateConnectionState(ModbusConnectionState::Connected);
    } else {
        updateConnectionState(m_client.state());
    }
}

bool ModbusAdapter::simulationMode() const { return m_simulationMode; }

ModbusErrorType ModbusAdapter::lastErrorType() const { return m_client.lastErrorType(); }

int ModbusAdapter::consecutiveErrors() const { return m_consecutiveErrors; }

ModbusConnectionState ModbusAdapter::connectionState() const
{
    if (m_simulationMode) return ModbusConnectionState::Connected;
    return m_client.state();
}

int ModbusAdapter::reconnectAttempts() const { return m_reconnectAttempts; }

int ModbusAdapter::maxReconnectRetries() const { return m_maxReconnectRetries; }

ModbusClient &ModbusAdapter::client() { return m_client; }

bool ModbusAdapter::isPolling() const
{
    return m_pollTimer && m_pollTimer->isActive();
}

QString ModbusAdapter::adapterType() const { return QStringLiteral("modbusTcp"); }

// ── 连接管理 ───────────────────────────────────────────────────

bool ModbusAdapter::connect()
{
    if (m_simulationMode) {
        updateConnectionState(ModbusConnectionState::Connected);
        return true;
    }
    if (m_client.isConnected()) return true;
    if (m_connecting) return false;
    m_connecting = true;

    updateConnectionState(ModbusConnectionState::Connecting);

    if (!m_client.connect(m_host.toStdString(), m_port)) {
        m_connecting = false;
        const auto errType = m_client.lastErrorType();
        const auto errStr = QString::fromStdString(m_client.lastErrorString());
        emit connectionError(errStr.isEmpty()
            ? QStringLiteral("Connection failed")
            : errStr);
        emit errorOccurred(static_cast<int>(errType),
            QStringLiteral("connect() failed: %1").arg(errStr));
        return false;
    }

    // 配置超时
    const int tvSec = m_timeoutMs / 1000;
    const int tvUsec = (m_timeoutMs % 1000) * 1000;
    m_client.setResponseTimeout(tvSec, tvUsec);
    m_client.setByteTimeout(tvSec, tvUsec);
    m_client.setErrorRecovery();

    m_connecting = false;
    m_consecutiveErrors = 0;
    m_reconnectAttempts = 0;
    updateConnectionState(ModbusConnectionState::Connected);
    emit connected();
    return true;
}

void ModbusAdapter::disconnect()
{
    if (m_client.isConnected()) {
        m_client.disconnect();
        updateConnectionState(ModbusConnectionState::Disconnected);
        emit disconnected();
    }
    m_connecting = false;
}

bool ModbusAdapter::isConnected() const
{
    if (m_simulationMode) return true;
    return m_client.isConnected();
}

bool ModbusAdapter::ensureConnected()
{
    if (m_simulationMode) return true;
    if (m_reconnectTimer && m_reconnectTimer->isActive()) return false;
    return m_client.isConnected() || connect();
}

void ModbusAdapter::updateConnectionState(ModbusConnectionState newState)
{
    if (m_lastEmittedState != newState) {
        m_lastEmittedState = newState;
        emit stateChanged(static_cast<int>(newState));
    }
}

// ── 值转换 ────────────────────────────────────────────────────

void ModbusAdapter::emitTagValueWithQuality(const QString &tagName, const QVariant &value, DataQuality quality)
{
    emit tagValueReceived(tagName, value);
    emit tagQualityReceived(tagName, dataQualityToInt(quality), QString());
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

// ── 寄存器读取（通过 ModbusClient）───────────────────────────

bool ModbusAdapter::readHoldingRegisters(const TagPoint &point, std::vector<uint16_t> &dest)
{
    m_client.setSlave(point.slaveId);
    return m_client.readHoldingRegisters(point.address, point.quantity, dest);
}

bool ModbusAdapter::readInputRegisters(const TagPoint &point, std::vector<uint16_t> &dest)
{
    m_client.setSlave(point.slaveId);
    return m_client.readInputRegisters(point.address, point.quantity, dest);
}

bool ModbusAdapter::readCoils(const TagPoint &point, std::vector<uint8_t> &dest)
{
    m_client.setSlave(point.slaveId);
    return m_client.readCoils(point.address, point.quantity, dest);
}

// ── 点位读写（公开接口）───────────────────────────────────────

bool ModbusAdapter::readTag(const QString &tagName)
{
    // 模拟模式
    if (m_simulationMode) {
        auto it = m_points.find(tagName);
        if (it == m_points.end()) {
            emitTagValueWithQuality(tagName, QVariant(), DataQuality::Bad);
            return false;
        }
        const TagPoint &pt = it.value();
        uint16_t simVal = pt.simulatedValue;
        if (simVal == 0) {
            // 回退到原有逻辑生成模拟值
            if (pt.registerType == QStringLiteral("coil")) {
                simVal = static_cast<uint16_t>(pt.address % 2);
            } else if (pt.registerType == QStringLiteral("input")) {
                simVal = static_cast<uint16_t>(pt.address * 100);
            } else {
                simVal = static_cast<uint16_t>(pt.address * 10);
            }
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
    bool ok = false;
    ModbusErrorType lastErrType = ModbusErrorType::NoError;

    for (int attempt = 0; attempt <= m_retryCount; ++attempt) {
        // No msleep here: this adapter and its poll timer live on the GUI
        // thread, and each failed device can stall the UI for retryCount*50ms.
        // libmodbus already applies its own response timeout per attempt.

        if (point.registerType == QStringLiteral("coil")) {
            std::vector<uint8_t> coilBuf(static_cast<size_t>(point.quantity));
            ok = readCoils(point, coilBuf);
            if (ok) {
                emitTagValueWithQuality(tagName, QVariant(coilBuf[0] ? 1 : 0), DataQuality::Good);
                break;
            }
        } else {
            std::vector<uint16_t> buf(static_cast<size_t>(point.quantity));
            if (point.registerType == QStringLiteral("holding"))
                ok = readHoldingRegisters(point, buf);
            else if (point.registerType == QStringLiteral("input"))
                ok = readInputRegisters(point, buf);

            if (ok) {
                emitTagValueWithQuality(tagName, convertRawValue(buf, point), DataQuality::Good);
                break;
            }
        }
        lastErrType = m_client.lastErrorType();
    }

    if (ok) {
        m_consecutiveErrors = 0;
        return true;
    }

    // 失败处理
    m_consecutiveErrors++;
    emitTagValueWithQuality(tagName, QVariant(), DataQuality::Bad);
    emit errorOccurred(static_cast<int>(lastErrType),
        QStringLiteral("readTag(%1) failed after %2 attempts")
            .arg(tagName).arg(m_retryCount + 1));

    if (m_consecutiveErrors >= MAX_CONSECUTIVE_ERRORS) {
        startReconnection();
    }
    return false;
}

bool ModbusAdapter::writeTag(const QString &tagName, const QVariant &value)
{
    if (m_simulationMode) {
        auto it = m_points.find(tagName);
        if (it == m_points.end()) { emit tagValueWritten(tagName, false); return false; }
        if (it->registerType == QStringLiteral("holding")) {
            it->simulatedValue = static_cast<uint16_t>(value.toUInt());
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
    bool ok = false;
    ModbusErrorType lastErrType = ModbusErrorType::NoError;

    for (int attempt = 0; attempt <= m_retryCount; ++attempt) {
        // No msleep on the GUI thread; see readTagInternal.

        if (point.registerType == QStringLiteral("coil"))
            ok = m_client.writeCoil(point.address, value.toBool());
        else if (point.registerType == QStringLiteral("holding"))
            ok = m_client.writeRegister(point.address, static_cast<uint16_t>(value.toUInt()));

        if (ok) break;
        lastErrType = m_client.lastErrorType();
    }

    if (ok) {
        m_consecutiveErrors = 0;
    } else {
        m_consecutiveErrors++;
        emit errorOccurred(static_cast<int>(lastErrType),
            QStringLiteral("writeTag(%1) failed").arg(tagName));
        if (m_consecutiveErrors >= MAX_CONSECUTIVE_ERRORS) {
            startReconnection();
        }
    }

    emit tagValueWritten(tagName, ok);
    return ok;
}

// ── 轮询控制 ──────────────────────────────────────────────────

void ModbusAdapter::startPolling() { m_pollTimer->start(m_pollingIntervalMs); }
void ModbusAdapter::stopPolling() { m_pollTimer->stop(); }

// ── 批量轮询 ──────────────────────────────────────────────────

void ModbusAdapter::onPollTimer()
{
    if (m_points.isEmpty()) return;

    if (!isConnected()) {
        for (auto it = m_points.constBegin(); it != m_points.constEnd(); ++it)
            emitTagValueWithQuality(it.key(), QVariant(), DataQuality::Bad);
        emit pollCycleCompleted(m_points.size(), 0);
        return;
    }

    // 模拟模式
    if (m_simulationMode) {
        int ok = 0;
        for (auto it = m_points.constBegin(); it != m_points.constEnd(); ++it)
            if (readTag(it.key())) ok++;
        emit pollCycleCompleted(m_points.size(), ok);
        return;
    }

    int ok = 0;

    // 分组：coil / holding / input，按 slaveId 聚合
    struct PointEntry {
        QString tagName;
        TagPoint point;
    };

    QVector<PointEntry> coils;
    QMap<int, QVector<PointEntry>> holdingBySlave;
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

    // 批量读取一组点位（holding 或 input）
    auto batchReadGroup = [&, this](QVector<PointEntry> &entries, bool isHolding) {
        if (entries.isEmpty()) return;

        std::sort(entries.begin(), entries.end(),
                  [](const PointEntry &a, const PointEntry &b) {
                      return a.point.address < b.point.address;
                  });

        using Batch = QVector<PointEntry>;
        QVector<Batch> batches;
        Batch current;
        int prevEndAddr = -1;

        for (const auto &e : entries) {
            int endAddr = e.point.address + e.point.quantity - 1;
            bool consecutive = (prevEndAddr >= 0 && e.point.address == prevEndAddr + 1);
            int totalRegs = (current.isEmpty()
                ? 0
                : current.last().point.address + current.last().point.quantity - current.first().point.address)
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

        for (const auto &batch : batches) {
            if (batch.isEmpty()) continue;

            const int slaveId = batch.first().point.slaveId;
            const int startAddr = batch.first().point.address;
            const int lastEnd = batch.last().point.address + batch.last().point.quantity - 1;
            const int rangeSize = lastEnd - startAddr + 1;

            m_client.setSlave(slaveId);
            std::vector<uint16_t> buf(static_cast<size_t>(rangeSize), 0);
            bool rc;

            if (isHolding)
                rc = m_client.readHoldingRegisters(startAddr, rangeSize, buf);
            else
                rc = m_client.readInputRegisters(startAddr, rangeSize, buf);

            if (!rc) {
                m_consecutiveErrors++;
                for (const auto &e : batch)
                    emitTagValueWithQuality(e.tagName, QVariant(), DataQuality::Bad);
            } else {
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

    // 执行批量读取
    for (auto &slaveEntries : holdingBySlave)
        batchReadGroup(slaveEntries, true);
    for (auto &slaveEntries : inputBySlave)
        batchReadGroup(slaveEntries, false);

    // Coils 逐个读取
    for (const auto &e : coils) {
        if (readTagInternal(e.tagName)) ok++;
    }

    if (m_consecutiveErrors >= MAX_CONSECUTIVE_ERRORS) {
        startReconnection();
    }

    emit pollCycleCompleted(m_points.size(), ok);
}

int ModbusAdapter::pollBatchRegisters()
{
    return 0;
}

// ── 重连机制 ──────────────────────────────────────────────────

void ModbusAdapter::startReconnection()
{
    // 检查最大重连次数
    if (m_maxReconnectRetries > 0 && m_reconnectAttempts >= m_maxReconnectRetries) {
        qWarning() << "ModbusAdapter: max reconnect retries ("
                    << m_maxReconnectRetries << ") reached, stopping reconnection";
        updateConnectionState(ModbusConnectionState::Error);
        emit errorOccurred(static_cast<int>(ModbusErrorType::ConnectionError),
            QStringLiteral("Max reconnect retries (%1) reached").arg(m_maxReconnectRetries));
        m_reconnectTimer->stop();
        return;
    }

    if (m_client.isConnected()) {
        m_client.disconnect();
        updateConnectionState(ModbusConnectionState::Disconnected);
        emit disconnected();
    }

    m_reconnectAttempts++;
    updateConnectionState(ModbusConnectionState::Reconnecting);
    const int delay = currentBackoffMs();

    qDebug() << "ModbusAdapter: starting reconnection attempt"
             << m_reconnectAttempts << "in" << delay << "ms";

    m_reconnectTimer->start(delay);
    emit reconnectAttempted();
}

int ModbusAdapter::currentBackoffMs() const
{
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
        if (m_pollTimer && !m_pollTimer->isActive())
            m_pollTimer->start(m_pollingIntervalMs);
    } else {
        // 检查最大重连次数
        if (m_maxReconnectRetries > 0 && m_reconnectAttempts >= m_maxReconnectRetries) {
            qWarning() << "ModbusAdapter: max reconnect retries ("
                        << m_maxReconnectRetries << ") reached";
            updateConnectionState(ModbusConnectionState::Error);
            emit errorOccurred(static_cast<int>(ModbusErrorType::ConnectionError),
                QStringLiteral("Reconnection failed after %1 attempts").arg(m_reconnectAttempts));
            m_reconnectTimer->stop();
            return;
        }

        m_reconnectAttempts++;
        const int delay = currentBackoffMs();
        qDebug() << "ModbusAdapter: reconnection failed, retry in" << delay << "ms";
        m_reconnectTimer->start(delay);
        emit reconnectAttempted();
    }
}

// ── ProtocolAdapterRegistry 自动注册 ──────────────────────────
namespace {
bool registerModbusAdapters()
{
    ProtocolAdapterRegistry::registerAdapter(QStringLiteral("modbusTcp"), []() -> IProtocolAdapter* {
        return new ModbusAdapter();
    });
    ProtocolAdapterRegistry::registerAdapter(QStringLiteral("modbusRtu"), []() -> IProtocolAdapter* {
        return new ModbusAdapter();
    });
    return true;
}
const bool s_modbusRegistered = registerModbusAdapters();
}

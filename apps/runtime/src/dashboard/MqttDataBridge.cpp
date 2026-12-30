/// Huayan — Runtime dashboard MQTT projection bridge implementation.

#include "MqttDataBridge.h"
#include "huayan/runtime/messaging/MqttEndpointQualification.h"
#include "core/services/runtimedatabridge.h"

#include <QDateTime>
#include <QRandomGenerator>
#include <QStringList>
#include <QThread>
#include <QDebug>
#include <cmath>

namespace huayan {
namespace dashboard {

namespace msg = huayan::runtime::messaging;

MqttDataBridge::MqttDataBridge(QObject *parent)
    : MqttDataBridge(nullptr, parent)
{
}

MqttDataBridge::MqttDataBridge(
    std::shared_ptr<msg::IRuntimeMessagingPort> port, QObject *parent)
    : QObject(parent)
    , m_brokerUri("tcp://localhost:1883")
    , m_port(std::move(port))
{
    initialize();
}

MqttDataBridge::MqttDataBridge(
    std::shared_ptr<msg::IRuntimeMessagingPort> port,
    std::shared_ptr<const std::set<std::string>> acceptedTagDomain,
    RuntimeDataBridge *authority, QObject *parent)
    : QObject(parent)
    , m_brokerUri("tcp://localhost:1883")
    , m_port(std::move(port))
    , m_acceptedTagDomain(acceptedTagDomain ? std::move(acceptedTagDomain)
        : std::make_shared<const std::set<std::string>>())
    , m_tagAuthority(authority)
{
    initialize();
}

void MqttDataBridge::initialize()
{
    mockTimer_ = new QTimer(this);
    mockTimer_->setInterval(1000);
    connect(mockTimer_, &QTimer::timeout, this, &MqttDataBridge::onMockTimerTick);

    recoveryTimer_ = new QTimer(this);
    recoveryTimer_->setSingleShot(true);
    connect(recoveryTimer_, &QTimer::timeout, this, [this] {
        if (!m_sessionRequested || m_connectRequestRejected || !endpointAuthorized() || m_mockMode
            || m_connected || m_attemptInFlight)
            return;
        ++m_recoveryAttempts;
        startConnectionAttempt();
    });

    attemptDeadline_ = new QTimer(this);
    attemptDeadline_->setSingleShot(true);
    connect(attemptDeadline_, &QTimer::timeout, this, [this] {
        if (!m_sessionRequested || !m_attemptInFlight || !endpointAuthorized())
            return;
        // CONNACK without the full acknowledged subscription set is not a
        // session. Destroy that attempt and route the actual terminal outcome
        // to the same bounded recovery policy; never continue Connecting.
        retireTransport();
        onPortStateChange(msg::ConnectionState::Error);
    });

    registerKnownSources();
    wirePortSinks();

    qInfo() << "MqttDataBridge initialized (mock mode:" << m_mockMode
            << ", adapter port:" << (m_port ? "present" : "absent") << ")";
}

MqttDataBridge::~MqttDataBridge()
{
    m_sessionRequested = false;
    recoveryTimer_->stop();
    attemptDeadline_->stop();
    detachPortSinks();
    // Cancel pending connection attempts as well as established sessions.
    if (m_port)
        m_port->disconnect();
}

void MqttDataBridge::wirePortSinks()
{
    if (!m_port)
        return;
    m_port->setTagSink([this](const msg::TagUpdate &u) { deliverTagUpdate(u); });
    m_port->setSourceSink(
        [this](const msg::SourceUpdate &u) { deliverSourceUpdate(u); });
    m_port->setStateSink(
        [this](msg::ConnectionState s) { deliverStateChange(s); });
}

void MqttDataBridge::detachPortSinks()
{
    sinksDetached_.store(true, std::memory_order_release);
    if (!m_port)
        return;
    m_port->setTagSink(msg::IRuntimeMessagingPort::TagSink{});
    m_port->setSourceSink(msg::IRuntimeMessagingPort::SourceSink{});
    m_port->setStateSink(msg::IRuntimeMessagingPort::StateSink{});
}

void MqttDataBridge::deliverTagUpdate(const msg::TagUpdate &update)
{
    if (sinksDetached_.load(std::memory_order_acquire)
        || (m_acceptedTagDomain && !m_acceptedTagDomain->contains(update.tagPath)))
        return;
    const auto epoch = sinkEpoch_.load(std::memory_order_acquire);
    if (QThread::currentThread() != thread()) {
        QMetaObject::invokeMethod(
            this, [this, update, epoch] {
                if (!sinksDetached_.load(std::memory_order_acquire)
                    && epoch == sinkEpoch_.load(std::memory_order_acquire))
                    onPortTagUpdate(update);
            },
            Qt::QueuedConnection);
        return;
    }
    onPortTagUpdate(update);
}

void MqttDataBridge::deliverSourceUpdate(const msg::SourceUpdate &update)
{
    if (sinksDetached_.load(std::memory_order_acquire))
        return;
    const auto epoch = sinkEpoch_.load(std::memory_order_acquire);
    if (QThread::currentThread() != thread()) {
        QMetaObject::invokeMethod(
            this, [this, update, epoch] {
                if (!sinksDetached_.load(std::memory_order_acquire)
                    && epoch == sinkEpoch_.load(std::memory_order_acquire))
                    onPortSourceUpdate(update);
            },
            Qt::QueuedConnection);
        return;
    }
    onPortSourceUpdate(update);
}

void MqttDataBridge::deliverStateChange(msg::ConnectionState state)
{
    if (sinksDetached_.load(std::memory_order_acquire))
        return;
    const auto epoch = sinkEpoch_.load(std::memory_order_acquire);
    if (QThread::currentThread() != thread()) {
        QMetaObject::invokeMethod(
            this, [this, state, epoch] {
                if (!sinksDetached_.load(std::memory_order_acquire)
                    && epoch == sinkEpoch_.load(std::memory_order_acquire))
                    onPortStateChange(state);
            },
            Qt::QueuedConnection);
        return;
    }
    onPortStateChange(state);
}

void MqttDataBridge::onPortTagUpdate(const msg::TagUpdate &update)
{
    // A queued transport sample must not restore freshness after disconnect.
    if (m_retiringTransport || m_teardownPending || !m_sessionRequested || m_mockMode
        || !endpointAuthorized() || !m_connected || !m_port || !m_port->isConnected())
        return;
    // The production adapter filters the same immutable domain before queuing
    // a sample. Check again here: a future/test port cannot grow recovery
    // bookkeeping or write outside the admitted Runtime engineering domain.
    if (m_acceptedTagDomain && !m_acceptedTagDomain->contains(update.tagPath))
        return;
    const QString tagPath = QString::fromStdString(update.tagPath);
    if (m_recoveryGeneration) {
        if (update.retainedReplay)
            return;
        if (!update.validPayload && !m_recoveredLiveTags.contains(tagPath)) {
            qWarning() << "MqttDataBridge: invalid live sample during recovery; awaiting valid data";
            return;
        }
    }
    double projectedValue = update.value;
    bool numericProjection = true;
    int projectedQuality = update.quality;
    if (m_acceptedTagDomain) {
        // This path is on the QObject owner thread, not the Paho callback.
        // The single authority decides acceptance; no transport cache can
        // impersonate its last value, including late retained/malformed wire
        // deliveries. Read the actual stored QVariant, preserving typed values.
        if (!m_tagAuthority || !m_tagAuthority->hasTag(tagPath))
            return;
        const auto info = m_tagAuthority->getTagInfo(tagPath);
        QVariant value(update.value);
        if (update.validPayload && info.value(QStringLiteral("dataType")).toString() == QStringLiteral("int")) {
            // The transport contract is double. Preserve the existing ordinary
            // fractional-to-int Qt conversion, but never accept overflow or an
            // integer beyond the exactly representable wire range as Fresh.
            if (!std::isfinite(update.value)
                || update.value < -9007199254740991.0 || update.value > 9007199254740991.0) {
                qWarning() << "MqttDataBridge: numeric sample outside registered integer range";
                return;
            }
            bool convertible = false;
            const auto converted = value.toLongLong(&convertible);
            if (!convertible || converted < -9007199254740991LL || converted > 9007199254740991LL) {
                qWarning() << "MqttDataBridge: numeric sample outside registered integer range";
                return;
            }
        }
        if (!update.validPayload) {
            // Malformed input is not a first observation or a fresh update of
            // stale data. Preserve the existing Bad-quality compatibility only
            // while a real accepted sample is still observed and fresh.
            if (info.value(QStringLiteral("observation")).toString() != QStringLiteral("observed")
                || info.value(QStringLiteral("freshness")).toString() != QStringLiteral("fresh")) {
                qWarning() << "MqttDataBridge: invalid sample without a fresh observed value";
                return;
            }
            value = info.value(QStringLiteral("value"));
            if (!value.isValid())
                return;
            projectedQuality = static_cast<int>(msg::TagQuality::Bad);
        }
        const auto epoch = sinkEpoch_.load(std::memory_order_acquire);
        if (!m_tagAuthority->applySample(tagPath, value, projectedQuality,
                                         update.timestamp, QStringLiteral("mqtt")))
            return;
        // Authority notifications can re-enter stop/revoke synchronously.
        // Do not let an accepted old sample mark a new generation recovered.
        if (epoch != sinkEpoch_.load(std::memory_order_acquire)
            || !m_sessionRequested || !endpointAuthorized() || !m_connected
            || !m_port || !m_port->isConnected() || !m_tagAuthority)
            return;

        // Public sample projection is numeric-only. The actual committed
        // typed value may differ from the wire double (int/bool); never
        // fabricate a numeric result for nonnumeric or lossy values.
        const QVariant committed = m_tagAuthority->getTagInfo(tagPath).value(QStringLiteral("value"));
        switch (committed.metaType().id()) {
        case QMetaType::Bool:
            projectedValue = committed.toBool() ? 1.0 : 0.0;
            break;
        case QMetaType::Int:
        case QMetaType::UInt:
            projectedValue = committed.toDouble();
            break;
        case QMetaType::LongLong: {
            const auto v = committed.toLongLong();
            numericProjection = v >= -9007199254740991LL && v <= 9007199254740991LL;
            projectedValue = static_cast<double>(v);
            break;
        }
        case QMetaType::ULongLong: {
            const auto v = committed.toULongLong();
            numericProjection = v <= 9007199254740991ULL;
            projectedValue = static_cast<double>(v);
            break;
        }
        case QMetaType::Double:
        case QMetaType::Float:
            projectedValue = committed.toDouble();
            numericProjection = std::isfinite(projectedValue);
            break;
        default:
            numericProjection = false;
        }
    }
    // Legacy raw-port bridge consumers keep old projection compatibility.
    // Scoped Runtime marks recovery only after the authoritative acceptance.
    if (m_recoveryGeneration && update.validPayload)
        m_recoveredLiveTags.insert(tagPath);
    // The S0 monitor's existing numeric projection remains supported; an
    // invalid non-numeric authority value is never fabricated as numeric zero.
    if (numericProjection)
        emit tagUpdated(tagPath, projectedValue, projectedQuality, update.timestamp);
    if (qEnvironmentVariable("HUAYAN_MQTT_TRACE_SUBSCRIPTIONS") == QStringLiteral("1"))
        qInfo() << "[mqtt-bridge] phase=TAG_PROJECTED"
                << "quality=" << update.quality
                << "sampleTimestamp=" << update.timestamp;
}

void MqttDataBridge::onPortSourceUpdate(const msg::SourceUpdate &update)
{
    if (m_retiringTransport || m_teardownPending || !m_sessionRequested
        || !endpointAuthorized())
        return;
    SourceStatus status = SourceStatus::Disconnected;
    switch (update.state) {
    case msg::ConnectionState::Connected:   status = SourceStatus::Connected; break;
    case msg::ConnectionState::Connecting:  status = SourceStatus::Connecting; break;
    case msg::ConnectionState::Error:       status = SourceStatus::Error; break;
    case msg::ConnectionState::Disconnected: break;
    }
    updateSourceDiagnostic(QString::fromStdString(update.name),
                           QString::fromStdString(update.type), status);
}

void MqttDataBridge::onPortStateChange(msg::ConnectionState state)
{
    if (m_retiringTransport || m_teardownPending || !m_sessionRequested
        || !endpointAuthorized())
        return;
    m_connected = (state == msg::ConnectionState::Connected);
    if (state != msg::ConnectionState::Unknown)
        m_attemptInFlight = (state == msg::ConnectionState::Connecting);
    if (state == msg::ConnectionState::Connected
        || state == msg::ConnectionState::Disconnected
        || state == msg::ConnectionState::Error)
        attemptDeadline_->stop();
    if (m_connected) {
        m_hadConnection = true;
        m_recoveryAttempts = 0;
        recoveryTimer_->stop();
    } else if (state == msg::ConnectionState::Disconnected
               || state == msg::ConnectionState::Error) {
        // Retire already queued projections of the lost attempt. Network
        // callbacks can still arrive before the owner-thread teardown; the
        // disconnected guard above prevents them from reviving sample freshness.
        sinkEpoch_.fetch_add(1, std::memory_order_acq_rel);
    }
    const SourceStatus s = m_connected ? SourceStatus::Connected
        : (state == msg::ConnectionState::Connecting ? SourceStatus::Connecting
           : (state == msg::ConnectionState::Error ? SourceStatus::Error
                                                   : SourceStatus::Disconnected));
    const auto epoch = sinkEpoch_.load(std::memory_order_acquire);
    updateSourceDiagnostic(QStringLiteral("MQTT Broker"), QStringLiteral("mqtt"), s);
    if (!m_sessionRequested || epoch != sinkEpoch_.load(std::memory_order_acquire))
        return; // synchronous observers may have stopped or revoked this session.
    publishConnectionState(state);
    if (state == msg::ConnectionState::Disconnected || state == msg::ConnectionState::Error)
        scheduleRecovery();
    if (qEnvironmentVariable("HUAYAN_MQTT_TRACE_SUBSCRIPTIONS") == QStringLiteral("1"))
        qInfo() << "[mqtt-bridge] phase=STATE_PROJECTED"
                << "state=" << static_cast<int>(state)
                << "connected=" << m_connected;
}

void MqttDataBridge::publishConnectionState(msg::ConnectionState state)
{
    // A synchronous observer can stop during Connecting, before another
    // observer has received the old signal. Drain the newest state after
    // the current emission so the final projection cannot regress.
    if (m_publishingConnectionState) {
        m_pendingConnectionState = static_cast<int>(state);
        return;
    }
    m_publishingConnectionState = true;
    while (true) {
        m_pendingConnectionState = -1;
        emit runtimeConnectionStateChanged(static_cast<int>(state));
        emit connectionChanged();
        if (m_pendingConnectionState < 0
            || m_pendingConnectionState == static_cast<int>(state))
            break;
        state = static_cast<msg::ConnectionState>(m_pendingConnectionState);
    }
    m_publishingConnectionState = false;
}

bool MqttDataBridge::endpointAuthorized() const
{
    return !m_authorizationChanging && !m_stopping
        && msg::qualifyMqttEndpoint(m_brokerUri) == msg::MqttEndpointQualification::PlainSupported
        && (!m_packageBrokerGuard || m_brokerUri == m_authorizedBrokerUri);
}

void MqttDataBridge::scheduleRecovery()
{
    // Only a lost previously established session is auto-recovered. Initial
    // refusal is terminal until a fresh explicit request. No fallback endpoint.
    if (!m_sessionRequested || !endpointAuthorized() || m_mockMode
        || m_connected || m_attemptInFlight || recoveryTimer_->isActive())
        return;
    if (m_connectRequestRejected || !m_hadConnection || m_recoveryAttempts >= kMaxRecoveryAttempts) {
        m_sessionRequested = false;
        // Retire a terminal failed transport outside any synchronous port
        // callback. A new explicit request cancels this deferred cleanup by
        // changing the epoch before it creates another handle.
        const auto epoch = sinkEpoch_.load(std::memory_order_acquire);
        QTimer::singleShot(0, this, [this, epoch] {
            if (!m_sessionRequested && epoch == sinkEpoch_.load(std::memory_order_acquire))
                retireTransport();
        });
        return;
    }
    recoveryTimer_->start(kRecoveryBaseDelayMs * (1 << m_recoveryAttempts));
}

void MqttDataBridge::retireTransport()
{
    attemptDeadline_->stop();
    // An observer of a synchronous Connecting signal can explicitly stop or
    // revoke authorization. Avoid re-entering the adapter's connect mutex.
    if (m_callingPortConnect) {
        m_teardownPending = true;
        sinkEpoch_.fetch_add(1, std::memory_order_acq_rel);
        m_connected = false;
        m_attemptInFlight = false;
        return;
    }
    m_teardownPending = false;
    m_retiringTransport = true;
    sinkEpoch_.fetch_add(1, std::memory_order_acq_rel);
    if (m_port && m_attemptIssued)
        m_port->disconnect();
    sinkEpoch_.fetch_add(1, std::memory_order_acq_rel);
    m_attemptIssued = false;
    m_attemptInFlight = false;
    m_connected = false;
    m_retiringTransport = false;
}

void MqttDataBridge::startConnectionAttempt()
{
    if (!m_sessionRequested || m_connectRequestRejected || !endpointAuthorized() || m_mockMode
        || !m_port || m_attemptInFlight || m_connected || m_callingPortConnect)
        return;
    // The previous lost/failed attempt can still own a Paho handle. Dispose of
    // it before starting a new session, invalidating old queued projections.
    retireTransport();
    m_recoveryGeneration = (m_recoveryAttempts > 0);
    m_recoveredLiveTags.clear();
    m_attemptIssued = true;
    m_attemptInFlight = true;
    const auto epoch = sinkEpoch_.load(std::memory_order_acquire);
    updateSourceDiagnostic(QStringLiteral("MQTT Broker"), QStringLiteral("mqtt"),
                           SourceStatus::Connecting);
    if (!m_sessionRequested || m_connectRequestRejected
        || epoch != sinkEpoch_.load(std::memory_order_acquire))
        return;
    // Own a stable copy even if an observer changes the GUI URL reentrantly.
    const std::string endpoint = m_brokerUri;
    attemptDeadline_->start(kFullAttemptTimeoutMs);
    m_callingPortConnect = true;
    const bool initiated = m_port->connect(endpoint);
    m_callingPortConnect = false;
    if (m_teardownPending) {
        retireTransport();
        return;
    }
    if (!initiated && m_attemptInFlight)
        onPortStateChange(msg::ConnectionState::Error);
}

void MqttDataBridge::rejectConnectionRequest()
{
    m_connectRequestRejected = true;
    recoveryTimer_->stop();
    // A live admitted session is unaffected; however, a not-yet-established
    // attempt or deferred recovery cannot complete the rejected edit by using
    // the old plaintext configuration. Cancel pending activity, not config.
    if (!m_connected && (m_attemptInFlight || m_sessionRequested))
        disconnectFromBroker();
}

void MqttDataBridge::enforcePackageBrokerAuthorization(const QString &authorizedBrokerUri)
{
    const auto eligibility = msg::qualifyMqttEndpoint(authorizedBrokerUri.toStdString());
    if (eligibility != msg::MqttEndpointQualification::Empty
        && eligibility != msg::MqttEndpointQualification::PlainSupported) {
        qWarning() << "MQTT authorization rejected:" << msg::mqttEndpointQualificationCode(eligibility);
        // On first entering the formal authority boundary an invalid candidate
        // must not leave the developer-default localhost route available.
        // An already-admitted formal configuration is left intact on rejection.
        if (!m_packageBrokerGuard)
            enforcePackageBrokerAuthorization(QString());
        rejectConnectionRequest();
        return;
    }
    // Install (or revoke) authority before any signal can synchronously call
    // connectToBroker. The replacement never inherits the previous request.
    m_authorizationChanging = true;
    m_packageBrokerGuard = true;
    m_authorizedBrokerUri = authorizedBrokerUri.toStdString();
    m_connectRequestRejected = authorizedBrokerUri.isEmpty();
    const bool uriChanged = m_brokerUri != m_authorizedBrokerUri;
    m_brokerUri = m_authorizedBrokerUri;
    disconnectFromBroker();
    if (uriChanged)
        emit brokerUrlChanged();
    emit brokerAuthorizationChanged();
    m_authorizationChanging = false;
}

void MqttDataBridge::connectToBroker()
{
    if (m_mockMode || m_authorizationChanging || m_stopping
        || m_publishingConnectionState)
        return;
    if (m_connected || m_attemptInFlight || m_callingPortConnect || recoveryTimer_->isActive())
        return;
    if (m_connectRequestRejected || !endpointAuthorized() || !m_port) {
        // Explicit failure, no fabricated samples and no hidden fallback.
        updateSourceDiagnostic(QStringLiteral("MQTT Broker"), QStringLiteral("mqtt"),
                               SourceStatus::Error);
        publishConnectionState(msg::ConnectionState::Error);
        return;
    }
    m_sessionRequested = true;
    m_hadConnection = false;
    m_recoveryAttempts = 0;
    startConnectionAttempt();
}

void MqttDataBridge::disconnectFromBroker()
{
    if (m_stopping)
        return;
    m_stopping = true;
    m_sessionRequested = false;
    m_hadConnection = false;
    m_recoveryGeneration = false;
    m_recoveredLiveTags.clear();
    m_recoveryAttempts = 0;
    recoveryTimer_->stop();
    retireTransport();
    updateSourceDiagnostic(QStringLiteral("MQTT Broker"), QStringLiteral("mqtt"),
                           SourceStatus::Disconnected);
    publishConnectionState(msg::ConnectionState::Disconnected);
    m_stopping = false;
}

void MqttDataBridge::updateSourceDiagnostic(const QString &sourceName,
                                             const QString &type,
                                             SourceStatus status)
{
    // Property listeners (including QML bindings) can synchronously read
    // diagnostics() when notified. That getter locks m_diagMutex too, so
    // emitting while holding this non-recursive mutex can deadlock the
    // GUI event thread. Publish the change only AFTER releasing the lock.
    {
        QMutexLocker lock(&m_diagMutex);
        bool found = false;
        for (auto &diag : m_diagnostics) {
            if (diag.name != sourceName)
                continue;
            diag.status = status;
            diag.messageCount++;
            if (status == SourceStatus::Connected)
                diag.lastHeartbeat = QDateTime::currentDateTime().toString("hh:mm:ss");
            found = true;
            break;
        }
        if (!found) {
            SourceDiagnostic diag;
            diag.name = sourceName;
            diag.type = type;
            diag.status = status;
            diag.messageCount = 1;
            if (status == SourceStatus::Connected)
                diag.lastHeartbeat = QDateTime::currentDateTime().toString("hh:mm:ss");
            m_diagnostics.append(diag);
        }
    }
    emit diagnosticsChanged();
}

double MqttDataBridge::tagValue(const QString &tagPath) const
{
    // Mock-mode compatibility surface only. Real current-state is owned by
    // RuntimeDataBridge/ITagService via the tagUpdated -> applySample path; this
    // cache must never serve real data, so a real-mode query fails closed.
    if (!m_mockMode) {
        qWarning() << "MqttDataBridge::tagValue called in real mode; real tag state is "
                      "owned by RuntimeDataBridge, not this mock cache (returns 0)";
        return 0.0;
    }
    QMutexLocker lock(&m_dataMutex);
    auto it = m_tagData.constFind(tagPath);
    if (it != m_tagData.constEnd()) {
        return it->value;
    }
    return 0.0;
}

int MqttDataBridge::tagQuality(const QString &tagPath) const
{
    // See tagValue(): real-mode query fails closed (Bad) by design (F2).
    if (!m_mockMode) {
        qWarning() << "MqttDataBridge::tagQuality called in real mode; real tag state is "
                      "owned by RuntimeDataBridge, not this mock cache (returns Bad)";
        return static_cast<int>(TagQuality::Bad);
    }
    QMutexLocker lock(&m_dataMutex);
    auto it = m_tagData.constFind(tagPath);
    if (it != m_tagData.constEnd()) {
        return static_cast<int>(it->quality);
    }
    return static_cast<int>(TagQuality::Bad);
}

QString MqttDataBridge::tagQualityLabel(const QString &tagPath) const
{
    const int q = tagQuality(tagPath);
    switch (static_cast<TagQuality>(q)) {
    case TagQuality::Good:      return QStringLiteral("Good");
    case TagQuality::Uncertain: return QStringLiteral("Uncertain");
    case TagQuality::Bad:
    default:                    return QStringLiteral("Bad");
    }
}

void MqttDataBridge::publishTag(const QString &area, const QString &device,
                                const QString &tag, double value)
{
    if (m_mockMode) {
        const QString tagPath = area + "/" + device + "/" + tag;
        {
            QMutexLocker lock(&m_dataMutex);
            m_tagData[tagPath] = {value, TagQuality::Good,
                                 QDateTime::currentSecsSinceEpoch()};
        }
        emit tagUpdated(tagPath, value, static_cast<int>(TagQuality::Good),
                        QDateTime::currentSecsSinceEpoch());
        emit tagValueChanged(tagPath);
        return;
    }

    if (!m_port || !m_port->isConnected()) {
        qWarning() << "MqttDataBridge: no active session via adapter; publish refused";
        return;
    }

    msg::PublishCommand command;
    command.tagPath = area.toStdString() + "/" + device.toStdString() + "/"
        + tag.toStdString();
    command.value = value;

    const msg::CommandResult result = m_port->publish(command);
    if (!result.accepted) {
        qWarning() << "MqttDataBridge: publish refused by adapter:"
                   << QString::fromStdString(result.detail);
    }
}

void MqttDataBridge::subscribeTag(const QString &area, const QString &device,
                                  const QString &tag)
{
    Q_UNUSED(area)
    Q_UNUSED(device)
    Q_UNUSED(tag)
}

void MqttDataBridge::registerKnownSources()
{
    updateSourceDiagnostic(QStringLiteral("MQTT Broker"),
                           QStringLiteral("mqtt"), SourceStatus::Disconnected);
    updateSourceDiagnostic(QStringLiteral("Modbus Gateway"),
                           QStringLiteral("modbus"), SourceStatus::Disconnected);
    updateSourceDiagnostic(QStringLiteral("OPC UA Gateway"),
                           QStringLiteral("opcua"), SourceStatus::Disconnected);
}

void MqttDataBridge::clearMockTagData()
{
    QStringList dropped;
    {
        QMutexLocker lock(&m_dataMutex);
        for (auto it = m_mockTags.constBegin(); it != m_mockTags.constEnd(); ++it) {
            if (!m_tagData.contains(it.key()))
                continue;
            m_tagData.remove(it.key());
            dropped.append(it.key());
        }
    }
    for (const QString &tagPath : dropped)
        emit tagValueChanged(tagPath);

    registerKnownSources();

    if (!dropped.isEmpty()) {
        qInfo() << "MqttDataBridge: cleared" << dropped.size()
                << "fabricated mock tag value(s)";
    }
}

void MqttDataBridge::initMockTags()
{
    m_mockTags["GasMonitoring/Sensors/CH4"]    = {35.0,  0.3,   0.0, 100.0, 0};
    m_mockTags["GasMonitoring/Sensors/CO"]     = {12.5,  0.1,   0.0,  50.0, 0};
    m_mockTags["GasMonitoring/Sensors/O2"]     = {20.8, -0.05,  0.0,  25.0, 0};
    m_mockTags["GasMonitoring/Sensors/H2S"]    = {3.2,   0.05,  0.0,  20.0, 0};
    m_mockTags["GasMonitoring/Valves/V101"]    = {75.0,  0.0,   0.0, 100.0, 0};
    m_mockTags["GasMonitoring/Pumps/P101"]     = {1800,  5.0,   0.0, 3000,  0};
    m_mockTags["Ventilation/Fans/F101"]        = {1450,  2.0,   0.0, 3000,  0};
    m_mockTags["Ventilation/Fans/F102"]        = {1200, -1.5,   0.0, 3000,  0};
    m_mockTags["Ventilation/Ducts/DP001"]      = {250,   1.0,   0.0, 500,   0};
    m_mockTags["Ventilation/Ducts/Temp001"]    = {28.5,  0.1, -20.0,  60.0, 0};
    m_mockTags["Drainage/Pumps/PD01"]          = {1500,  3.0,   0.0, 3000,  0};
    m_mockTags["Drainage/Tanks/TK01"]          = {65.0,  0.5,   0.0, 100.0, 0};
    m_mockTags["Drainage/Tanks/Level01"]       = {2.5,   0.05,  0.0,   5.0, 0};
    m_mockTags["Drainage/Tanks/Flow01"]        = {120,   1.0,   0.0, 300.0, 0};

    for (auto it = m_mockTags.constBegin(); it != m_mockTags.constEnd(); ++it) {
        QMutexLocker lock(&m_dataMutex);
        m_tagData[it.key()] = {it->value, TagQuality::Good,
                              QDateTime::currentSecsSinceEpoch()};
    }

    updateSourceDiagnostic("MQTT Broker", "mqtt", SourceStatus::Connected);
    updateSourceDiagnostic("Modbus Gateway", "modbus", SourceStatus::Connected);
    updateSourceDiagnostic("OPC UA Gateway", "opcua", SourceStatus::Connected);

    qInfo() << "MqttDataBridge: initialized" << m_mockTags.size() << "mock tags";
}

void MqttDataBridge::updateMockTag(const QString &tagPath)
{
    auto it = m_mockTags.find(tagPath);
    if (it == m_mockTags.end()) return;

    MockTagState &state = it.value();
    state.tick++;

    const int randInt = QRandomGenerator::global()->bounded(-50, 51);
    const double noise = static_cast<double>(randInt) * 0.01;
    double newValue = state.value + state.trend + noise;

    if (tagPath.contains("CH4") || tagPath.contains("CO")
        || tagPath.contains("O2") || tagPath.contains("H2S")) {
        newValue += std::sin(state.tick * 0.1) * 2.0;
    }

    if (newValue < state.min) newValue = state.min;
    if (newValue > state.max) newValue = state.max;
    state.value = newValue;

    int qualityVal = 0;
    if (tagPath.contains("P101") && (state.tick % 30 == 0)) {
        qualityVal = 1;
    }

    {
        QMutexLocker lock(&m_dataMutex);
        m_tagData[tagPath] = {state.value, static_cast<TagQuality>(qualityVal),
                             QDateTime::currentSecsSinceEpoch()};
    }

    emit tagUpdated(tagPath, state.value, qualityVal,
                    QDateTime::currentSecsSinceEpoch());
    emit tagValueChanged(tagPath);
}

void MqttDataBridge::generateMockData()
{
    for (auto it = m_mockTags.constBegin(); it != m_mockTags.constEnd(); ++it) {
        updateMockTag(it.key());
    }
}

void MqttDataBridge::onMockTimerTick()
{
    if (!m_mockMode) return;
    generateMockData();
}

void MqttDataBridge::setMockMode(bool enabled)
{
    if (m_packageBrokerGuard && enabled) {
        qWarning() << "MqttDataBridge: mock mode forbidden for admitted formal package";
        return;
    }
    if (m_mockMode == enabled) return;
    m_mockMode = enabled;

    if (m_mockMode) {
        disconnectFromBroker();
        initMockTags();
        mockTimer_->start();
        qInfo() << "MqttDataBridge: switched to explicit mock mode";
    } else {
        mockTimer_->stop();
        clearMockTagData();
        connectToBroker();
        qInfo() << "MqttDataBridge: switched to real mode";
    }

    emit mockModeChanged();
}

void MqttDataBridge::setBrokerUrl(const QString &url)
{
    // Reentrant property callbacks from the authoritative transition/teardown
    // cannot alter the new authority or poison its established request.
    if (m_authorizationChanging || m_stopping) return;
    const auto eligibility = msg::qualifyMqttEndpoint(url.toStdString());
    if (eligibility != msg::MqttEndpointQualification::Empty
        && eligibility != msg::MqttEndpointQualification::PlainSupported) {
        qWarning() << "MQTT configuration rejected:" << msg::mqttEndpointQualificationCode(eligibility);
        rejectConnectionRequest();
        return;
    }
    if (m_packageBrokerGuard && url.toStdString() != m_authorizedBrokerUri) {
        qWarning() << "MQTT_ENDPOINT_UNAUTHORIZED: GUI attempted to override authorized package broker";
        rejectConnectionRequest();
        return;
    }
    // A fresh explicit legal choice (even the same old URI) clears a rejected
    // request. Merely pressing Connect after rejection does not.
    m_connectRequestRejected = url.isEmpty();
    if (m_brokerUri == url.toStdString()) return;
    // The diagnostic projection also records an in-flight connection attempt.
    // Snapshot it before disconnecting; do not auto-connect an idle bridge.
    bool restart = m_connected || m_attemptInFlight || recoveryTimer_->isActive();
    {
        QMutexLocker lock(&m_diagMutex);
        for (const auto &diag : m_diagnostics) {
            if (diag.name == QStringLiteral("MQTT Broker")
                && diag.status == SourceStatus::Connecting) {
                restart = true;
                break;
            }
        }
    }
    if (!m_mockMode && restart)
        disconnectFromBroker();

    m_brokerUri = url.toStdString();
    if (!m_mockMode && restart)
        connectToBroker();

    emit brokerUrlChanged();
}

QVariantList MqttDataBridge::diagnostics() const
{
    QMutexLocker lock(&m_diagMutex);
    QVariantList result;
    for (const auto &diag : m_diagnostics) {
        QVariantMap entry;
        entry["name"] = diag.name;
        entry["type"] = diag.type;
        entry["status"] = static_cast<int>(diag.status);
        entry["lastHeartbeat"] = diag.lastHeartbeat;
        entry["messageCount"] = diag.messageCount;
        result.append(entry);
    }
    return result;
}

QVariantMap MqttDataBridge::diagnosticAt(int index) const
{
    QMutexLocker lock(&m_diagMutex);
    if (index < 0 || index >= m_diagnostics.size()) return {};

    const auto &diag = m_diagnostics.at(index);
    QVariantMap entry;
    entry["name"] = diag.name;
    entry["type"] = diag.type;
    entry["status"] = static_cast<int>(diag.status);
    entry["lastHeartbeat"] = diag.lastHeartbeat;
    entry["messageCount"] = diag.messageCount;
    return entry;
}

} // namespace dashboard
} // namespace huayan

/// #1187 — Runtime/Adapter MQTT boundary tests.
///
/// Covers the four layers the Issue requires for this bounded hardening:
///   • unit      — the port contract + fail-closed publish/connect semantics
///   • contract  — the Runtime bridge consumes ONLY the port (no protocol/topic
///                 knowledge, no session ownership, no silent mock fallback)
///   • integration — adapter projections reach the bridge's QML surface
///   • boundary  — the Runtime target links no MQTT protocol client
///
/// These are focused assertions on the frozen contract, not a new framework.

#include <QtTest/QtTest>

#include <QCoreApplication>
#include <QFile>
#include <QSignalSpy>

#include <atomic>
#include <cstdint>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include "control/ActionExecutor.h"
#include "dashboard/MqttDataBridge.h"
#include "huayan/runtime/messaging/IRuntimeMessagingPort.h"
#include "mqtt-bridge/hy_mqtt_runtime_adapter.h"

namespace msg = huayan::runtime::messaging;

namespace {

/// A deterministic in-memory double of the adapter boundary.  It lets the test
/// prove the *bridge* honours the port contract without opening a broker.
class FakeMessagingPort final : public msg::IRuntimeMessagingPort {
public:
    bool connect(const std::string &brokerUrl) override
    {
        connectCalls.push_back(brokerUrl);
        if (!acceptConnect)
            return false;
        connected_ = true;
        if (stateSink_)
            stateSink_(msg::ConnectionState::Connected);
        return true;
    }

    void disconnect() override
    {
        connected_ = false;
        if (stateSink_)
            stateSink_(msg::ConnectionState::Disconnected);
    }

    bool isConnected() const override { return connected_; }

    msg::CommandResult publish(const msg::PublishCommand &command) override
    {
        published.push_back(command);
        msg::CommandResult r;
        r.accepted = acceptPublish && connected_;
        r.detail = r.accepted ? "" : "refused by fake adapter";
        return r;
    }

    void setTagSink(TagSink sink) override { tagSink_ = std::move(sink); }
    void setSourceSink(SourceSink sink) override { sourceSink_ = std::move(sink); }
    void setStateSink(StateSink sink) override { stateSink_ = std::move(sink); }

    // ── control write-back (#1187) ──
    msg::CommandResult submitAction(const msg::ActionCommand &command,
                                   msg::CommandMode mode) override
    {
        submitted.push_back(command);
        msg::CommandResult r;
        if (mode == msg::CommandMode::Mock) {
            if (!mockSelected) {
                r.accepted = false;
                r.detail = "mock not selected";
                return r;
            }
            r.accepted = true;
            r.detail = "simulated";
            if (outcomeSink_) {
                msg::ActionOutcome o;
                o.actionId = command.actionId;
                o.success = true;
                o.message = "Simulated: " + command.actionType;
                o.generation = generation_;
                outcomeSink_(o);
            }
            return r;
        }
        if (!connected_) {
            r.accepted = false;
            r.detail = "no active session";
            return r;
        }
        r.accepted = true;
        r.detail = "submitted";
        return r;
    }

    // R2-3/R2-4: acceptance ticket with correlation identity.
    msg::CommandTicket submitActionTicket(const msg::ActionCommand &command,
                                          msg::CommandMode mode) override
    {
        submitted.push_back(command);
        msg::CommandTicket ticket;
        ticket.generation = generation_;
        if (mode == msg::CommandMode::Mock) {
            if (!mockSelected) {
                ticket.accepted = false;
                ticket.detail = "mock not selected";
                return ticket;
            }
            ticket.accepted = true;
            ticket.correlationId = nextCorr();
            ticket.detail = "simulated";
            if (outcomeSink_) {
                msg::ActionOutcome o;
                o.actionId = command.actionId;
                o.correlationId = ticket.correlationId;
                o.success = true;
                o.message = "Simulated: " + command.actionType;
                o.generation = generation_;
                outcomeSink_(o);
            }
            return ticket;
        }
        if (!connected_) {
            ticket.accepted = false;
            ticket.detail = "no active session";
            return ticket;
        }
        ticket.accepted = true;
        ticket.correlationId = nextCorr();
        ticket.detail = "admitted for transmission";
        lastCorrelation = ticket.correlationId;
        return ticket;
    }

    bool isMockSelected() const override { return mockSelected; }
    std::int64_t sessionGeneration() const override { return generation_; }

    /// Models the real adapter's contract (#1187 packet 005/006): the null
    /// setter is a lifetime barrier that returns only once every already-admitted
    /// callback has returned, and a snapshot is taken under the same lock the
    /// barrier uses.  The packet-007/008 regressions need this determinism.
    void setActionOutcomeSink(ActionOutcomeSink sink) override
    {
        if (!sink) {
            // #1187 packet 007: an empty sink is how a consumer unregisters
            // before replacement/destruction.
            ++sinkDetachCount;
            {
                std::lock_guard<std::mutex> lock(sinkMutex_);
                outcomeSink_ = nullptr;
            }
            while (inFlightCallbacks.load() > 0)
                std::this_thread::yield();
            return;
        }
        std::lock_guard<std::mutex> lock(sinkMutex_);
        outcomeSink_ = std::move(sink);
    }

    bool hasOutcomeSink() const
    {
        std::lock_guard<std::mutex> lock(sinkMutex_);
        return static_cast<bool>(outcomeSink_);
    }

    /// Deliver a completion through the currently installed sink, if any.
    /// Counts the callback as admitted for the duration of the call.
    void deliverOutcome(const msg::ActionOutcome &outcome)
    {
        ActionOutcomeSink sink;
        {
            std::lock_guard<std::mutex> lock(sinkMutex_);
            sink = outcomeSink_;
            if (sink)
                inFlightCallbacks.fetch_add(1);
        }
        if (!sink)
            return;
        if (onSinkEntered)
            onSinkEntered();
        sink(outcome);
        inFlightCallbacks.fetch_sub(1);
    }

    int sinkDetachCount{0};
    std::atomic<int> inFlightCallbacks{0};
    /// Optional hook invoked once a callback is admitted, before it is invoked.
    std::function<void()> onSinkEntered;
    mutable std::mutex sinkMutex_;

    std::string nextCorr()
    {
        return "fake-act-" + std::to_string(++corrCounter_);
    }

    /// Deterministic completion for a real-mode submission.
    void completeReal(const std::string &actionId, bool success,
                      const std::string &message)
    {
        if (!outcomeSink_)
            return;
        msg::ActionOutcome o;
        o.actionId = actionId;
        o.correlationId = lastCorrelation;
        o.success = success;
        o.message = message;
        o.generation = generation_;
        outcomeSink_(o);
    }

    /// Deliver an outcome bound to a *different* (stale) generation.
    void completeStale(const std::string &actionId)
    {
        if (!outcomeSink_)
            return;
        msg::ActionOutcome o;
        o.actionId = actionId;
        o.correlationId = lastCorrelation;
        o.success = true;
        o.message = "stale";
        o.generation = generation_ - 1;
        outcomeSink_(o);
    }

    /// Deliver an outcome with a foreign/unknown correlation identity.
    void completeForeign(const std::string &actionId)
    {
        if (!outcomeSink_)
            return;
        msg::ActionOutcome o;
        o.actionId = actionId;
        o.correlationId = "foreign-corr";
        o.success = true;
        o.message = "foreign";
        o.generation = generation_;
        outcomeSink_(o);
    }

    // test drivers — a real adapter only projects while a session is live.
    void loseSession()
    {
        connected_ = false;
        if (stateSink_)
            stateSink_(msg::ConnectionState::Disconnected);
    }
    void pushTag(const std::string &path, double value, int quality)
    {
        if (connected_ && tagSink_)
            tagSink_(msg::TagUpdate{path, value, quality, 1234});
    }
    void pushSource(const std::string &name, const std::string &type)
    {
        if (connected_ && sourceSink_)
            sourceSink_(msg::SourceUpdate{name, type,
                                          msg::ConnectionState::Connected});
    }

    std::vector<std::string> connectCalls;
    std::vector<msg::PublishCommand> published;
    std::vector<msg::ActionCommand> submitted;
    bool acceptConnect{true};
    bool acceptPublish{true};
    bool mockSelected{false};
    std::int64_t generation_{7};
    std::string lastCorrelation;

    // #1187 frozen requirement 7 seams: prove the bridge detaches its
    // projections on teardown, so a late callback reaches nobody.
    bool hasTagSink() const { return static_cast<bool>(tagSink_); }
    bool hasSourceSink() const { return static_cast<bool>(sourceSink_); }
    bool hasStateSink() const { return static_cast<bool>(stateSink_); }

private:
    int corrCounter_{0};
    bool connected_{false};
    TagSink tagSink_;
    SourceSink sourceSink_;
    StateSink stateSink_;
    ActionOutcomeSink outcomeSink_;
};

}  // namespace

class MqttBoundaryTest : public QObject {
    Q_OBJECT

private slots:
    // ── unit: port contract ─────────────────────────────────────────────
    void unit_fail_closed_connect_without_port()
    {
        // No injected port: the bridge must not fabricate a session.
        huayan::dashboard::MqttDataBridge bridge(nullptr);
        bridge.setMockMode(false);
        QSignalSpy spy(&bridge, &huayan::dashboard::MqttDataBridge::connectionChanged);

        bridge.connectToBroker();

        QVERIFY(!bridge.isConnected());
        QVERIFY(spy.count() >= 1);  // reports the failure, does not stay silent
    }

    void unit_connect_delegates_to_port()
    {
        auto port = std::make_shared<FakeMessagingPort>();
        huayan::dashboard::MqttDataBridge bridge(port);
        bridge.setMockMode(false);

        bridge.connectToBroker();

        QCOMPARE(port->connectCalls.size(), std::size_t(1));
        QVERIFY(bridge.isConnected());
    }

    void unit_queued_samples_cannot_cross_reconnect()
    {
        auto port = std::make_shared<FakeMessagingPort>();
        huayan::dashboard::MqttDataBridge bridge(port);
        bridge.connectToBroker();
        QSignalSpy samples(&bridge, &huayan::dashboard::MqttDataBridge::tagUpdated);
        std::thread oldSession([&] {
            port->pushTag("test/value", 11.0, 0);
        });
        oldSession.join();
        QCOMPARE(samples.count(), 0);
        bridge.disconnectFromBroker();
        bridge.connectToBroker();
        QCoreApplication::processEvents();
        QCOMPARE(samples.count(), 0);
        std::thread newSession([&] {
            port->pushTag("test/value", 22.0, 0);
        });
        newSession.join();
        QTRY_COMPARE(samples.count(), 1);
        QCOMPARE(samples.at(0).at(1).toDouble(), 22.0);
    }

    void unit_queued_old_sample_and_duplicate_connect_cannot_cross_automatic_recovery()
    {
        auto port = std::make_shared<FakeMessagingPort>();
        huayan::dashboard::MqttDataBridge bridge(port);
        bridge.connectToBroker();
        QSignalSpy samples(&bridge, &huayan::dashboard::MqttDataBridge::tagUpdated);
        std::thread oldSession([&] {
            port->pushTag("test/value", 11.0, 0);
            port->pushSource("old-session-only", "mqtt");
        });
        oldSession.join();
        QCOMPARE(samples.count(), 0);
        port->loseSession();
        bridge.connectToBroker(); // a pending automatic retry already owns this attempt
        QTRY_VERIFY(bridge.isConnected());
        QCOMPARE(port->connectCalls.size(), std::size_t(2));
        QCOMPARE(samples.count(), 0);
        for (const auto &item : bridge.diagnostics())
            QVERIFY(item.toMap().value("name").toString() != QStringLiteral("old-session-only"));
        port->pushTag("test/value", 22.0, 0);
        QTRY_COMPARE(samples.count(), 1);
        QCOMPARE(samples.at(0).at(1).toDouble(), 22.0);
    }

    void unit_queued_source_cannot_cross_reconnect()
    {
        auto port = std::make_shared<FakeMessagingPort>();
        huayan::dashboard::MqttDataBridge bridge(port);
        bridge.connectToBroker();
        std::thread oldSession([&] {
            port->pushSource("old-session-only", "mqtt");
        });
        oldSession.join();
        bridge.disconnectFromBroker();
        bridge.connectToBroker();
        QCoreApplication::processEvents();
        for (const auto &item : bridge.diagnostics())
            QVERIFY(item.toMap().value("name").toString() != QStringLiteral("old-session-only"));
    }

    void unit_diagnostics_changed_allows_reentrant_qml_style_readback()
    {
        // QML's diagnostics binding immediately calls diagnostics() when the
        // notify signal fires. A previous implementation emitted that signal
        // while m_diagMutex was locked, which could deadlock the UI event
        // thread and prevent MQTT state/sample projection.
        auto port = std::make_shared<FakeMessagingPort>();
        huayan::dashboard::MqttDataBridge bridge(port);
        int notifications = 0;
        bool sawConnecting = false;
        bool sawConnected = false;
        QObject::connect(&bridge, &huayan::dashboard::MqttDataBridge::diagnosticsChanged,
                         &bridge, [&]() {
            const QVariantList items = bridge.diagnostics();
            ++notifications;
            for (const auto &value : items) {
                const auto item = value.toMap();
                if (item.value(QStringLiteral("name")).toString()
                    != QStringLiteral("MQTT Broker"))
                    continue;
                const int status = item.value(QStringLiteral("status")).toInt();
                // Actual enum mapping is a product implementation detail;
                // the invariant is that synchronous readback observes the
                // published entry without blocking on a held mutex.
                if (status != -1)
                    sawConnecting = true;
                if (bridge.isConnected())
                    sawConnected = true;
            }
        });
        bridge.connectToBroker();
        QVERIFY(notifications >= 2);
        QVERIFY(sawConnecting);
        QVERIFY(sawConnected);
        QVERIFY(bridge.isConnected());
    }

    void unit_security_mode_rejection_preserves_configuration()
    {
        auto port = std::make_shared<FakeMessagingPort>();
        huayan::dashboard::MqttDataBridge bridge(port);
        bridge.enforcePackageBrokerAuthorization(QStringLiteral("mqtts://site-a:8883"));
        bridge.connectToBroker();
        QVERIFY(bridge.packageBrokerGuardEnabled());
        QVERIFY(!bridge.approvedBrokerConfigured());
        QCOMPARE(bridge.brokerUrl(), QString());
        QCOMPARE(port->connectCalls.size(), std::size_t(0));

        bridge.enforcePackageBrokerAuthorization(QStringLiteral("tcp://site-a:1883"));
        bridge.connectToBroker();
        QCOMPARE(port->connectCalls.size(), std::size_t(1));
        QVERIFY(bridge.isConnected());

        // Prohibited edits cannot tear down or replace the admitted session,
        // and a bad candidate cannot initiate a new transport.
        bridge.setBrokerUrl(QStringLiteral("mqtts://site-a:8883"));
        bridge.setBrokerUrl(QStringLiteral("tcp://user:TEST_SECRET_SENTINEL@site-a:1883"));
        bridge.enforcePackageBrokerAuthorization(QStringLiteral("ssl://site-a:8883"));
        QCOMPARE(bridge.brokerUrl(), QStringLiteral("tcp://site-a:1883"));
        QVERIFY(bridge.approvedBrokerConfigured());
        QVERIFY(bridge.isConnected());
        QCOMPARE(port->connectCalls.size(), std::size_t(1));

        bridge.disconnectFromBroker();
        bridge.enforcePackageBrokerAuthorization(QString());
        bridge.setBrokerUrl(QStringLiteral("mqtts://site-a:8883"));
        bridge.connectToBroker();
        QCOMPARE(port->connectCalls.size(), std::size_t(1));
        QCOMPARE(bridge.brokerUrl(), QString());
        QVERIFY(!bridge.isConnected());
    }

    void unit_rejected_edit_never_connects_old_plain_endpoint()
    {
        auto defaultPort = std::make_shared<FakeMessagingPort>();
        huayan::dashboard::MqttDataBridge dev(defaultPort);
        QCOMPARE(dev.brokerUrl(), QStringLiteral("tcp://localhost:1883"));
        dev.setBrokerUrl(QStringLiteral("mqtts://localhost:8883"));
        dev.connectToBroker();
        QCOMPARE(defaultPort->connectCalls.size(), std::size_t(0));
        QCOMPARE(dev.brokerUrl(), QStringLiteral("tcp://localhost:1883"));
        dev.setBrokerUrl(QStringLiteral("tcp://localhost:1883"));
        dev.connectToBroker();
        QCOMPARE(defaultPort->connectCalls.size(), std::size_t(1));

        auto formalPort = std::make_shared<FakeMessagingPort>();
        huayan::dashboard::MqttDataBridge formal(formalPort);
        formal.enforcePackageBrokerAuthorization(QStringLiteral("tcp://site-a:1883"));
        formal.setBrokerUrl(QStringLiteral("mqtts://site-a:8883"));
        formal.connectToBroker();
        QCOMPARE(formalPort->connectCalls.size(), std::size_t(0));
        QCOMPARE(formal.brokerUrl(), QStringLiteral("tcp://site-a:1883"));
        formal.setBrokerUrl(QStringLiteral("tcp://site-a:1883"));
        formal.connectToBroker();
        QCOMPARE(formalPort->connectCalls.size(), std::size_t(1));
        QVERIFY(formal.isConnected());
        formal.setBrokerUrl(QStringLiteral("tcp://other:1883"));
        QVERIFY(formal.isConnected());
        formalPort->loseSession();
        QTest::qWait(650); // exceeds the normal first recovery delay; no old fallback
        QVERIFY(!formal.isConnected());
        QCOMPARE(formalPort->connectCalls.size(), std::size_t(1));
        formal.connectToBroker();
        QCOMPARE(formalPort->connectCalls.size(), std::size_t(1));
        formal.enforcePackageBrokerAuthorization(QStringLiteral("tcp://site-a:1883"));
        formal.connectToBroker();
        QCOMPARE(formalPort->connectCalls.size(), std::size_t(2));
    }

    void unit_adapter_rejects_unsupported_security_before_transport()
    {
        huayan::adapters::mqtt_bridge::HyMqttRuntimeAdapter adapter;
        const auto generation = adapter.sessionGenerationCount();
        const std::vector<std::string> rejected{
            "mqtts://localhost:8883",
            "ssl://localhost:8883",
            "tcp://user:TEST_SECRET_SENTINEL@localhost:1883",
            "tcp://user%40localhost:1883",
            "tcp://localhost:65536",
            "tcp://localhost:1883?password=TEST_SECRET_SENTINEL",
        };
        for (const auto& endpoint : rejected) {
            QVERIFY(!adapter.connect(endpoint));
            QCOMPARE(adapter.sessionGenerationCount(), generation);
            QVERIFY(!adapter.isConnected());
            QVERIFY(!adapter.isSubscribed());
            QCOMPARE(adapter.connectSuccessCallbackCount(), 0);
            QCOMPARE(adapter.connectFailureCallbackCount(), 0);
        }
    }

    void unit_formal_package_without_binding_cannot_connect_via_gui()
    {
        auto port = std::make_shared<FakeMessagingPort>();
        huayan::dashboard::MqttDataBridge bridge(port);
        bridge.enforcePackageBrokerAuthorization(QString());

        QVERIFY(bridge.packageBrokerGuardEnabled());
        QVERIFY(!bridge.approvedBrokerConfigured());
        QCOMPARE(bridge.brokerUrl(), QString());
        bridge.connectToBroker();
        QCOMPARE(port->connectCalls.size(), std::size_t(0));

        // A QML TextField writes the same Q_PROPERTY setter; it cannot turn
        // CandidateReadyInactive into an authorized live site session.
        bridge.setBrokerUrl(QStringLiteral("tcp://unapproved:1883"));
        QCOMPARE(bridge.brokerUrl(), QString());
        bridge.connectToBroker();
        QCOMPARE(port->connectCalls.size(), std::size_t(0));

        bridge.setMockMode(true);
        QVERIFY(!bridge.mockMode());
    }

    void unit_formal_package_pins_authorized_endpoint_across_reconnect()
    {
        auto port = std::make_shared<FakeMessagingPort>();
        huayan::dashboard::MqttDataBridge bridge(port);
        bridge.enforcePackageBrokerAuthorization(QStringLiteral("tcp://site-a:1883"));

        QVERIFY(bridge.packageBrokerGuardEnabled());
        QVERIFY(bridge.approvedBrokerConfigured());
        QCOMPARE(bridge.brokerUrl(), QStringLiteral("tcp://site-a:1883"));
        bridge.connectToBroker();
        QCOMPARE(port->connectCalls.size(), std::size_t(1));
        QCOMPARE(port->connectCalls.back(), std::string("tcp://site-a:1883"));
        QVERIFY(bridge.isConnected());

        // Editing a live broker URL must not disconnect/reconnect to site B.
        bridge.setBrokerUrl(QStringLiteral("tcp://site-b:1883"));
        QCOMPARE(bridge.brokerUrl(), QStringLiteral("tcp://site-a:1883"));
        QCOMPARE(port->connectCalls.size(), std::size_t(1));
        QVERIFY(bridge.isConnected());

        bridge.disconnectFromBroker();
        bridge.setBrokerUrl(QStringLiteral("tcp://site-b:1883"));
        bridge.connectToBroker();
        QCOMPARE(port->connectCalls.size(), std::size_t(1));
        bridge.setBrokerUrl(QStringLiteral("tcp://site-a:1883"));
        bridge.connectToBroker();
        QCOMPARE(port->connectCalls.size(), std::size_t(2));
        QCOMPARE(port->connectCalls.back(), std::string("tcp://site-a:1883"));

        bridge.setMockMode(true);
        QVERIFY(!bridge.mockMode());
    }

    void unit_publish_refused_without_session()
    {
        auto port = std::make_shared<FakeMessagingPort>();
        port->acceptConnect = false;
        huayan::dashboard::MqttDataBridge bridge(port);
        bridge.setMockMode(false);

        bridge.connectToBroker();          // refused
        bridge.publishTag("a", "b", "c", 1.0);

        // Refused publish must not reach the adapter.
        QCOMPARE(port->published.size(), std::size_t(0));
    }

    void unit_publish_forwards_controlled_command()
    {
        auto port = std::make_shared<FakeMessagingPort>();
        huayan::dashboard::MqttDataBridge bridge(port);
        bridge.setMockMode(false);
        bridge.connectToBroker();

        bridge.publishTag("area", "device", "tag", 42.5);

        QCOMPARE(port->published.size(), std::size_t(1));
        QCOMPARE(QString::fromStdString(port->published[0].tagPath),
                 QStringLiteral("area/device/tag"));
        QCOMPARE(port->published[0].value, 42.5);
    }

    // ── contract: the bridge is protocol-free ───────────────────────────
    void contract_bridge_declares_no_protocol_dependency()
    {
        // The Runtime bridge source must not mention MQTT protocol internals.
        const QString src = readSource(QStringLiteral(
            "apps/runtime/src/dashboard/MqttDataBridge.cpp"));
        QVERIFY2(!src.contains(QStringLiteral("mqtt/async_client")),
                 "Runtime bridge must not include paho.mqtt.cpp headers");
        QVERIFY2(!src.contains(QStringLiteral("MQTTAsync_")),
                 "Runtime bridge must not call the protocol C API directly");
        QVERIFY2(!src.contains(QStringLiteral("huayan/v1/tags")),
                 "topic/wire knowledge belongs to the adapter boundary");
    }

    void contract_runtime_target_links_no_protocol_client()
    {
        const QString cmake = readSource(
            QStringLiteral("apps/runtime/CMakeLists.txt"));
        QVERIFY2(!cmake.contains(QStringLiteral("huayan_resolve_paho_mqtt")),
                 "Runtime must not resolve a MQTT protocol client");
        QVERIFY2(!cmake.contains(QStringLiteral("PAHO")),
                 "Runtime must not link a PAHO target");
    }

    void contract_adapter_owns_the_session()
    {
        const QString cmake = readSource(
            QStringLiteral("src/adapters/CMakeLists.txt"));
        QVERIFY2(cmake.contains(QStringLiteral("huayan_resolve_paho_mqtt")),
                 "the adapter boundary owns the protocol client resolution");
        const QString impl = readSource(QStringLiteral(
            "src/adapters/mqtt-bridge/hy_mqtt_runtime_adapter.cpp"));
        QVERIFY2(impl.contains(QStringLiteral("MQTTAsync_")),
                 "the adapter boundary owns the protocol session");
    }

    // ── integration: projections reach the QML surface ──────────────────
    void integration_tag_projection_reaches_qml_surface()
    {
        auto port = std::make_shared<FakeMessagingPort>();
        huayan::dashboard::MqttDataBridge bridge(port);
        bridge.setMockMode(false);
        bridge.connectToBroker();

        QSignalSpy spy(&bridge, &huayan::dashboard::MqttDataBridge::tagUpdated);
        port->pushTag("area/device/tag", 7.5, 0);

        QCOMPARE(spy.count(), 1);
        // F2: real samples reach the canonical Runtime authority via tagUpdated.
        // The bridge's mock cache must NOT hold real current-state (no shadow
        // state), so a real-mode query fails closed.
        QCOMPARE(bridge.tagValue(QStringLiteral("area/device/tag")), 0.0);
        QCOMPARE(bridge.tagQuality(QStringLiteral("area/device/tag")),
                 static_cast<int>(huayan::dashboard::TagQuality::Bad));
    }

    void integration_source_projection_updates_diagnostics()
    {
        auto port = std::make_shared<FakeMessagingPort>();
        huayan::dashboard::MqttDataBridge bridge(port);
        bridge.setMockMode(false);
        bridge.connectToBroker();

        QSignalSpy spy(&bridge,
                       &huayan::dashboard::MqttDataBridge::diagnosticsChanged);
        port->pushSource("realtime", "mqtt");

        QVERIFY(spy.count() >= 1);
    }

    // ── boundary: no silent mock fallback ───────────────────────────────
    void boundary_real_mode_never_silently_mocks()
    {
        auto port = std::make_shared<FakeMessagingPort>();
        port->acceptConnect = false;
        huayan::dashboard::MqttDataBridge bridge(port);
        bridge.setMockMode(false);

        bridge.connectToBroker();
        QVERIFY(!bridge.isConnected());

        // A real (requested) connection that fails must not be replaced by
        // fabricated tag data: with no session, no tag may be reported.
        // The bridge must not invent a value for an unknown tag either.
        QCOMPARE(bridge.tagValue(QStringLiteral("area/device/tag")), 0.0);
        QCOMPARE(bridge.tagQuality(QStringLiteral("area/device/tag")),
                 static_cast<int>(huayan::dashboard::TagQuality::Bad));

        // And it must have asked the adapter boundary for a real session.
        QVERIFY(!port->connectCalls.empty());
        QCOMPARE(QString::fromStdString(port->connectCalls.back()),
                 QStringLiteral("tcp://localhost:1883"));
    }

    void boundary_failed_connection_reports_error_state()
    {
        auto port = std::make_shared<FakeMessagingPort>();
        port->acceptConnect = false;
        huayan::dashboard::MqttDataBridge bridge(port);
        bridge.setMockMode(false);

        QSignalSpy spy(&bridge,
                       &huayan::dashboard::MqttDataBridge::diagnosticsChanged);
        bridge.connectToBroker();

        // Failure is surfaced (diagnostics refresh + connectionChanged), never
        // silently swallowed into a fake success.
        QVERIFY(spy.count() >= 1);
        QVERIFY(!bridge.isConnected());
    }

    // ── #1187 frozen requirement 6: negative tests for the command path ──

    void cmd_no_port_is_deterministic_failure()
    {
        huayan::control::DeviceActionExecutor ex;
        QSignalSpy failed(&ex, &huayan::control::DeviceActionExecutor::actionFailed);
        QSignalSpy completed(&ex,
                             &huayan::control::DeviceActionExecutor::actionCompleted);

        ex.executeAction(QStringLiteral("setpoint"), QStringLiteral("a"),
                         QStringLiteral("b"), QStringLiteral("c"), 1.0);

        QCOMPARE(failed.count(), 1);      // explicit failure
        QCOMPARE(completed.count(), 0);   // NOT a simulated success
        // no successful history entry may exist
        const QVariantList hist = ex.actionHistoryAsVariant();
        for (const QVariant &v : hist)
            QVERIFY(!v.toMap().value(QStringLiteral("success")).toBool());
    }

    void cmd_broker_unavailable_is_failure_not_simulation()
    {
        auto port = std::make_shared<FakeMessagingPort>();
        port->acceptConnect = false;
        huayan::control::DeviceActionExecutor ex;
        ex.setMessagingPort(port);

        QSignalSpy failed(&ex, &huayan::control::DeviceActionExecutor::actionFailed);
        ex.executeAction(QStringLiteral("toggle"), QStringLiteral("a"),
                         QStringLiteral("b"), QStringLiteral("c"), 1.0);

        // Real mode (mock not selected) + no session => deterministic failure.
        QCOMPARE(failed.count(), 1);
        QCOMPARE(port->submitted.size(), std::size_t(1));
    }

    void cmd_stale_session_result_is_ignored()
    {
        auto port = std::make_shared<FakeMessagingPort>();
        port->connect("tcp://localhost:1883");   // real live session
        huayan::control::DeviceActionExecutor ex;
        ex.setMessagingPort(port);

        const QString id = ex.executeAction(
            QStringLiteral("setpoint"), QStringLiteral("a"),
            QStringLiteral("b"), QStringLiteral("c"), 1.0);
        QVERIFY(!id.isEmpty());
        QVERIFY(ex.isActionPending(id));

        // An outcome from an older generation must not complete it.
        port->completeStale(id.toStdString());
        QVERIFY(ex.isActionPending(id));
    }

    void cmd_explicit_mock_yields_deterministic_success()
    {
        auto port = std::make_shared<FakeMessagingPort>();
        port->mockSelected = true;          // explicit selection only
        huayan::control::DeviceActionExecutor ex;
        ex.setMessagingPort(port);

        QSignalSpy completed(
            &ex, &huayan::control::DeviceActionExecutor::actionCompleted);
        const QString id = ex.executeAction(QStringLiteral("toggle"), QStringLiteral("a"),
                         QStringLiteral("b"), QStringLiteral("c"), 1.0);
        QVERIFY(ex.isActionPending(id));
        QCOMPARE(completed.count(), 0); // ticket identity must be recorded before completion
        QTRY_COMPARE(completed.count(), 1);
        QVERIFY(!ex.isActionPending(id));
        QCOMPARE(completed.first().at(0).toString(), id);
        QVERIFY(completed.first().at(1).toBool());
        QCOMPARE(port->submitted.size(), std::size_t(1));
    }

    void cmd_executor_has_no_protocol_or_bridge_dependency()
    {
        const QString src = readSource(QStringLiteral(
            "apps/runtime/src/control/ActionExecutor.cpp"));
        QVERIFY2(!src.contains(QStringLiteral("MqttDataBridge")),
                 "executor must not depend on MqttDataBridge");
        QVERIFY2(!src.contains(QStringLiteral("mqtt/async_client")),
                 "executor must not include protocol headers");
        QVERIFY2(!src.contains(QStringLiteral("huayan/v1/action")),
                 "topic construction belongs to the adapter boundary");
        // missing transport must not be treated as simulated success
        QVERIFY2(!src.contains(QStringLiteral("Simulated (no bridge)")),
                 "a missing transport must fail closed, not simulate");
    }

    void cmd_real_completion_returns_through_controlled_path()
    {
        auto port = std::make_shared<FakeMessagingPort>();
        port->connect("tcp://localhost:1883");   // real live session
        huayan::control::DeviceActionExecutor ex;
        ex.setMessagingPort(port);

        const QString id = ex.executeAction(
            QStringLiteral("setpoint"), QStringLiteral("a"),
            QStringLiteral("b"), QStringLiteral("c"), 2.0);
        QVERIFY(ex.isActionPending(id));

        QSignalSpy completed(&ex, &huayan::control::DeviceActionExecutor::actionCompleted);
        port->completeReal(id.toStdString(), true, "confirmed");
        QVERIFY(ex.isActionPending(id));
        QCOMPARE(completed.count(), 0);
        QTRY_COMPARE(completed.count(), 1);
        QVERIFY(!ex.isActionPending(id));
        QCOMPARE(completed.first().at(0).toString(), id);
        QVERIFY(completed.first().at(1).toBool());
    }

    // ── R2-1: real async connection lifecycle ───────────────────────────

    void async_connected_is_not_fabricated_before_callback()
    {
        // A real adapter must not report Connected merely because connect()
        // was initiated: the terminal state is decided by the paho callbacks.
        huayan::adapters::mqtt_bridge::HyMqttRuntimeAdapter adapter;
        QVERIFY(!adapter.isConnected());      // silent, not "Connected"
        QVERIFY(!adapter.isSubscribed());     // nothing subscribed yet
        QCOMPARE(adapter.connectSuccessCallbackCount(), 0);
        QCOMPARE(adapter.connectFailureCallbackCount(), 0);

        // Pointing at an unreachable broker must keep it disconnected and must
        // not fabricate a session (no broker is available in this environment).
        adapter.connect("tcp://127.0.0.1:1");

        // Immediately after initiation the adapter may be "connecting", but it
        // must never claim a subscribed/connected session without the callback.
        QVERIFY(!adapter.isSubscribed());
    }

    void async_unreachable_broker_is_deterministic_error()
    {
        huayan::adapters::mqtt_bridge::HyMqttRuntimeAdapter adapter;
        QStringList states;
        adapter.setStateSink([&states](msg::ConnectionState s) {
            states << QString::number(static_cast<int>(s));
        });

        const bool initiated = adapter.connect("tcp://127.0.0.1:1");
        QVERIFY2(initiated, "the connect request must be accepted as an initiation");

        // Wait for the library's terminal outcome (bounded by its own connect
        // timeout) instead of asserting after a fixed short sleep.
        for (int i = 0; i < 80
             && adapter.terminalState() != msg::ConnectionState::Error; ++i) {
            QTest::qWait(100);
        }

        QVERIFY(!adapter.isConnected());
        QVERIFY(!adapter.isSubscribed());
        // The refusal must surface as a real terminal event.
        QVERIFY2(adapter.connectFailureCallbackCount() >= 1,
                 "an unreachable broker must produce a failure callback");
        QVERIFY2(adapter.terminalState() == msg::ConnectionState::Error,
                 "an unreachable broker must reach the terminal Error state");
        QVERIFY(adapter.connectSuccessCallbackCount() == 0);

        // No fabricated success anywhere in the observed state sequence.
        QVERIFY(!states.contains(
            QString::number(static_cast<int>(msg::ConnectionState::Connected))));
    }

    void async_empty_broker_url_fails_closed()
    {
        huayan::adapters::mqtt_bridge::HyMqttRuntimeAdapter adapter;
        QCOMPARE(adapter.connect(""), false);
        QVERIFY(!adapter.isConnected());
        QVERIFY(!adapter.isSubscribed());
    }

    void async_adapter_subscribes_only_after_connect_success()
    {
        // Structural proof: the subscription call sites live behind the
        // connect-success callback, not in connect() before confirmation.
        const QString src = readSource(QStringLiteral(
            "src/adapters/mqtt-bridge/hy_mqtt_runtime_adapter.cpp"));
        QVERIFY2(src.contains(QStringLiteral("onConnectSuccess")),
                 "connect-success callback must exist");
        QVERIFY2(src.contains(QStringLiteral("onConnectFailure")),
                 "connect-failure callback must exist");
        QVERIFY2(src.contains(QStringLiteral("issueSubscriptions")),
                 "subscriptions must be issued from a dedicated step");
        // connect() must not issue subscriptions inline any more.
        const int connectIdx = src.indexOf(QStringLiteral("::connect("));
        const int issueIdx = src.indexOf(QStringLiteral("void issueSubscriptions"));
        QVERIFY(connectIdx > 0 && issueIdx > 0);
        const QString connectBody = src.mid(
            connectIdx, src.indexOf(QStringLiteral("void HyMqttRuntimeAdapter::disconnect")) - connectIdx);
        QVERIFY2(!connectBody.contains(QStringLiteral("MQTTAsync_subscribe")),
                 "connect() must not subscribe before the session is confirmed");
    }

    // ── R2-2: generation + shutdown safety ──────────────────────────────

    void shutdown_invalidates_generation_before_destroy()
    {
        huayan::adapters::mqtt_bridge::HyMqttRuntimeAdapter adapter;
        adapter.connect("tcp://127.0.0.1:1");   // admitted attempt
        const int genBefore = adapter.sessionGenerationCount();

        adapter.disconnect();
        // The generation must advance on teardown so every in-flight callback
        // is recognised as stale (no raw context outliving the session).
        QVERIFY(adapter.sessionGenerationCount() > genBefore);
        QVERIFY(!adapter.isConnected());
        QVERIFY(!adapter.isSubscribed());
    }

    void shutdown_marks_shutting_down_before_teardown()
    {
        auto adapter = std::make_unique<
            huayan::adapters::mqtt_bridge::HyMqttRuntimeAdapter>();
        QVERIFY(!adapter->isShuttingDown());
        adapter->disconnect();
        // disconnect() itself does not set shuttingDown (only the destructor
        // does), so the adapter stays usable for an explicit reconnect.
        QVERIFY(!adapter->isShuttingDown());
        adapter.reset();   // destructor: must not crash or emit after teardown
        // Real assertion (replaces a placeholder-true, #2719 / TD-16 假绿归零):
        // teardown state must be PER INSTANCE — if the destructor latched a
        // static/global "shutting down" flag, the next session could never
        // connect again.  A fresh adapter therefore has to start clean.
        auto fresh = std::make_unique<
            huayan::adapters::mqtt_bridge::HyMqttRuntimeAdapter>();
        QVERIFY2(!fresh->isShuttingDown(),
                 "teardown state must be per instance, not a global latch");
        QVERIFY(!fresh->isConnected());
    }

    void shutdown_drops_sink_emissions_after_teardown()
    {
        int stateEmits = 0;
        int afterDisconnect = 0;
        {
            huayan::adapters::mqtt_bridge::HyMqttRuntimeAdapter adapter;
            adapter.setStateSink([&stateEmits](msg::ConnectionState) {
                ++stateEmits;
            });
            adapter.connect("tcp://127.0.0.1:1");
            const int before = stateEmits;
            adapter.disconnect();
            // disconnect() may emit Disconnected; the destructor must not emit.
            afterDisconnect = stateEmits;
            QVERIFY(afterDisconnect >= before);
            QVERIFY(adapter.isShuttingDown() == false);
        }
        // Real assertion (replaces a placeholder-true, #2719 / TD-16 假绿归零):
        // destruction must not push any further state through the sink — the
        // captured lambda is dangling by then — so the emit counter is frozen at
        // the value observed right after the explicit disconnect().
        QCOMPARE(stateEmits, afterDisconnect);
    }

    void shutdown_stale_callback_counter_exists_and_starts_zero()
    {
        huayan::adapters::mqtt_bridge::HyMqttRuntimeAdapter adapter;
        QCOMPARE(adapter.staleCallbacksIgnoredCount(), 0);
    }

    void shutdown_source_has_generation_invalidation_and_drain()
    {
        const QString src = readSource(QStringLiteral(
            "src/adapters/mqtt-bridge/hy_mqtt_runtime_adapter.cpp"));
        // Generation invalidation and the accepted disconnect drain must
        // precede retirement. ZT#68 centralizes the actual Paho destruction:
        // its pending failure callbacks need the old contexts until it returns.
        const int dIdx = src.indexOf(QStringLiteral("::disconnect()"));
        const int dEnd = src.indexOf(QStringLiteral("HyMqttRuntimeAdapter::drainInFlight"), dIdx);
        QVERIFY(dIdx > 0 && dEnd > dIdx);
        const QString discBody = src.mid(dIdx, dEnd - dIdx);
        const int hIdx = src.indexOf(QStringLiteral("void destroyClientAndReleaseContexts()"));
        const int hEnd = src.indexOf(QStringLiteral("void registerSubscription("), hIdx);
        QVERIFY(hIdx > 0 && hEnd > hIdx);
        const QString retireBody = src.mid(hIdx, hEnd - hIdx);
        const auto safeRetirementOrder = [](const QString &disconnect, const QString &retire) {
            const int invalidate = disconnect.indexOf(QStringLiteral("generation.fetch_add"));
            const QString retireCall = QStringLiteral("m_impl->destroyClientAndReleaseContexts();");
            const int firstRetire = disconnect.indexOf(retireCall);
            const int finalRetire = disconnect.lastIndexOf(retireCall);
            const int drain = disconnect.indexOf(QStringLiteral("drainInFlight();"));
            const int destroy = retire.indexOf(QStringLiteral("MQTTAsync_destroy(&client);"));
            const int registryLock = retire.indexOf(QStringLiteral("lock(registryMutex);"));
            const int currentReset = retire.indexOf(QStringLiteral("currentAttempt.reset();"));
            const int subClear = retire.indexOf(QStringLiteral("subscribePool.clear();"));
            const int attemptClear = retire.indexOf(QStringLiteral("attemptPool.clear();"));
            return invalidate >= 0 && firstRetire > invalidate
                && drain > invalidate && finalRetire > drain
                && destroy >= 0 && registryLock > destroy
                && currentReset > registryLock && subClear > registryLock
                && attemptClear > registryLock
                && !disconnect.contains(QStringLiteral("MQTTAsync_destroy("));
        };
        QVERIFY2(safeRetirementOrder(discBody, retireBody),
                 "invalidate and drain BEFORE retirement; destroy the Paho handle BEFORE locking/clearing context pools");
        // Negative controls of the source-order check itself: an early retire,
        // premature context release, or missing actual destroy cannot pass.
        QVERIFY(!safeRetirementOrder(
            QStringLiteral("m_impl->destroyClientAndReleaseContexts();") + discBody, retireBody));
        QString earlyRelease = retireBody;
        earlyRelease.remove(QStringLiteral("attemptPool.clear();"));
        earlyRelease.prepend(QStringLiteral("attemptPool.clear();"));
        QVERIFY(!safeRetirementOrder(discBody, earlyRelease));
        QString missingDestroy = retireBody;
        missingDestroy.remove(QStringLiteral("MQTTAsync_destroy(&client);"));
        QVERIFY(!safeRetirementOrder(discBody, missingDestroy));
        // Every trampoline must carry the ownership guard, and the guard must be
        // constructed from the immutable attempt/request identity (blocker 1).
        QVERIFY2(src.contains(QStringLiteral("struct CallbackGuard")),
                 "the session-ownership guard must exist");
        QCOMPARE(src.count(QStringLiteral("CallbackGuard guard(impl, ")), 6);
        QVERIFY2(!src.contains(QStringLiteral("CallbackGuard guard(impl)")),
                 "a callback must not infer its identity from mutable state");
    }

    // ── #1187 blocker 1: immutable attempt/request identity ─────────────

    void attempt_identity_is_captured_and_never_inferred_later()
    {
        huayan::adapters::mqtt_bridge::HyMqttRuntimeAdapter adapter;
        QCOMPARE(adapter.activeAttemptGeneration(), std::int64_t(0));

        adapter.connect("tcp://127.0.0.1:1");
        const std::int64_t attemptGeneration = adapter.activeAttemptGeneration();
        QVERIFY2(attemptGeneration > 0,
                 "the attempt must expose the identity handed to its callbacks");
        // The identity callbacks were registered with is this attempt's, not a
        // later counter read.
        QCOMPARE(attemptGeneration, adapter.sessionGeneration());

        adapter.disconnect();
        QVERIFY2(adapter.sessionGeneration() > attemptGeneration,
                 "teardown must invalidate the attempt identity");
    }

    // ── #1187 blocker 3: initiation vs terminal contract ────────────────

    void connect_initiation_is_not_reported_as_a_session()
    {
        huayan::adapters::mqtt_bridge::HyMqttRuntimeAdapter adapter;
        const bool initiated = adapter.connect("tcp://127.0.0.1:1");

        // Initiation is accepted ...
        QVERIFY2(initiated, "a valid connect request must be accepted as an initiation");
        // ... but it is NOT a session, and the observed state is not Connected.
        QVERIFY(!adapter.isConnected());
        QVERIFY(!adapter.isSubscribed());
        QVERIFY(adapter.terminalState() != msg::ConnectionState::Connected);
    }

    void unreachable_broker_reaches_a_terminal_state()
    {
        huayan::adapters::mqtt_bridge::HyMqttRuntimeAdapter adapter;
        QVERIFY(adapter.connect("tcp://127.0.0.1:1"));

        // A refused broker must settle on a decisive terminal state rather than
        // remaining in "Connecting" forever; poll the real event, bounded by the
        // library's own connect timeout.
        for (int i = 0; i < 80
             && adapter.terminalState() != msg::ConnectionState::Error; ++i) {
            QTest::qWait(100);
        }
        QVERIFY2(adapter.terminalState() == msg::ConnectionState::Error,
                 "a refused connection must reach the terminal Error state");
        QVERIFY(!adapter.isConnected());
    }

    // ── #1187 blocker 5/6: real result binding + synchronized identity ──

    void action_result_binding_rejects_foreign_and_stale_completions()
    {
        huayan::adapters::mqtt_bridge::HyMqttRuntimeAdapter adapter;
        adapter.setMockSelected(true);
        int delivered = 0;
        adapter.setActionOutcomeSink(
            [&delivered](const msg::ActionOutcome &) { ++delivered; });

        msg::ActionCommand command;
        command.actionId = "a1";
        command.actionType = "toggle";
        const msg::CommandTicket ticket =
            adapter.submitActionTicket(command, msg::CommandMode::Mock);
        QVERIFY(ticket.accepted);
        QVERIFY(!ticket.correlationId.empty());
        QCOMPARE(delivered, 1);
        QVERIFY2(adapter.actionResultReceivedCount() >= 1,
                 "a bound completion must be counted as received");

        // A foreign correlation must never complete anything.
        msg::ActionOutcome foreign;
        foreign.actionId = "a1";
        foreign.correlationId = "foreign-corr";
        foreign.success = true;
        foreign.generation = adapter.sessionGeneration();
        adapter.deliverActionOutcome(foreign);
        QCOMPARE(delivered, 1);

        // A completion from a superseded generation must never complete anything.
        msg::ActionOutcome stale;
        stale.actionId = "a1";
        stale.correlationId = ticket.correlationId;
        stale.success = true;
        stale.generation = ticket.generation - 1;
        adapter.deliverActionOutcome(stale);
        QCOMPARE(delivered, 1);

        QVERIFY2(adapter.actionResultRejectedCount() >= 2,
                 "both foreign and stale completions must be rejected");
    }

    void action_result_wire_body_carries_the_correlation_identity()
    {
        const QString src = readSource(QStringLiteral(
            "src/adapters/mqtt-bridge/hy_mqtt_runtime_adapter.cpp"));
        // The identity must be minted before the body is encoded and must appear
        // inside the encoded body (blocker 6).
        QVERIFY2(src.contains(QStringLiteral("encodeActionBody(command, ticket.correlationId)")),
                 "the wire body must be encoded with the acceptance identity");
        QVERIFY2(src.contains(QStringLiteral("correlationId")),
                 "the encoded body must carry the correlation identity");
        QVERIFY2(src.contains(QStringLiteral("isIssuedCorrelation")),
                 "issued correlations must be read under their own lock");
        // The result namespace must be part of the session subscription set.
        QVERIFY2(src.contains(QStringLiteral("kActionTopic")),
                 "the result namespace must be subscribed on the live session");
    }

    // ── #1187 blocker 7 (packet 004 blocker 2): accepted quality semantics ──

    void accepted_numeric_quality_mapping_is_exact()
    {
        using huayan::adapters::mqtt_bridge::HyMqttRuntimeAdapter;
        // Accepted legacy semantics: >=192 Bad, 64..191 Uncertain, else Good.
        // (A behavioural proof: the mapping is observable without a broker.)
        QCOMPARE(HyMqttRuntimeAdapter::acceptedQualityForSeam(0),
                 static_cast<int>(msg::TagQuality::Good));
        QCOMPARE(HyMqttRuntimeAdapter::acceptedQualityForSeam(1),
                 static_cast<int>(msg::TagQuality::Good));
        QCOMPARE(HyMqttRuntimeAdapter::acceptedQualityForSeam(63),
                 static_cast<int>(msg::TagQuality::Good));
        QCOMPARE(HyMqttRuntimeAdapter::acceptedQualityForSeam(64),
                 static_cast<int>(msg::TagQuality::Uncertain));
        QCOMPARE(HyMqttRuntimeAdapter::acceptedQualityForSeam(191),
                 static_cast<int>(msg::TagQuality::Uncertain));
        QCOMPARE(HyMqttRuntimeAdapter::acceptedQualityForSeam(192),
                 static_cast<int>(msg::TagQuality::Bad));
        QCOMPARE(HyMqttRuntimeAdapter::acceptedQualityForSeam(255),
                 static_cast<int>(msg::TagQuality::Bad));
    }

    // ── MQTT 3.1.1 [MQTT-3.1.3-5] client identity (cloud review 6905441672) ─
    // OLD implementation (retained here as a failure record, not code):
    //   "huayan-runtime-" + decimal(processToken) + "-" + decimal(generation)
    // Two defects: (1) 33+ bytes and '-' → outside the 1..23-byte alphanumeric
    // envelope a conforming broker MUST accept; (2) generation restarted at 1 in
    // every adapter instance, so two adapters in one process (same processToken)
    // presented the SAME id and were kicked by any broker enforcing uniqueness.
    void client_id_is_mqtt311_interoperable_and_instance_unique()
    {
        using huayan::adapters::mqtt_bridge::HyMqttRuntimeAdapter;

        const std::string validAlphabet = "0123456789ABCDEFGHJKMNPQRSTVWXYZ";
        auto assertValid = [&](const std::string &id) {
            QVERIFY2(id.size() >= 1 && id.size() <= 23,
                     "clientId must be 1..23 bytes");
            for (unsigned char c : id) {
                const bool alnum = (c >= '0' && c <= '9')
                                   || (c >= 'A' && c <= 'Z')
                                   || (c >= 'a' && c <= 'z');
                QVERIFY2(alnum, "clientId must be ASCII alphanumeric only");
                QVERIFY2(validAlphabet.find(static_cast<char>(c))
                             != std::string::npos,
                         "clientId uses the interoperable base32 alphabet");
            }
        };

        // Encode arbitrary entropy through the pure seam: fixed envelope +
        // injective for distinct entropy buffers.
        unsigned char e1[10] = {1,2,3,4,5,6,7,8,9,10};
        unsigned char e2[10] = {10,9,8,7,6,5,4,3,2,1};
        const std::string c1 = HyMqttRuntimeAdapter::encodeClientIdForSeam(e1, 10);
        const std::string c2 = HyMqttRuntimeAdapter::encodeClientIdForSeam(e2, 10);
        assertValid(c1);
        assertValid(c2);
        QVERIFY2(c1 != c2, "distinct entropy must yield distinct clientId");
        QCOMPARE(c1, HyMqttRuntimeAdapter::encodeClientIdForSeam(e1, 10));
        QVERIFY2(c1.rfind("HY", 0) == 0, "stable Huayan identity namespace");

        // Two real adapter instances in THIS process must never share an id —
        // the exact same-process collision the old generation scheme had.
        HyMqttRuntimeAdapter a;
        HyMqttRuntimeAdapter b;
        const std::string ia = a.clientIdForSeam();
        const std::string ib = b.clientIdForSeam();
        assertValid(ia);
        assertValid(ib);
        QVERIFY2(ia != ib, "two adapter instances in one process must differ");
        QCOMPARE(ia, a.clientIdForSeam());
        QVERIFY2(!ia.empty(), "instance identity must be minted at construction");

        // A reconnect reuses the same instance identity (correct cleanSession=1
        // lifecycle); the id is NOT tied to the transient session generation.
        const std::int64_t g0 = a.sessionGeneration();
        QCOMPARE(a.clientIdForSeam(), ia);
        QCOMPARE(g0, a.sessionGeneration());
    }

    void accepted_wire_semantics_are_normalised_in_the_adapter()
    {
        const QString src = readSource(QStringLiteral(
            "src/adapters/mqtt-bridge/hy_mqtt_runtime_adapter.cpp"));
        // `_sys` status vocabulary + type inference.
        QVERIFY2(src.contains(QStringLiteral("connectionStateFromToken")),
                 "the accepted _sys health vocabulary must be honoured");
        QVERIFY2(src.contains(QStringLiteral("inferSourceType")),
                 "an absent source type must be inferred, not hardcoded per site");
        // topic length: the reported length must be honoured.
        QVERIFY2(src.contains(QStringLiteral("std::strlen(topicName)")),
                 "the topic must be read with the reported length");
        // packet 004 blocker 2: one owner for the mapping, outside the MQTT gate.
        QVERIFY2(src.contains(QStringLiteral("acceptedQualityForSeam")),
                 "the accepted mapping must be observable in both builds");
    }

    // ── packet 004 blocker 4/5: one-shot, generation-bound completion ────

    void completion_identity_is_foreign_rejecting_and_one_shot()
    {
        using huayan::adapters::mqtt_bridge::HyMqttRuntimeAdapter;
        HyMqttRuntimeAdapter adapter;
        adapter.setMockSelected(true);
        // A non-zero session generation so a "missing" generation is
        // distinguishable from the bound one.
        QVERIFY(adapter.connect("tcp://127.0.0.1:1"));
        const std::int64_t bound = adapter.sessionGeneration();
        QVERIFY(bound > 0);

        int delivered = 0;
        adapter.setActionOutcomeSink(
            [&delivered](const msg::ActionOutcome &) { ++delivered; });

        msg::ActionCommand command;
        command.actionId = "a1";
        command.actionType = "setpoint";
        const msg::CommandTicket ticket =
            adapter.submitActionTicket(command, msg::CommandMode::Mock);
        QVERIFY(ticket.accepted);
        QCOMPARE(delivered, 1);
        QCOMPARE(ticket.generation, bound);

        const int rejectedBefore = adapter.actionResultRejectedCount();

        // (a) an identity the live session never issued is rejected outright,
        //     even when it claims the current generation.
        msg::ActionOutcome foreign;
        foreign.actionId = "a1";
        foreign.correlationId = "act-never-issued";
        foreign.success = true;
        foreign.generation = bound;
        adapter.deliverActionOutcome(foreign);
        QCOMPARE(delivered, 1);

        // (b) the first valid completion consumed the identity, so a duplicate
        //     cannot complete a second time.
        msg::ActionOutcome duplicate;
        duplicate.actionId = "a1";
        duplicate.correlationId = ticket.correlationId;
        duplicate.success = true;
        duplicate.generation = bound;
        adapter.deliverActionOutcome(duplicate);
        QCOMPARE(delivered, 1);

        QVERIFY2(adapter.actionResultRejectedCount() >= rejectedBefore + 2,
                 "foreign and duplicated completions must both be rejected");
    }

    void wire_result_without_generation_binds_to_its_correlation()
    {
        using huayan::adapters::mqtt_bridge::HyMqttRuntimeAdapter;
        HyMqttRuntimeAdapter adapter;
        QVERIFY(adapter.connect("tcp://127.0.0.1:1"));
        const std::int64_t bound = adapter.sessionGeneration();
        QVERIFY(bound > 0);

        int delivered = 0;
        adapter.setActionOutcomeSink(
            [&delivered](const msg::ActionOutcome &) { ++delivered; });

        const std::string topic =
            QStringLiteral("huayan/v1/action/result/a/b/c").toStdString();

        const std::string identity = adapter.issueLiveCorrelationForSeam();
        QVERIFY(!identity.empty());
        // A wire result that omits the generation is bound to the generation its
        // correlation was issued under — never promoted to "whatever is current".
        adapter.ingestWireMessageForSeam(
            topic, "{\"actionId\":\"a1\",\"correlationId\":\"" + identity
                       + "\",\"success\":true}");
        QCOMPARE(delivered, 1);

        // A wire result carrying a MISMATCHED generation is rejected.
        const std::string identity2 = adapter.issueLiveCorrelationForSeam();
        QVERIFY(!identity2.empty());
        adapter.ingestWireMessageForSeam(
            topic, "{\"actionId\":\"a1\",\"correlationId\":\"" + identity2
                       + "\",\"success\":true,\"generation\":"
                       + std::to_string(bound - 1) + "}");
        QCOMPARE(delivered, 1);
        QVERIFY(adapter.actionResultRejectedCount() >= 1);

        // A wire result whose identity the session never issued is rejected too.
        adapter.ingestWireMessageForSeam(
            topic, "{\"actionId\":\"a1\",\"correlationId\":\"act-unknown\","
                   "\"success\":true}");
        QCOMPARE(delivered, 1);

        const QString src = readSource(QStringLiteral(
            "src/adapters/mqtt-bridge/hy_mqtt_runtime_adapter.cpp"));
        QVERIFY2(!src.contains(QStringLiteral(
                     "static_cast<std::int64_t>(generation.load())")),
                 "a missing generation must never be promoted to the live session");
    }

    // ── packet 005 blocker 1: no leaked projection admission ─────────────

    void non_matching_projection_cannot_pin_detach()
    {
        huayan::adapters::mqtt_bridge::HyMqttRuntimeAdapter adapter;
        adapter.setMockSelected(true);
        int tags = 0;
        int sources = 0;
        adapter.setTagSink([&tags](const msg::TagUpdate &) { ++tags; });
        adapter.setSourceSink([&sources](const msg::SourceUpdate &) { ++sources; });

        // A topic that matches no projection is routed away BEFORE admission ...
        adapter.ingestWireMessageForSeam("unrelated/topic", "{\"value\":1}");
        QCOMPARE(tags, 0);
        QCOMPARE(sources, 0);
        // ... so it leaves nothing in flight.  If the admission leaked, this
        // count would stay above zero and detachSinks() would block forever.
        QCOMPARE(adapter.sinkInFlightForSeam(), 0);

        // An admitted projection (matching topic, malformed payload) must still
        // release exactly once on its own early-return path.
        adapter.ingestWireMessageForSeam("huayan/v1/tags/a/b", "not json");
        QCOMPARE(tags, 1);
        QCOMPARE(adapter.sinkInFlightForSeam(), 0);

        // And detach must therefore complete.
        adapter.detachSinks();
        QCOMPARE(adapter.sinkInFlightForSeam(), 0);
    }

    // ── packet 005 blocker 2: stale -> valid -> duplicate ordering ───────

    void stale_then_valid_then_duplicate_completion_ordering()
    {
        using huayan::adapters::mqtt_bridge::HyMqttRuntimeAdapter;
        HyMqttRuntimeAdapter adapter;
        QVERIFY(adapter.connect("tcp://127.0.0.1:1"));
        const std::int64_t bound = adapter.sessionGeneration();
        QVERIFY(bound > 0);

        int delivered = 0;
        adapter.setActionOutcomeSink(
            [&delivered](const msg::ActionOutcome &) { ++delivered; });

        const std::string identity = adapter.issueLiveCorrelationForSeam();
        QVERIFY(!identity.empty());

        // (1) A stale completion is rejected WITHOUT burning the identity.
        msg::ActionOutcome stale;
        stale.actionId = "a1";
        stale.correlationId = identity;
        stale.success = true;
        stale.generation = bound - 1;
        adapter.deliverActionOutcome(stale);
        QCOMPARE(delivered, 0);

        // (2) The same identity's first VALID completion succeeds exactly once.
        msg::ActionOutcome valid;
        valid.actionId = "a1";
        valid.correlationId = identity;
        valid.success = true;
        valid.generation = bound;
        adapter.deliverActionOutcome(valid);
        QCOMPARE(delivered, 1);
        QCOMPARE(adapter.actionResultReceivedCount(), 1);

        // (3) A duplicate of that completion is rejected.
        adapter.deliverActionOutcome(valid);
        QCOMPARE(delivered, 1);

        QVERIFY2(adapter.actionResultRejectedCount() >= 2,
                 "stale and duplicate completions must both be rejected");
    }

    // ── #1187 blocker 8: sink lifetime ──────────────────────────────────

    void detaching_projections_stops_every_projection()
    {
        huayan::adapters::mqtt_bridge::HyMqttRuntimeAdapter adapter;
        adapter.setMockSelected(true);
        int delivered = 0;
        adapter.setActionOutcomeSink(
            [&delivered](const msg::ActionOutcome &) { ++delivered; });

        adapter.detachSinks();

        // After detaching, no projection may reach anybody — a perfectly bound
        // completion included.
        msg::ActionCommand command;
        command.actionId = "a1";
        command.actionType = "setpoint";
        const msg::CommandTicket ticket =
            adapter.submitActionTicket(command, msg::CommandMode::Mock);
        QVERIFY(ticket.accepted);
        QCOMPARE(delivered, 0);
        QVERIFY2(adapter.actionResultReceivedCount() >= 1,
                 "the completion must still have been accepted by the binding");
    }

    /// packet 004 blocker 3: detach must not return while a projection that was
    /// already copied out of the registry is still running — otherwise the
    /// `[this]` callable could outlive the object that owns it.
    void detach_waits_for_an_already_copied_projection()
    {
        auto adapter = std::make_shared<
            huayan::adapters::mqtt_bridge::HyMqttRuntimeAdapter>();
        adapter->setMockSelected(true);

        std::atomic<bool> sinkEntered{false};
        std::atomic<bool> releaseSink{false};
        std::atomic<bool> detachReturned{false};

        adapter->setActionOutcomeSink([&](const msg::ActionOutcome &) {
            sinkEntered.store(true);
            while (!releaseSink.load())
                std::this_thread::yield();
        });

        msg::ActionCommand command;
        command.actionId = "a1";
        command.actionType = "setpoint";

        // A transport thread delivers the completion and blocks inside it.
        std::thread deliverer([&adapter, &command] {
            adapter->submitActionTicket(command, msg::CommandMode::Mock);
        });
        for (int i = 0; i < 200 && !sinkEntered.load(); ++i)
            QTest::qWait(5);
        QVERIFY2(sinkEntered.load(), "the projection must be in flight");

        // Detaching must block on that in-flight projection.
        std::thread detacher([&adapter, &detachReturned] {
            adapter->detachSinks();
            detachReturned.store(true);
        });
        QTest::qWait(200);
        QVERIFY2(!detachReturned.load(),
                 "detach must not return while a copied projection is running");

        releaseSink.store(true);
        detacher.join();
        deliverer.join();
        QVERIFY2(detachReturned.load(), "detach must return once quiescent");

        // Only now may the owner be destroyed: no old projection can run again.
        adapter.reset();
        // R3 (#2719): the in-flight contract is already enforced above by
        // `detachReturned` (must stay false while a projection runs, become true
        // once quiescent) and by sinkInFlightForSeam()==0; the former
        // post-join `!joinable()` check was always-true (a joined thread is
        // unconditionally non-joinable) and has been removed.
    }

    /// #1187 packet 006: the snapshot and the in-flight registration must be ONE
    /// atomic step under the same registry lock that detach/null setters take,
    /// so a detach can never return inside that window while a selected
    /// callable is still able to run.  Driven through a deterministic hook
    /// instead of a timing assumption.
    void snapshot_and_admission_are_atomic_under_the_registry_lock()
    {
        auto adapter = std::make_shared<
            huayan::adapters::mqtt_bridge::HyMqttRuntimeAdapter>();
        adapter->setMockSelected(true);

        std::atomic<bool> admissionEntered{false};
        std::atomic<bool> releaseAdmission{false};
        std::atomic<bool> detachReturned{false};
        int tags = 0;

        adapter->setTagSink([&tags](const msg::TagUpdate &) { ++tags; });
        adapter->setAdmissionHookForSeam([&] {
            // Runs while the registry lock is held, immediately after the
            // projection was snapshotted and registered in flight.
            admissionEntered.store(true);
            while (!releaseAdmission.load())
                std::this_thread::yield();
        });

        std::thread deliverer([&adapter] {
            adapter->ingestWireMessageForSeam("huayan/v1/tags/a/b",
                                              "{\"value\":1}");
        });
        for (int i = 0; i < 200 && !admissionEntered.load(); ++i)
            QTest::qWait(5);
        QVERIFY2(admissionEntered.load(), "the admission window must be entered");

        // Inside the window the projection is ALREADY registered in flight:
        // "copied" and "counted" are the same atomic step.
        QVERIFY2(adapter->sinkInFlightForSeam() >= 1,
                 "snapshot and in-flight registration must be atomic");

        // A detach started inside that window cannot complete ...
        std::thread detacher([&adapter, &detachReturned] {
            adapter->detachSinks();
            detachReturned.store(true);
        });
        QTest::qWait(200);
        QVERIFY2(!detachReturned.load(),
                 "detach must not return while a selected projection is in flight");
        QCOMPARE(tags, 0);

        // ... and once released, the selected projection runs exactly once and
        // detach then completes.
        releaseAdmission.store(true);
        deliverer.join();
        detacher.join();
        QVERIFY2(detachReturned.load(), "detach must return once quiescent");
        QCOMPARE(tags, 1);
        QCOMPARE(adapter->sinkInFlightForSeam(), 0);

        // The same shared admission rule must hold for the source and state
        // projections (packet 006: "exercise the shared rule for tag/source/state").
        // Workers are declared OUTSIDE the loop so the post-loop assertion can
        // still observe their lifetime (#2719 / TD-16 假绿归零).
        std::thread t;
        std::thread d;
        for (int round = 0; round < 2; ++round) {
            const bool sourceRound = (round == 0);
            const auto trigger = [&adapter, sourceRound] {
                if (sourceRound)
                    adapter->ingestWireMessageForSeam("_sys/health/s1",
                                                      "{\"status\":\"ok\"}");
                else
                    adapter->disconnect();   // emits a state transition
            };
            if (sourceRound)
                adapter->setSourceSink([](const msg::SourceUpdate &) {});
            else
                adapter->setStateSink([](msg::ConnectionState) {});

            admissionEntered.store(false);
            releaseAdmission.store(false);
            detachReturned.store(false);

            t = std::thread(trigger);
            for (int i = 0; i < 200 && !admissionEntered.load(); ++i)
                QTest::qWait(5);
            QVERIFY2(admissionEntered.load(),
                     "every projection kind must admit atomically");
            QCOMPARE(adapter->sinkInFlightForSeam(), 1);

            d = std::thread([&adapter, &detachReturned] {
                adapter->detachSinks();
                detachReturned.store(true);
            });
            QTest::qWait(100);
            QVERIFY2(!detachReturned.load(),
                     "detach must block for every projection kind");
            releaseAdmission.store(true);
            t.join();
            d.join();
            QVERIFY(detachReturned.load());
            QCOMPARE(adapter->sinkInFlightForSeam(), 0);
        }

        adapter->setAdmissionHookForSeam(nullptr);
        adapter.reset();
        // R3 (#2719): the shared admission contract is already enforced above by
        // `detachReturned` (false while a projection is in flight, true once
        // quiescent) and sinkInFlightForSeam()==0 for every projection kind; the
        // former post-join `!joinable()` check was always-true and removed.
    }

    // ── R2-3/R2-5: wire semantics + correlation ─────────────────────────

    void wire_json_tag_payload_is_parsed_by_the_adapter()
    {
        // The wire JSON contract lives INSIDE the adapter boundary; the Runtime
        // only ever sees a structured TagUpdate (R2-5).
        const QString src = readSource(QStringLiteral(
            "src/adapters/mqtt-bridge/hy_mqtt_runtime_adapter.cpp"));
        QVERIFY2(src.contains(QStringLiteral("parseWireTag(payload)")),
                 "tag payload parsing must live in the adapter");
        QVERIFY2(src.contains(QStringLiteral("\"value\""))
                     && src.contains(QStringLiteral("\"quality\""))
                     && src.contains(QStringLiteral("\"timestamp\"")),
                 "the frozen {value,quality,timestamp} fields must be parsed");
        QVERIFY2(src.contains(QStringLiteral("\"v\""))
                     && src.contains(QStringLiteral("\"q\""))
                     && src.contains(QStringLiteral("\"ts\"")),
                 "the short aliases must be accepted");
    }

    void wire_adapter_preserves_quality_and_timestamp_fields()
    {
        const QString src = readSource(QStringLiteral(
            "src/adapters/mqtt-bridge/hy_mqtt_runtime_adapter.cpp"));
        // quality comes from the payload, not a constant.
        QVERIFY2(src.contains(QStringLiteral("update.quality = wire->quality")),
                 "quality must be taken from the wire payload");
        // timestamp falls back to now only when absent.
        QVERIFY2(src.contains(QStringLiteral("wire->timestamp != 0")),
                 "timestamp must be taken from the payload when present");
    }

    void wire_malformed_payload_must_not_become_zero_and_good()
    {
        // Structural proof against the frozen R2-5 defect: the adapter must not
        // use a bare strtod + hardcoded Good quality on a JSON payload.
        const QString src = readSource(QStringLiteral(
            "src/adapters/mqtt-bridge/hy_mqtt_runtime_adapter.cpp"));
        QVERIFY2(src.contains(QStringLiteral("parseWireTag")),
                 "the wire tag parser must exist");
        QVERIFY2(src.contains(QStringLiteral("TagQuality::Bad")),
                 "a malformed payload must fall back to Bad quality");
        QVERIFY2(!src.contains(
                     QStringLiteral("update.quality = 0;  // Good")),
                 "quality must not be hardcoded Good");
        QVERIFY2(!src.contains(
                     QStringLiteral("update.value = std::strtod(payload")),
                 "value must not be a bare strtod over the whole JSON payload");
    }

    void wire_source_health_is_honoured_not_flattened()
    {
        const QString src = readSource(QStringLiteral(
            "src/adapters/mqtt-bridge/hy_mqtt_runtime_adapter.cpp"));
        QVERIFY2(src.contains(QStringLiteral("parseWireSource")),
                 "the source health parser must exist");
        QVERIFY2(src.contains(QStringLiteral("ConnectionState::Unknown")),
                 "an absent health assertion must map to Unknown, not Connected");
        QVERIFY2(!src.contains(
                     QStringLiteral("update.type = \"mqtt\";\n        update.state = "
                                    "msg::ConnectionState::Connected;")),
                 "a discovered source must not be unconditionally Connected");
    }

    void correlation_foreign_result_cannot_complete_action()
    {
        auto port = std::make_shared<FakeMessagingPort>();
        port->connect("tcp://localhost:1883");
        huayan::control::DeviceActionExecutor ex;
        ex.setMessagingPort(port);

        const QString id = ex.executeAction(
            QStringLiteral("setpoint"), QStringLiteral("a"),
            QStringLiteral("b"), QStringLiteral("c"), 1.0);
        QVERIFY(ex.isActionPending(id));

        // A result whose correlation this adapter never issued must not finish
        // the action (R2-4).
        QSignalSpy completed(&ex, &huayan::control::DeviceActionExecutor::actionCompleted);
        port->completeForeign(id.toStdString());
        QCoreApplication::processEvents(); // drain the owner-thread handoff before rejecting
        QVERIFY(ex.isActionPending(id));
        QCOMPARE(completed.count(), 0);

        // The matching correlation does finish it.
        port->completeReal(id.toStdString(), true, "confirmed");
        QVERIFY(ex.isActionPending(id));
        QTRY_COMPARE(completed.count(), 1);
        QVERIFY(!ex.isActionPending(id));
        QCOMPARE(completed.first().at(0).toString(), id);
        QVERIFY(completed.first().at(1).toBool());
    }

    void correlation_acceptance_alone_does_not_complete_real_action()
    {
        auto port = std::make_shared<FakeMessagingPort>();
        port->connect("tcp://localhost:1883");
        huayan::control::DeviceActionExecutor ex;
        ex.setMessagingPort(port);

        const QString id = ex.executeAction(
            QStringLiteral("setpoint"), QStringLiteral("a"),
            QStringLiteral("b"), QStringLiteral("c"), 1.0);

        // Acceptance (sendMessage admission) must NOT be treated as completion.
        QVERIFY(!id.isEmpty());
        QVERIFY(ex.isActionPending(id));
        QVERIFY(port->submitted.size() == std::size_t(1));
        QVERIFY(!port->lastCorrelation.empty());
    }

    void correlation_adapter_issues_tickets_with_identity()
    {
        const QString hdr = readSource(QStringLiteral(
            "src/adapters/mqtt-bridge/hy_mqtt_runtime_adapter.h"));
        QVERIFY2(hdr.contains(QStringLiteral("submitActionTicket")),
                 "the ticket API must exist on the port");
        const QString src = readSource(QStringLiteral(
            "src/adapters/mqtt-bridge/hy_mqtt_runtime_adapter.cpp"));
        QVERIFY2(src.contains(QStringLiteral("nextCorrelationId")),
                 "the adapter must mint a correlation identity per submission");
        // #2751-b（D38）：成员前缀统一为 m_（本用例钉住的成员名同步更新）
        QVERIFY2(src.contains(QStringLiteral("m_issuedCorrelations")),
                 "completions must be checked against issued correlations");
    }

    void async_connect_options_wire_the_callbacks()
    {
        const QString src = readSource(QStringLiteral(
            "src/adapters/mqtt-bridge/hy_mqtt_runtime_adapter.cpp"));
        QVERIFY2(src.contains(QStringLiteral("opts.onSuccess = &onConnectSuccess")),
                 "connect options must wire the success callback");
        QVERIFY2(src.contains(QStringLiteral("opts.onFailure = &onConnectFailure")),
                 "connect options must wire the failure callback");
        QVERIFY2(src.contains(QStringLiteral("opts.onSuccess = &onSubscribeSuccess")),
                 "subscribe options must wire the per-topic result callbacks");
        QVERIFY2(src.contains(QStringLiteral("opts.onFailure = &onSubscribeFailure")),
                 "subscribe options must wire the failure callback");
    }

    // ── #1187 frozen requirement 6: explicit mock only ──────────────────

    void mock_default_construction_is_real_mode_and_fabricates_nothing()
    {
        // Default construction must NOT start mock data.
        huayan::dashboard::MqttDataBridge bridge(nullptr);
        QVERIFY2(!bridge.mockMode(),
                 "default construction must be real mode (mock is explicit only)");

        // No fabricated value/quality may exist before any real observation.
        QCOMPARE(bridge.tagValue(QStringLiteral("GasMonitoring/Sensors/CH4")), 0.0);
        QCOMPARE(bridge.tagQuality(QStringLiteral("GasMonitoring/Sensors/CH4")),
                 static_cast<int>(huayan::dashboard::TagQuality::Bad));

        // ... and no source may advertise success without a session.
        const QVariantList diags = bridge.diagnostics();
        for (const QVariant &entry : diags) {
            const int status = entry.toMap().value(QStringLiteral("status")).toInt();
            QVERIFY2(status
                         != static_cast<int>(huayan::dashboard::SourceStatus::Connected),
                     "no source may be reported Connected before a real session");
        }
    }

    void mock_explicit_selection_is_the_only_simulation_path()
    {
        auto port = std::make_shared<FakeMessagingPort>();
        huayan::dashboard::MqttDataBridge bridge(port);
        QVERIFY(!bridge.mockMode());

        bridge.setMockMode(true);   // explicit dev/test selection

        QVERIFY(bridge.mockMode());
        QCOMPARE(bridge.tagQuality(QStringLiteral("GasMonitoring/Sensors/CH4")),
                 static_cast<int>(huayan::dashboard::TagQuality::Good));
        // Selecting mock must not silently open a real session.
        QCOMPARE(port->connectCalls.size(), std::size_t(0));
    }

    /// NOTE: the name must not end with `_data` — QtTest treats such slots as
    /// data providers and never executes them as test cases.
    void mock_exit_drops_fabricated_values()
    {
        auto port = std::make_shared<FakeMessagingPort>();
        port->acceptConnect = false;   // no real session replaces the mock one
        huayan::dashboard::MqttDataBridge bridge(port);
        bridge.setMockMode(true);
        QCOMPARE(bridge.tagQuality(QStringLiteral("GasMonitoring/Sensors/CH4")),
                 static_cast<int>(huayan::dashboard::TagQuality::Good));

        bridge.setMockMode(false);

        // Fabricated values must not survive into the real session.
        QCOMPARE(bridge.tagQuality(QStringLiteral("GasMonitoring/Sensors/CH4")),
                 static_cast<int>(huayan::dashboard::TagQuality::Bad));
        for (const QVariant &entry : bridge.diagnostics()) {
            QVERIFY2(entry.toMap().value(QStringLiteral("status")).toInt()
                         != static_cast<int>(huayan::dashboard::SourceStatus::Connected),
                     "mock-connected rows must not survive leaving mock mode");
        }
    }

    void mock_timer_only_starts_on_explicit_selection()
    {
        const QString src = readSource(QStringLiteral(
            "apps/runtime/src/dashboard/MqttDataBridge.cpp"));
        const int ctorStart =
            src.indexOf(QStringLiteral("MqttDataBridge::MqttDataBridge("));
        QVERIFY(ctorStart >= 0);
        const int ctorEnd =
            src.indexOf(QStringLiteral("MqttDataBridge::~MqttDataBridge"), ctorStart);
        QVERIFY(ctorEnd > ctorStart);
        const QString ctor = src.mid(ctorStart, ctorEnd - ctorStart);
        QVERIFY2(!ctor.contains(QStringLiteral("mockTimer_->start()")),
                 "default construction must not start the mock timer");
        QVERIFY2(!ctor.contains(QStringLiteral("initMockTags()")),
                 "default construction must not seed fabricated mock data");
    }

    // ── #1187 frozen requirement 7: dependency/build fail-closed ────────

    void dependency_async_resolver_never_falls_back_to_sync()
    {
        const QString cmake =
            readSource(QStringLiteral("cmake/dependencies/PahoMqtt.cmake"));
        QVERIFY(!cmake.isEmpty());
        QVERIFY2(cmake.contains(QStringLiteral("paho-mqtt3a")),
                 "the async paho target must be resolved");
        QVERIFY2(!cmake.contains(QStringLiteral("set(${out_target} paho-mqtt3c")),
                 "the resolver must never return a synchronous paho-mqtt3c target");
        QVERIFY2(cmake.contains(QStringLiteral("FATAL_ERROR")),
                 "a missing async target must be a deterministic configuration error");
    }

    void mqtt_disabled_build_guards_the_protocol_include()
    {
        const QString src = readSource(QStringLiteral(
            "src/adapters/mqtt-bridge/hy_mqtt_runtime_adapter.cpp"));
        QVERIFY(!src.isEmpty());
        const int includeIdx = src.indexOf(QStringLiteral("<MQTTAsync.h>"));
        QVERIFY(includeIdx > 0);
        const QString before = src.left(includeIdx);
        QVERIFY2(before.contains(QStringLiteral("#if HUAYAN_MQTT_ADAPTER")),
                 "MQTTAsync.h must be guarded so an MQTT-disabled build compiles");
        QVERIFY2(before.contains(
                     QStringLiteral("#include \"hy_mqtt_runtime_adapter.h\"")),
                 "the guard must follow the adapter's own header include");
        // The whole protocol implementation must sit inside the guard, and a
        // fail-closed MQTT-disabled branch must exist (otherwise the TU cannot
        // compile without MQTTAsync.h).
        QVERIFY2(src.contains(QStringLiteral("#else  // !HUAYAN_MQTT_ADAPTER")),
                 "a fail-closed MQTT-disabled branch must be compiled instead");
        const int disabledIdx =
            src.indexOf(QStringLiteral("#else  // !HUAYAN_MQTT_ADAPTER"));
        const QString disabled = src.mid(disabledIdx);
        QVERIFY2(disabled.contains(QStringLiteral("return refused();")),
                 "the disabled branch must refuse commands, never simulate");
        QVERIFY2(disabled.contains(QStringLiteral("return false;")),
                 "the disabled branch must fail closed on connect");
    }

    // ── stale-checkout forward-port regression (R3 bootstrap) ───────────
    void thread_projection_is_marshalled_onto_the_bridge_thread()
    {
        auto fake = std::make_shared<FakeMessagingPort>();
        huayan::dashboard::MqttDataBridge bridge(fake);
        const QString path = QStringLiteral("GasMonitoring/Sensors/CH4");

        // A live session is the precondition for a real adapter projection.
        bridge.connectToBroker();
        QCoreApplication::processEvents();

        // Real current-state is handed to the canonical authority via tagUpdated;
        // the bridge's own mock cache must not hold real data (F2). Observe the
        // actual forward path rather than the mock cache.
        QSignalSpy spy(&bridge, &huayan::dashboard::MqttDataBridge::tagUpdated);

        // A transport thread delivers a projection.
        std::thread publisher([&fake] {
            fake->pushTag("GasMonitoring/Sensors/CH4", 42.0,
                          static_cast<int>(msg::TagQuality::Good));
        });
        publisher.join();

        // #1187 frozen requirement 7: it must NOT be applied directly from the
        // foreign thread ...
        QCOMPARE(spy.count(), 0);

        // ... it is applied once this object's thread runs its event loop.
        QCoreApplication::processEvents();
        QCOMPARE(spy.count(), 1);
        QCOMPARE(spy.at(0).at(0).toString(), path);
        QCOMPARE(spy.at(0).at(1).toDouble(), 42.0);
        QCOMPARE(spy.at(0).at(2).toInt(), static_cast<int>(msg::TagQuality::Good));
    }

    void shutdown_detaches_port_sinks_before_teardown()
    {
        auto fake = std::make_shared<FakeMessagingPort>();
        {
            huayan::dashboard::MqttDataBridge bridge(fake);
            QVERIFY(fake->hasTagSink());
            QVERIFY(fake->hasSourceSink());
            QVERIFY(fake->hasStateSink());
        }

        // #1187 frozen requirement 7: teardown detaches every projection ...
        QVERIFY2(!fake->hasTagSink(), "teardown must detach the tag projection");
        QVERIFY2(!fake->hasSourceSink(),
                 "teardown must detach the source projection");
        QVERIFY2(!fake->hasStateSink(),
                 "teardown must detach the state projection");

        // ... so a late transport callback reaches nobody (no crash, no state).
        fake->pushTag("GasMonitoring/Sensors/CH4", 7.0, 0);
        fake->pushSource("MQTT Broker", "mqtt");
    }

    void contract_runtime_owns_no_payload_serialization()
    {
        const QString executor = readSource(
            QStringLiteral("apps/runtime/src/control/ActionExecutor.cpp"));
        QVERIFY(!executor.isEmpty());
        const char *banned[] = {"payloadJson", "QJsonDocument", "QJsonObject",
                                "toJson"};
        for (const char *token : banned) {
            QVERIFY2(!executor.contains(QLatin1String(token)),
                     qPrintable(QStringLiteral(
                         "the Runtime must not serialize an action body (%1)")
                         .arg(QLatin1String(token))));
        }

        const QString port = readSource(QStringLiteral(
            "src/messaging/include/huayan/runtime/messaging/"
            "IRuntimeMessagingPort.h"));
        QVERIFY(!port.isEmpty());
        // The port must not DECLARE a pre-encoded body member.
        QVERIFY2(!port.contains(QLatin1String("payloadJson;")),
                 "the Runtime port must not carry a pre-encoded body");
        // It must carry the typed, controlled parameters instead.
        QVERIFY(port.contains(QLatin1String("rampTarget")));
        QVERIFY(port.contains(QLatin1String("pulseDurationMs")));

        const QString adapter = readSource(
            QStringLiteral("src/adapters/mqtt-bridge/hy_mqtt_runtime_adapter.cpp"));
        QVERIFY(!adapter.isEmpty());
        QVERIFY2(adapter.contains(QLatin1String("encodeActionBody")),
                 "the adapter boundary must own the outgoing body encoding");
    }

    // ── packet 007: consumer lifetime + thread affinity ─────────────────

    void consumer_destruction_unregisters_the_outcome_projection()
    {
        auto port = std::make_shared<FakeMessagingPort>();
        port->connect("tcp://localhost:1883");
        {
            huayan::control::DeviceActionExecutor executor;
            executor.setMessagingPort(port);
            QVERIFY(port->hasOutcomeSink());
            const QString id = executor.executeAction(
                QStringLiteral("setpoint"), QStringLiteral("a"),
                QStringLiteral("b"), QStringLiteral("c"), 1.0);
            QVERIFY(executor.isActionPending(id));
        }

        // Destruction must release the projection BEFORE member destruction ...
        QVERIFY2(!port->hasOutcomeSink(),
                 "destruction must unregister the outcome projection");
        QVERIFY(port->sinkDetachCount >= 1);

        // ... so a completion arriving afterwards reaches nobody at all.
        const int detachCountBefore = port->sinkDetachCount;
        msg::ActionOutcome late;
        late.actionId = "act_late";
        late.success = true;
        late.generation = port->sessionGeneration();
        port->deliverOutcome(late);   // no-op, never a dangling dereference
        // Real assertion (replaces a placeholder-true, #2719 / TD-16 假绿归零):
        // a late completion must reach NOBODY — it must not resurrect the
        // unregistered projection, nor trigger a second detach.
        QVERIFY2(!port->hasOutcomeSink(),
                 "a late completion must not resurrect the outcome projection");
        QCOMPARE(port->sinkDetachCount, detachCountBefore);
    }

    void port_replacement_detaches_the_old_port_first()
    {
        auto oldPort = std::make_shared<FakeMessagingPort>();
        auto newPort = std::make_shared<FakeMessagingPort>();
        oldPort->connect("tcp://localhost:1883");
        newPort->connect("tcp://localhost:1883");

        huayan::control::DeviceActionExecutor executor;
        executor.setMessagingPort(oldPort);
        const QString staleId = executor.executeAction(
            QStringLiteral("setpoint"), QStringLiteral("a"),
            QStringLiteral("b"), QStringLiteral("c"), 1.0);
        QVERIFY(executor.isActionPending(staleId));

        executor.setMessagingPort(newPort);   // replacement

        // The old port is detached before the new one is bound ...
        QVERIFY2(!oldPort->hasOutcomeSink(),
                 "replacement must detach the old port first");
        QVERIFY(oldPort->sinkDetachCount >= 1);
        QVERIFY(newPort->hasOutcomeSink());

        // ... so an old-port completion can no longer reach the executor.
        msg::ActionOutcome stale;
        stale.actionId = staleId.toStdString();
        stale.correlationId = oldPort->lastCorrelation;
        stale.success = true;
        stale.generation = oldPort->sessionGeneration();
        oldPort->deliverOutcome(stale);
        QCoreApplication::processEvents();
        QVERIFY(executor.isActionPending(staleId));

        // ... while a new-port completion still finishes the right action once.
        QSignalSpy completed(&executor,
                             &huayan::control::DeviceActionExecutor::actionCompleted);
        const QString id = executor.executeAction(
            QStringLiteral("setpoint"), QStringLiteral("a"),
            QStringLiteral("b"), QStringLiteral("c"), 2.0);
        QVERIFY(executor.isActionPending(id));

        msg::ActionOutcome ok;
        ok.actionId = id.toStdString();
        ok.correlationId = newPort->lastCorrelation;
        ok.success = true;
        ok.message = "confirmed";
        ok.generation = newPort->sessionGeneration();
        newPort->deliverOutcome(ok);
        QVERIFY(executor.isActionPending(id));
        QCOMPARE(completed.count(), 0);
        QTRY_COMPARE(completed.count(), 1);
        QVERIFY(!executor.isActionPending(id));
        QVERIFY(executor.isActionPending(staleId));
        QCOMPARE(completed.first().at(0).toString(), id);
        QVERIFY(completed.first().at(1).toBool());

        // Stale/foreign/duplicate outcomes still complete nothing.
        msg::ActionOutcome duplicate = ok;
        newPort->deliverOutcome(duplicate);
        QCoreApplication::processEvents();
        QCOMPARE(completed.count(), 1);
    }

    void worker_thread_completion_is_marshalled_to_the_owner_thread()
    {
        auto port = std::make_shared<FakeMessagingPort>();
        port->connect("tcp://localhost:1883");
        huayan::control::DeviceActionExecutor executor;
        executor.setMessagingPort(port);

        const QString id = executor.executeAction(
            QStringLiteral("setpoint"), QStringLiteral("a"),
            QStringLiteral("b"), QStringLiteral("c"), 1.0);
        QVERIFY(executor.isActionPending(id));

        msg::ActionOutcome outcome;
        outcome.actionId = id.toStdString();
        outcome.correlationId = port->lastCorrelation;
        outcome.success = true;
        outcome.message = "confirmed";
        outcome.generation = port->sessionGeneration();

        // A transport (worker) thread delivers the completion: the executor's
        // state must not be mutated off its own thread.
        std::thread worker([&port, &outcome] { port->deliverOutcome(outcome); });
        worker.join();
        QVERIFY2(executor.isActionPending(id),
                 "an off-thread completion must not mutate executor state");

        // The owner thread applies it (exactly once) when its event loop runs.
        QCoreApplication::processEvents();
        QVERIFY(!executor.isActionPending(id));
        QCoreApplication::processEvents();
        QVERIFY(!executor.isActionPending(id));
    }

    // ── packet 008: consumer binding epoch vs port replacement ──────────

    /// The packet's exact required shape: an old-port completion is admitted and
    /// QUEUED for the owner thread BEFORE the port is replaced, and the queue is
    /// processed only afterwards.  It must not complete the old pending action.
    void replacement_drops_an_already_queued_old_port_completion()
    {
        auto oldPort = std::make_shared<FakeMessagingPort>();
        auto newPort = std::make_shared<FakeMessagingPort>();
        oldPort->connect("tcp://localhost:1883");
        newPort->connect("tcp://localhost:1883");

        huayan::control::DeviceActionExecutor executor;
        executor.setMessagingPort(oldPort);
        const QString pendingId = executor.executeAction(
            QStringLiteral("setpoint"), QStringLiteral("a"),
            QStringLiteral("b"), QStringLiteral("c"), 1.0);
        QVERIFY(executor.isActionPending(pendingId));

        msg::ActionOutcome queued;
        queued.actionId = pendingId.toStdString();
        queued.correlationId = oldPort->lastCorrelation;
        queued.success = true;
        queued.message = "old-binding confirm";
        queued.generation = oldPort->sessionGeneration();

        // Admitted + queued on a transport thread; no owner event loop ran yet.
        std::thread worker([&oldPort, &queued] { oldPort->deliverOutcome(queued); });
        worker.join();
        QVERIFY2(executor.isActionPending(pendingId),
                 "nothing may be applied before the owner event loop runs");

        // Replace the port BEFORE processing the queue.
        executor.setMessagingPort(newPort);
        QVERIFY2(!oldPort->hasOutcomeSink(), "replacement detaches the old binding");

        QCoreApplication::processEvents();

        // The queued completion belonged to the superseded binding: dropped.
        QVERIFY2(executor.isActionPending(pendingId),
                 "a completion queued under the replaced binding must be dropped");
        QCOMPARE(executor.actionHistoryAsVariant().size(), 0);

        // The new binding still completes its own action exactly once ...
        QSignalSpy completed(&executor,
                             &huayan::control::DeviceActionExecutor::actionCompleted);
        const QString id = executor.executeAction(
            QStringLiteral("setpoint"), QStringLiteral("a"),
            QStringLiteral("b"), QStringLiteral("c"), 2.0);
        msg::ActionOutcome ok;
        ok.actionId = id.toStdString();
        ok.correlationId = newPort->lastCorrelation;
        ok.success = true;
        ok.message = "new-binding confirm";
        ok.generation = newPort->sessionGeneration();
        newPort->deliverOutcome(ok);
        QVERIFY(executor.isActionPending(id));
        QCOMPARE(completed.count(), 0);
        QTRY_COMPARE(completed.count(), 1);
        QVERIFY(!executor.isActionPending(id));
        QCOMPARE(completed.first().at(0).toString(), id);
        QVERIFY(completed.first().at(1).toBool());

        // ... while stale/foreign/duplicate outcomes stay rejected.
        newPort->deliverOutcome(ok);   // duplicate
        QCoreApplication::processEvents();
        QCOMPARE(completed.count(), 1);
        msg::ActionOutcome foreign;
        foreign.actionId = pendingId.toStdString();
        foreign.correlationId = "act-foreign";
        foreign.success = true;
        foreign.generation = newPort->sessionGeneration();
        newPort->deliverOutcome(foreign);
        QCoreApplication::processEvents();
        QCOMPARE(completed.count(), 1);
        QVERIFY(executor.isActionPending(pendingId));
    }

    /// Replacement must not return while an already-admitted old callback is
    /// still running: the fake's null setter is a quiescence barrier, so the
    /// epoch invalidation happens while that callback is in flight.
    void replacement_waits_for_an_already_admitted_old_callback()
    {
        auto oldPort = std::make_shared<FakeMessagingPort>();
        auto newPort = std::make_shared<FakeMessagingPort>();
        oldPort->connect("tcp://localhost:1883");
        newPort->connect("tcp://localhost:1883");

        auto executor = std::make_shared<huayan::control::DeviceActionExecutor>();
        executor->setMessagingPort(oldPort);
        const QString pendingId = executor->executeAction(
            QStringLiteral("setpoint"), QStringLiteral("a"),
            QStringLiteral("b"), QStringLiteral("c"), 1.0);
        QVERIFY(executor->isActionPending(pendingId));

        std::atomic<bool> sinkEntered{false};
        std::atomic<bool> releaseSink{false};
        oldPort->onSinkEntered = [&sinkEntered, &releaseSink] {
            sinkEntered.store(true);
            while (!releaseSink.load())
                std::this_thread::yield();
        };

        msg::ActionOutcome admitted;
        admitted.actionId = pendingId.toStdString();
        admitted.correlationId = oldPort->lastCorrelation;
        admitted.success = true;
        admitted.generation = oldPort->sessionGeneration();

        std::thread worker([&oldPort, &admitted] { oldPort->deliverOutcome(admitted); });
        for (int i = 0; i < 200 && !sinkEntered.load(); ++i)
            QTest::qWait(5);
        QVERIFY2(sinkEntered.load(), "the old callback must be admitted in flight");

        std::atomic<bool> replaced{false};
        std::thread replacer([&executor, &newPort, &replaced] {
            executor->setMessagingPort(newPort);
            replaced.store(true);
        });
        QTest::qWait(200);
        QVERIFY2(!replaced.load(),
                 "replacement must wait for an already-admitted old callback");

        releaseSink.store(true);
        worker.join();
        replacer.join();
        QVERIFY(replaced.load());
        QVERIFY(!oldPort->hasOutcomeSink());
        QVERIFY(newPort->hasOutcomeSink());

        QCoreApplication::processEvents();
        QVERIFY2(executor->isActionPending(pendingId),
                 "the admitted completion belongs to the replaced binding");
        QCOMPARE(executor->actionHistoryAsVariant().size(), 0);
        executor.reset();
    }

    /// Destruction before the owner event queue is processed must discard the
    /// already-queued completion (context-bound delivery) and never dereference
    /// the destroyed object.
    void destruction_drops_an_already_queued_completion()
    {
        auto port = std::make_shared<FakeMessagingPort>();
        port->connect("tcp://localhost:1883");

        auto executor = std::make_shared<huayan::control::DeviceActionExecutor>();
        executor->setMessagingPort(port);
        const QString id = executor->executeAction(
            QStringLiteral("setpoint"), QStringLiteral("a"),
            QStringLiteral("b"), QStringLiteral("c"), 1.0);
        QVERIFY(executor->isActionPending(id));

        msg::ActionOutcome queued;
        queued.actionId = id.toStdString();
        queued.correlationId = port->lastCorrelation;
        queued.success = true;
        queued.generation = port->sessionGeneration();

        std::thread worker([&port, &queued] { port->deliverOutcome(queued); });
        worker.join();

        executor.reset();               // destroy before the queue is processed
        QCoreApplication::processEvents();   // must be a no-op, not a UAF
        QVERIFY(!port->hasOutcomeSink());
        QVERIFY(port->sinkDetachCount >= 1);
    }

private:
    static QString readSource(const QString &relative)
    {
        QFile f(QStringLiteral(HUAYAN_SOURCE_ROOT) + QLatin1Char('/') + relative);
        if (!f.open(QIODevice::ReadOnly | QIODevice::Text))
            return QString();
        return QString::fromUtf8(f.readAll());
    }
};

QTEST_MAIN(MqttBoundaryTest)
#include "test_mqtt_boundary.moc"

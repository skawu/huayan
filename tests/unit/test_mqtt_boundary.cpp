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

#include <QFile>
#include <QSignalSpy>

#include <memory>
#include <string>
#include <vector>

#include "control/ActionExecutor.h"
#include "dashboard/MqttDataBridge.h"
#include "huayan/runtime/messaging/IRuntimeMessagingPort.h"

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

    bool isMockSelected() const override { return mockSelected; }
    std::int64_t sessionGeneration() const override { return generation_; }
    void setActionOutcomeSink(ActionOutcomeSink sink) override
    {
        outcomeSink_ = std::move(sink);
    }

    /// Deterministic completion for a real-mode submission.
    void completeReal(const std::string &actionId, bool success,
                      const std::string &message)
    {
        if (!outcomeSink_)
            return;
        msg::ActionOutcome o;
        o.actionId = actionId;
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
        o.success = true;
        o.message = "stale";
        o.generation = generation_ - 1;
        outcomeSink_(o);
    }

    // test drivers — a real adapter only projects while a session is live.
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

private:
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
            "src/adapters/mqtt-bridge/HyMqttRuntimeAdapter.cpp"));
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
        QCOMPARE(bridge.tagValue(QStringLiteral("area/device/tag")), 7.5);
        QCOMPARE(bridge.tagQuality(QStringLiteral("area/device/tag")), 0);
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
        huayan::control::ActionExecutor ex;
        QSignalSpy failed(&ex, &huayan::control::ActionExecutor::actionFailed);
        QSignalSpy completed(&ex,
                             &huayan::control::ActionExecutor::actionCompleted);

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
        huayan::control::ActionExecutor ex;
        ex.setMessagingPort(port);

        QSignalSpy failed(&ex, &huayan::control::ActionExecutor::actionFailed);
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
        huayan::control::ActionExecutor ex;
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
        huayan::control::ActionExecutor ex;
        ex.setMessagingPort(port);

        QSignalSpy completed(
            &ex, &huayan::control::ActionExecutor::actionCompleted);
        ex.executeAction(QStringLiteral("toggle"), QStringLiteral("a"),
                         QStringLiteral("b"), QStringLiteral("c"), 1.0);

        QCOMPARE(completed.count(), 1);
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
        huayan::control::ActionExecutor ex;
        ex.setMessagingPort(port);

        const QString id = ex.executeAction(
            QStringLiteral("setpoint"), QStringLiteral("a"),
            QStringLiteral("b"), QStringLiteral("c"), 2.0);
        QVERIFY(ex.isActionPending(id));

        port->completeReal(id.toStdString(), true, "confirmed");
        QVERIFY(!ex.isActionPending(id));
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

#include <QObject>
#include <QTest>

#include "mqtt/client/HyMqttClient.h"
#include "mqtt/client/HyMqttPahoClient.h"

// Test the MQTT client interface and Paho implementation contract.
// No real MQTT broker is started; we test error paths and state.

class TestMqttClient : public QObject
{
    Q_OBJECT

private slots:
    // ── Interface contract ─────────────────────────────────

    void initialState()
    {
        Huayan::Messaging::HyMqttPahoClient client;
        QVERIFY(!client.isConnected());
    }

    void setCallbacks()
    {
        Huayan::Messaging::HyMqttPahoClient client;
        int connectedCount = 0;
        int lostCount = 0;
        int msgCount = 0;

        client.setCallbacks(
            [&]() { ++connectedCount; },
            [&](const std::string&) { ++lostCount; },
            [&](const std::string&, const std::vector<uint8_t>&) { ++msgCount; }
        );

        // Callbacks should not have fired without any events
        QCOMPARE(connectedCount, 0);
        QCOMPARE(lostCount, 0);
        QCOMPARE(msgCount, 0);
    }

    void connectToInvalidBrokerThrows()
    {
        Huayan::Messaging::HyMqttPahoClient client;

        // Connecting to a non-existent broker should throw
        try {
            client.connect("tcp://192.0.2.1:1883", "test-client");
            QFAIL("Expected std::runtime_error");
        } catch (const std::runtime_error&) {
            // Expected
        }

        QVERIFY(!client.isConnected());
    }

    void disconnectWithoutConnectIsSafe()
    {
        Huayan::Messaging::HyMqttPahoClient client;
        // Should not crash or throw
        client.disconnect();
        QVERIFY(!client.isConnected());
    }

    void publishBeforeConnectThrows()
    {
        Huayan::Messaging::HyMqttPahoClient client;

        try {
            client.publish("test/topic", {});
            QFAIL("Expected std::runtime_error");
        } catch (const std::runtime_error&) {
            // Expected
        }
    }

    void subscribeBeforeConnectThrows()
    {
        Huayan::Messaging::HyMqttPahoClient client;

        try {
            client.subscribe("test/#",
                [](const std::string&, const std::vector<uint8_t>&) {});
            QFAIL("Expected std::runtime_error");
        } catch (const std::runtime_error&) {
            // Expected
        }
    }

    // ── QoS enum values ────────────────────────────────────

    void qosValues()
    {
        using Q = Huayan::Messaging::HyMqttQoS;
        QCOMPARE(static_cast<int>(Q::AtMostOnce), 0);
        QCOMPARE(static_cast<int>(Q::AtLeastOnce), 1);
        QCOMPARE(static_cast<int>(Q::ExactlyOnce), 2);
    }

    // ── Double disconnect safety ───────────────────────────

    void doubleDisconnectIsSafe()
    {
        Huayan::Messaging::HyMqttPahoClient client;
        client.disconnect();
        client.disconnect();
        QVERIFY(!client.isConnected());
    }
};

QTEST_MAIN(TestMqttClient)
#include "test_mqttclient.moc"

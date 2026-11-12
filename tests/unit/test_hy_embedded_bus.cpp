#include <QObject>
#include <QTest>

#include "messaging/bus/hy_embedded_bus.h"

#include <string>
#include <vector>

using namespace huayan::Messaging;

class CollectingListener : public HyBusListener {
public:
    std::vector<HyBusMessage> received;

    void onBusMessage(const HyBusMessage& message) override
    {
        received.push_back(message);
    }

    int count() const
    {
        return static_cast<int>(received.size());
    }
};

class TestHyEmbeddedBus : public QObject {
    Q_OBJECT

private slots:
    void exactTopicMatch();
    void singleLevelWildcardMatch();
    void multiLevelWildcardMatch();
    void unsubscribeStopsDelivery();
    void broadcastListenerStillReceivesAllMessages();
    void broadcastListenerIsNotDuplicatedWhenAlsoSubscribed();
};

void TestHyEmbeddedBus::exactTopicMatch()
{
    QVERIFY(TopicMatcher::matches("sensors/temperature", "sensors/temperature"));
    QVERIFY(!TopicMatcher::matches("sensors/temperature", "sensors/humidity"));
}

void TestHyEmbeddedBus::singleLevelWildcardMatch()
{
    QVERIFY(TopicMatcher::matches("sensors/+/temperature", "sensors/device1/temperature"));
    QVERIFY(TopicMatcher::matches("sensors/+/temperature", "sensors/device2/temperature"));
    QVERIFY(!TopicMatcher::matches("sensors/+/temperature", "sensors/device1/humidity"));
    QVERIFY(!TopicMatcher::matches("sensors/+/temperature", "sensors/device1/temperature/extra"));
}

void TestHyEmbeddedBus::multiLevelWildcardMatch()
{
    QVERIFY(TopicMatcher::matches("sensors/#", "sensors"));
    QVERIFY(TopicMatcher::matches("sensors/#", "sensors/device1/temperature"));
    QVERIFY(TopicMatcher::matches("#", "anything/at/all"));
    QVERIFY(!TopicMatcher::matches("sensors/#", "actuators/temperature"));
}

void TestHyEmbeddedBus::unsubscribeStopsDelivery()
{
    HyEmbeddedBus bus;
    CollectingListener listener;

    bus.subscribe("sensors/temperature", &listener);
    bus.unsubscribe("sensors/temperature", &listener);

    HyBusMessage message;
    message.topic = "sensors/temperature";
    bus.publish(message);

    QCOMPARE(listener.count(), 0);
}

void TestHyEmbeddedBus::broadcastListenerStillReceivesAllMessages()
{
    HyEmbeddedBus bus;
    CollectingListener listener;

    bus.addListener(&listener);

    HyBusMessage temperature;
    temperature.topic = "sensors/temperature";
    bus.publish(temperature);

    HyBusMessage humidity;
    humidity.topic = "sensors/humidity";
    bus.publish(humidity);

    QCOMPARE(listener.count(), 2);
}

void TestHyEmbeddedBus::broadcastListenerIsNotDuplicatedWhenAlsoSubscribed()
{
    HyEmbeddedBus bus;
    CollectingListener listener;

    bus.addListener(&listener);
    bus.subscribe("sensors/#", &listener);

    HyBusMessage message;
    message.topic = "sensors/temperature";
    bus.publish(message);

    QCOMPARE(listener.count(), 1);
}

QTEST_MAIN(TestHyEmbeddedBus)
#include "test_hy_embedded_bus.moc"

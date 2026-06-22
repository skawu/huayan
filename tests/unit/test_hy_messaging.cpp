#include <QObject>
#include <QTest>
#include <QSignalSpy>

#include "messaging/bus/HyEmbeddedBus.h"
#include "messaging/sparkplug/topic/SparkplugTopic.h"

#include <string>
#include <vector>

using namespace Huayan::Messaging;
using namespace Huayan::Messaging::Sparkplug;

// ── Test helper: Collecting listener ─────────────────────────────

class CollectingListener : public HyBusListener {
public:
    std::vector<HyBusMessage> received;

    void onBusMessage(const HyBusMessage& message) override
    {
        received.push_back(message);
    }

    void reset() { received.clear(); }
    int count() const { return static_cast<int>(received.size()); }
};

// ── Test: TopicMatcher ───────────────────────────────────────────

class TestTopicMatcher : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void testExactMatch();
    void testSingleLevelWildcard();
    void testMultiLevelWildcard();
    void testNoMatch();
    void testWildcardOnly();
    void testSplitLevels();
    void testMultiLevelInMiddle();
};

void TestTopicMatcher::initTestCase()
{
    // placeholder
}

void TestTopicMatcher::testExactMatch()
{
    QVERIFY(TopicMatcher::matches("sensors/temperature", "sensors/temperature"));
    QVERIFY(TopicMatcher::matches("a/b/c", "a/b/c"));
    QVERIFY(!TopicMatcher::matches("sensors/temperature", "sensors/humidity"));
}

void TestTopicMatcher::testSingleLevelWildcard()
{
    // + matches exactly one level
    QVERIFY(TopicMatcher::matches("sensors/+/temperature", "sensors/device1/temperature"));
    QVERIFY(TopicMatcher::matches("sensors/+/temperature", "sensors/device2/temperature"));
    QVERIFY(!TopicMatcher::matches("sensors/+/temperature", "sensors/device1/humidity"));
    QVERIFY(!TopicMatcher::matches("sensors/+/temperature", "sensors/device1/temperature/extra"));
}

void TestTopicMatcher::testMultiLevelWildcard()
{
    // # matches zero or more remaining levels
    QVERIFY(TopicMatcher::matches("sensors/#", "sensors/temperature"));
    QVERIFY(TopicMatcher::matches("sensors/#", "sensors/device1/temperature/celsius"));
    QVERIFY(TopicMatcher::matches("sensors/#", "sensors"));
    QVERIFY(!TopicMatcher::matches("sensors/#", "actuators/temperature"));
}

void TestTopicMatcher::testNoMatch()
{
    QVERIFY(!TopicMatcher::matches("a/b", "a/b/c"));
    QVERIFY(!TopicMatcher::matches("a/b/c", "a/b"));
    QVERIFY(!TopicMatcher::matches("a/+", "a/b/c"));
}

void TestTopicMatcher::testWildcardOnly()
{
    QVERIFY(TopicMatcher::matches("#", "anything/at/all"));
    QVERIFY(TopicMatcher::matches("#", "just_one"));
    QVERIFY(TopicMatcher::matches("#", ""));
}

void TestTopicMatcher::testSplitLevels()
{
    auto levels = TopicMatcher::splitLevels("a/b/c");
    QCOMPARE(levels.size(), 3u);
    QCOMPARE(levels[0], "a");
    QCOMPARE(levels[1], "b");
    QCOMPARE(levels[2], "c");

    levels = TopicMatcher::splitLevels("single");
    QCOMPARE(levels.size(), 1u);
    QCOMPARE(levels[0], "single");
}

void TestTopicMatcher::testMultiLevelInMiddle()
{
    // # only valid at end - middle # won't match remaining levels
    // Our implementation considers # in non-final position as matching
    // ALL remaining topic levels (standard MQTT semantics wouldn't allow
    // # in the middle, but our matcher handles it gracefully)
    QVERIFY(TopicMatcher::matches("a/#/c", "a/x/c"));
    QVERIFY(TopicMatcher::matches("a/#/c", "a/x/y/c"));
}

// ── Test: HyEmbeddedBus topic pub/sub ────────────────────────────

class TestHyEmbeddedBus : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void testBroadcastListenerStillGetsAll();
    void testSubscribeExactTopic();
    void testSubscribeWildcard();
    void testUnsubscribe();
    void testMixedBroadcastAndSubscribe();
    void testMultipleSubscribersDifferentPatterns();
    void testPublishEmptyTopic();
    void testNullListenerIgnored();
};

void TestHyEmbeddedBus::init()
{
    // No shared state needed — each test creates its own bus
}

void TestHyEmbeddedBus::testBroadcastListenerStillGetsAll()
{
    HyEmbeddedBus bus;
    CollectingListener listener;

    bus.addListener(&listener);

    HyBusMessage msg1;
    msg1.topic = "sensors/temperature";
    bus.publish(msg1);

    HyBusMessage msg2;
    msg2.topic = "sensors/humidity";
    bus.publish(msg2);

    QCOMPARE(listener.count(), 2);
}

void TestHyEmbeddedBus::testSubscribeExactTopic()
{
    HyEmbeddedBus bus;
    CollectingListener listener;

    bus.subscribe("sensors/temperature", &listener);

    HyBusMessage msg1;
    msg1.topic = "sensors/temperature";
    bus.publish(msg1);

    HyBusMessage msg2;
    msg2.topic = "sensors/humidity";
    bus.publish(msg2);

    QCOMPARE(listener.count(), 1);
}

void TestHyEmbeddedBus::testSubscribeWildcard()
{
    HyEmbeddedBus bus;
    CollectingListener listener;

    bus.subscribe("sensors/+/temperature", &listener);

    HyBusMessage msg1;
    msg1.topic = "sensors/device1/temperature";
    bus.publish(msg1);

    HyBusMessage msg2;
    msg2.topic = "sensors/device2/temperature";
    bus.publish(msg2);

    HyBusMessage msg3;
    msg3.topic = "sensors/device1/humidity";
    bus.publish(msg3);

    QCOMPARE(listener.count(), 2);
}

void TestHyEmbeddedBus::testUnsubscribe()
{
    HyEmbeddedBus bus;
    CollectingListener listener;

    bus.subscribe("sensors/temperature", &listener);
    bus.unsubscribe("sensors/temperature", &listener);

    HyBusMessage msg;
    msg.topic = "sensors/temperature";
    bus.publish(msg);

    QCOMPARE(listener.count(), 0);
}

void TestHyEmbeddedBus::testMixedBroadcastAndSubscribe()
{
    HyEmbeddedBus bus;
    CollectingListener broadcastListener;
    CollectingListener subscriberListener;

    // broadcast listener gets all
    bus.addListener(&broadcastListener);
    // subscriber gets only matching
    bus.subscribe("sensors/temperature", &subscriberListener);

    HyBusMessage msg1;
    msg1.topic = "sensors/temperature";
    bus.publish(msg1);

    HyBusMessage msg2;
    msg2.topic = "sensors/humidity";
    bus.publish(msg2);

    // Broadcast listener got both
    QCOMPARE(broadcastListener.count(), 2);
    // Subscriber got only matching
    QCOMPARE(subscriberListener.count(), 1);
}

void TestHyEmbeddedBus::testMultipleSubscribersDifferentPatterns()
{
    HyEmbeddedBus bus;
    CollectingListener tempSub;
    CollectingListener allSub;

    bus.subscribe("sensors/temperature", &tempSub);
    bus.subscribe("sensors/#", &allSub);

    HyBusMessage msg1;
    msg1.topic = "sensors/temperature";
    bus.publish(msg1);

    HyBusMessage msg2;
    msg2.topic = "sensors/humidity";
    bus.publish(msg2);

    // tempSub only got temperature
    QCOMPARE(tempSub.count(), 1);
    // allSub got both (but temperature came via broadcast path too? No,
    // tempSub != allSub so dedup doesn't apply)
    QCOMPARE(allSub.count(), 2);
}

void TestHyEmbeddedBus::testPublishEmptyTopic()
{
    HyEmbeddedBus bus;
    CollectingListener listener;

    bus.subscribe("", &listener);

    HyBusMessage msg;
    msg.topic = "";
    bus.publish(msg);

    QCOMPARE(listener.count(), 1);
}

void TestHyEmbeddedBus::testNullListenerIgnored()
{
    HyEmbeddedBus bus;
    CollectingListener realListener;

    bus.addListener(nullptr);
    bus.subscribe("test", nullptr);
    bus.subscribe("test", &realListener);

    HyBusMessage msg;
    msg.topic = "test";
    bus.publish(msg);

    QCOMPARE(realListener.count(), 1);
}

// ── Test: SparkplugTopic ─────────────────────────────────────────

class TestSparkplugTopic : public QObject
{
    Q_OBJECT

private slots:
    void testParseNBIRTH();
    void testParseDDATAWithMetric();
    void testParseDBIRTH();
    void testParseDDEATH();
    void testParseNDEATH();
    void testInvalidNamespace();
    void testTooFewSegments();
    void testMetricOnNonDataMessage();
    void testRoundTrip();
    void testStateMessage();
    void testCmdMessage();
    void testEdgeCaseEmptySegments();
};

void TestSparkplugTopic::testParseNBIRTH()
{
    SparkplugTopic topic("spBv1.0/MyGroup/MyEdge/MyDevice/NBIRTH");
    QVERIFY(topic.isValid());
    QCOMPARE(topic.topicNamespace(), "spBv1.0");
    QCOMPARE(topic.groupId(), "MyGroup");
    QCOMPARE(topic.edgeId(), "MyEdge");
    QCOMPARE(topic.deviceId(), "MyDevice");
    QCOMPARE(topic.messageType(), SparkplugMessageType::NBIRTH);
    QCOMPARE(topic.messageTypeStr(), "NBIRTH");
    QVERIFY(!topic.hasMetricName());
}

void TestSparkplugTopic::testParseDDATAWithMetric()
{
    SparkplugTopic topic("spBv1.0/MyGroup/MyEdge/MyDevice/DDATA/Temperature");
    QVERIFY(topic.isValid());
    QCOMPARE(topic.messageType(), SparkplugMessageType::DDATA);
    QVERIFY(topic.hasMetricName());
    QCOMPARE(topic.metricName(), "Temperature");
}

void TestSparkplugTopic::testParseDBIRTH()
{
    SparkplugTopic topic("spBv1.0/MyGroup/MyEdge/MyDevice/DBIRTH");
    QVERIFY(topic.isValid());
    QCOMPARE(topic.messageType(), SparkplugMessageType::DBIRTH);
}

void TestSparkplugTopic::testParseDDEATH()
{
    SparkplugTopic topic("spBv1.0/MyGroup/MyEdge/MyDevice/DDEATH");
    QVERIFY(topic.isValid());
    QCOMPARE(topic.messageType(), SparkplugMessageType::DDEATH);
}

void TestSparkplugTopic::testParseNDEATH()
{
    SparkplugTopic topic("spBv1.0/MyGroup/MyEdge/MyDevice/NDEATH");
    QVERIFY(topic.isValid());
    QCOMPARE(topic.messageType(), SparkplugMessageType::NDEATH);
}

void TestSparkplugTopic::testInvalidNamespace()
{
    QVERIFY_EXCEPTION_THROWN(
        SparkplugTopic("spBv2.0/Group/Edge/Device/NBIRTH"),
        std::invalid_argument);
}

void TestSparkplugTopic::testTooFewSegments()
{
    QVERIFY_EXCEPTION_THROWN(
        SparkplugTopic("spBv1.0/Group/Edge"),
        std::invalid_argument);
}

void TestSparkplugTopic::testMetricOnNonDataMessage()
{
    QVERIFY_EXCEPTION_THROWN(
        SparkplugTopic("spBv1.0/Group/Edge/Device/NBIRTH/MetricName"),
        std::invalid_argument);
}

void TestSparkplugTopic::testRoundTrip()
{
    SparkplugTopic topic("spBv1.0/MyGroup/MyEdge/MyDevice/DDATA");
    QCOMPARE(topic.toTopicString(), "spBv1.0/MyGroup/MyEdge/MyDevice/DDATA");
}

void TestSparkplugTopic::testStateMessage()
{
    SparkplugTopic topic("spBv1.0/MyGroup/MyEdge/MyDevice/STATE");
    QVERIFY(topic.isValid());
    QCOMPARE(topic.messageType(), SparkplugMessageType::STATE);
}

void TestSparkplugTopic::testCmdMessage()
{
    SparkplugTopic topic("spBv1.0/MyGroup/MyEdge/MyDevice/CMD/reboot");
    QVERIFY(topic.isValid());
    QCOMPARE(topic.messageType(), SparkplugMessageType::CMD);
    QVERIFY(topic.hasMetricName());
    QCOMPARE(topic.metricName(), "reboot");
}

void TestSparkplugTopic::testEdgeCaseEmptySegments()
{
    // Empty groupId
    SparkplugTopic topic("spBv1.0//MyEdge/MyDevice/DDATA");
    QVERIFY(topic.isValid());
    QCOMPARE(topic.groupId(), "");
}

// ── Main ─────────────────────────────────────────────────────────

int main(int argc, char *argv[])
{
    int status = 0;
    {
        TestTopicMatcher tc;
        status |= QTest::qExec(&tc, argc, argv);
    }
    {
        TestHyEmbeddedBus tc;
        status |= QTest::qExec(&tc, argc, argv);
    }
    {
        TestSparkplugTopic tc;
        status |= QTest::qExec(&tc, argc, argv);
    }
    return status;
}

#include "test_hy_messaging.moc"

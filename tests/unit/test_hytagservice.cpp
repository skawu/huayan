#include <QTest>
#include <QObject>

#include "tags/HyTagService.h"
#include "tags/HyTagValue.h"
#include "messaging/bus/HyEmbeddedBus.h"

#include <chrono>
#include <set>
#include <string>
#include <vector>

using namespace Huayan::Tags;
using namespace Huayan::Messaging;
using namespace Huayan::Core;

// ── Test listener that records invocations ─────────────────────

class TestTagListener : public HyTagValueListener {
public:
    struct Call {
        std::string tagId;
        HyValue value;
        std::chrono::system_clock::time_point timestamp;
    };

    void onTagValueChanged(const std::string& tagId, const HyValue& value,
                           std::chrono::system_clock::time_point timestamp) override
    {
        calls.push_back({tagId, value, timestamp});
    }

    std::vector<Call> calls;
};

// Bus listener that records messages published to the embedded bus.
class TestBusListener : public HyBusListener {
public:
    struct Call {
        std::string topic;
        HyBusMessage message;
    };

    void onBusMessage(const HyBusMessage& message) override
    {
        calls.push_back({message.topic, message});
    }

    std::vector<Call> calls;
};

// ── Test class ────────────────────────────────────────────────

class TestHyTagService : public QObject
{
    Q_OBJECT

private slots:
    // ── register / unregister / hasTag ─────────────────────

    void registerTagStoresMetadata()
    {
        HyTagService svc;
        QVERIFY(svc.registerTag("sensor.temp.001", "Double", "°C", "Temperature sensor 1"));
        QVERIFY(svc.hasTag("sensor.temp.001"));

        TagInfo info = svc.tagInfo("sensor.temp.001");
        QCOMPARE(QString::fromStdString(info.id), QStringLiteral("sensor.temp.001"));
        QCOMPARE(QString::fromStdString(info.type), QStringLiteral("Double"));
        QCOMPARE(QString::fromStdString(info.unit), QStringLiteral("°C"));
        QCOMPARE(QString::fromStdString(info.description), QStringLiteral("Temperature sensor 1"));
    }

    void registerDuplicateReturnsFalse()
    {
        HyTagService svc;
        QVERIFY(svc.registerTag("dup.tag", "Int", "", ""));
        QVERIFY(!svc.registerTag("dup.tag", "Double", "", ""));
    }

    void unregisterRemovesTag()
    {
        HyTagService svc;
        QVERIFY(svc.registerTag("remove.me", "String", "", ""));
        QVERIFY(svc.hasTag("remove.me"));
        QVERIFY(svc.unregisterTag("remove.me"));
        QVERIFY(!svc.hasTag("remove.me"));
    }

    void unregisterNonexistentReturnsFalse()
    {
        HyTagService svc;
        QVERIFY(!svc.unregisterTag("nope"));
    }

    // ── listTags / findTags ────────────────────────────────

    void listTagsReturnsAll()
    {
        HyTagService svc;
        svc.registerTag("a", "Double", "", "");
        svc.registerTag("b", "Int", "", "");
        svc.registerTag("c", "Bool", "", "");

        std::vector<std::string> tags = svc.listTags();
        QCOMPARE(tags.size(), size_t(3));

        std::set<std::string> tagSet(tags.begin(), tags.end());
        QVERIFY(tagSet.contains("a"));
        QVERIFY(tagSet.contains("b"));
        QVERIFY(tagSet.contains("c"));
    }

    void listTagsEmptyWhenNoneRegistered()
    {
        HyTagService svc;
        QVERIFY(svc.listTags().empty());
    }

    void findTagsWithExactMatch()
    {
        HyTagService svc;
        svc.registerTag("sensor.temp.001", "Double", "", "");
        svc.registerTag("sensor.temp.002", "Double", "", "");
        svc.registerTag("sensor.pressure.001", "Double", "", "");

        std::vector<std::string> found = svc.findTags("sensor.temp.001");
        QCOMPARE(found.size(), size_t(1));
        QCOMPARE(QString::fromStdString(found[0]), QStringLiteral("sensor.temp.001"));
    }

    void findTagsWithWildcardStar()
    {
        HyTagService svc;
        svc.registerTag("sensor.temp.001", "Double", "", "");
        svc.registerTag("sensor.temp.002", "Double", "", "");
        svc.registerTag("sensor.pressure.001", "Double", "", "");

        std::vector<std::string> found = svc.findTags("sensor.temp.*");
        QCOMPARE(found.size(), size_t(2));

        std::set<std::string> foundSet(found.begin(), found.end());
        QVERIFY(foundSet.contains("sensor.temp.001"));
        QVERIFY(foundSet.contains("sensor.temp.002"));
    }

    void findTagsWithWildcardQuestion()
    {
        HyTagService svc;
        svc.registerTag("tag-1", "Double", "", "");
        svc.registerTag("tag-2", "Double", "", "");
        svc.registerTag("tag-A", "Double", "", "");

        std::vector<std::string> found = svc.findTags("tag-?");
        QCOMPARE(found.size(), size_t(3));
    }

    void findTagsNoMatch()
    {
        HyTagService svc;
        svc.registerTag("alpha", "Double", "", "");

        std::vector<std::string> found = svc.findTags("beta");
        QVERIFY(found.empty());
    }

    // ── updateTagValue + listener notification ─────────────

    void updateTagValueNotifiesListeners()
    {
        HyTagService svc;
        TestTagListener listener;
        svc.addListener(&listener);
        svc.registerTag("test.tag", "Double", "unit", "desc");

        auto now = std::chrono::system_clock::now();
        svc.updateTagValue("test.tag", 30.5, now);

        // Check value updated.
        HyValue val = svc.value("test.tag");
        QVERIFY(std::holds_alternative<double>(val));
        QCOMPARE(std::get<double>(val), 30.5);

        // Check listener called.
        QCOMPARE(listener.calls.size(), size_t(1));
        QCOMPARE(QString::fromStdString(listener.calls[0].tagId), QStringLiteral("test.tag"));
        QVERIFY(std::holds_alternative<double>(listener.calls[0].value));
        QCOMPARE(std::get<double>(listener.calls[0].value), 30.5);
    }

    void updateTagValueWithIntValue()
    {
        HyTagService svc;
        svc.registerTag("int.tag", "Int", "", "");

        auto now = std::chrono::system_clock::now();
        svc.updateTagValue("int.tag", std::int64_t(42), now);

        HyValue val = svc.value("int.tag");
        QVERIFY(std::holds_alternative<std::int64_t>(val));
        QCOMPARE(std::get<std::int64_t>(val), 42);
    }

    void updateTagValueWithBoolValue()
    {
        HyTagService svc;
        svc.registerTag("bool.tag", "Bool", "", "");

        auto now = std::chrono::system_clock::now();
        svc.updateTagValue("bool.tag", true, now);

        HyValue val = svc.value("bool.tag");
        QVERIFY(std::holds_alternative<bool>(val));
        QCOMPARE(std::get<bool>(val), true);
    }

    void updateTagValueWithStringValue()
    {
        HyTagService svc;
        svc.registerTag("str.tag", "String", "", "");

        auto now = std::chrono::system_clock::now();
        svc.updateTagValue("str.tag", std::string("hello"), now);

        HyValue val = svc.value("str.tag");
        QVERIFY(std::holds_alternative<std::string>(val));
        QCOMPARE(QString::fromStdString(std::get<std::string>(val)), QStringLiteral("hello"));
    }

    void multipleListenersAllNotified()
    {
        HyTagService svc;
        TestTagListener l1, l2;
        svc.addListener(&l1);
        svc.addListener(&l2);
        svc.registerTag("multi", "Double", "", "");

        auto now = std::chrono::system_clock::now();
        svc.updateTagValue("multi", 1.0, now);

        QCOMPARE(l1.calls.size(), size_t(1));
        QCOMPARE(l2.calls.size(), size_t(1));
    }

    void updateTagValueOnlyNotifiesForExistingTag()
    {
        HyTagService svc;
        TestTagListener listener;
        svc.addListener(&listener);
        // Don't register any tag.
        auto now = std::chrono::system_clock::now();
        svc.updateTagValue("nonexistent", 1.0, now);

        // No listener calls and no crash.
        QVERIFY(listener.calls.empty());
    }

    // ── Bus message → tag update ────────────────────────────

    void busMessageTriggersTagUpdate()
    {
        HyTagService svc;
        TestTagListener listener;
        svc.addListener(&listener);
        svc.registerTag("bus.tag", "Double", "", "");

        HyBusMessage msg;
        msg.topic = "tags/bus.tag";
        msg.payload["tagId"] = std::string("bus.tag");
        msg.payload["value"] = 25.0;
        msg.payload["quality"] = std::string("Good");
        msg.timestamp = std::chrono::system_clock::now();

        svc.onBusMessage(msg);

        // Check value updated.
        HyValue val = svc.value("bus.tag");
        QVERIFY(std::holds_alternative<double>(val));
        QCOMPARE(std::get<double>(val), 25.0);

        // Check listener notified.
        QCOMPARE(listener.calls.size(), size_t(1));
        QCOMPARE(QString::fromStdString(listener.calls[0].tagId), QStringLiteral("bus.tag"));
    }

    void busMessageWithTopicBasedTagId()
    {
        HyTagService svc;
        svc.registerTag("topic.tag", "Double", "", "");

        HyBusMessage msg;
        msg.topic = "tags/topic.tag";
        msg.payload["value"] = 99.9;
        msg.timestamp = std::chrono::system_clock::now();

        svc.onBusMessage(msg);

        HyValue val = svc.value("topic.tag");
        QVERIFY(std::holds_alternative<double>(val));
        QCOMPARE(std::get<double>(val), 99.9);
    }

    void busMessageWithStringPayloadValue()
    {
        HyTagService svc;
        svc.registerTag("strval.tag", "Double", "", "");

        HyBusMessage msg;
        msg.topic = "tags/strval.tag";
        // Store value as part of a string-type payload entry.
        msg.payload["value"] = std::string("37.5");
        msg.timestamp = std::chrono::system_clock::now();

        svc.onBusMessage(msg);

        HyValue val = svc.value("strval.tag");
        QVERIFY(std::holds_alternative<std::string>(val));
        QCOMPARE(QString::fromStdString(std::get<std::string>(val)), QStringLiteral("37.5"));
    }

    void busMessageNoValueDoesNotUpdate()
    {
        HyTagService svc;
        svc.registerTag("empty.update", "Double", "", "");

        HyBusMessage msg;
        msg.topic = "tags/empty.update";
        msg.timestamp = std::chrono::system_clock::now();

        svc.onBusMessage(msg);

        // Value should still be monostate (default).
        HyValue val = svc.value("empty.update");
        QVERIFY(std::holds_alternative<std::monostate>(val));
    }

    // ── Embedded bus integration (setBus / publish) ─────────

    void updateTagValuePublishesToBus()
    {
        HyEmbeddedBus bus;
        HyTagService svc;
        svc.setBus(&bus);
        svc.registerTag("pub.tag", "Double", "", "");
        bus.addListener(&svc); // Service listens on bus.

        // Also add a bus listener to capture the published message.
        TestBusListener busListener;
        bus.addListener(&busListener);

        auto now = std::chrono::system_clock::now();
        svc.updateTagValue("pub.tag", 55.5, now);

        // The bus listener should have received the published message.
        QCOMPARE(busListener.calls.size(), size_t(1));
        QCOMPARE(QString::fromStdString(busListener.calls[0].topic), QStringLiteral("tags/pub.tag"));

        // The service itself should also have been called via bus round-trip.
        // (svc is a bus listener, so it re-processes its own publish)
        QCOMPARE(svc.value("pub.tag"), HyValue(55.5));
    }
};

QTEST_MAIN(TestHyTagService)
#include "test_hytagservice.moc"

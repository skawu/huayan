/// HyEmbeddedBus 行为与并发安全测试（Issue #1188）。
///
/// 线程安全用例覆盖：
/// - publish 与 subscribe 并发；
/// - publish 与 unsubscribe 并发；
/// - listener 回调内部再次 publish / unsubscribe（回调重入不得死锁）；
/// - 多线程压力下无崩溃、无死锁、无重复投递。

#include <QObject>
#include <QTest>

#include "messaging/bus/HyEmbeddedBus.h"

#include <atomic>
#include <chrono>
#include <string>
#include <thread>
#include <vector>

using namespace Huayan::Messaging;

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

/// 并发场景下只做原子计数，避免 listener 自身成为数据竞争源。
class CountingListener : public HyBusListener {
public:
    std::atomic<int> calls{0};

    void onBusMessage(const HyBusMessage&) override
    {
        calls.fetch_add(1, std::memory_order_relaxed);
    }
};

/// 回调内部再次调用 publish 的 listener（验证回调期间不持锁）。
class ReentrantPublishListener : public HyBusListener {
public:
    HyEmbeddedBus* bus = nullptr;
    std::atomic<int> calls{0};
    std::atomic<int> republished{0};

    void onBusMessage(const HyBusMessage& message) override
    {
        calls.fetch_add(1, std::memory_order_relaxed);
        if (bus == nullptr || message.topic == "echo/done") {
            return;
        }
        HyBusMessage echo;
        echo.topic = "echo/done";
        republished.fetch_add(1, std::memory_order_relaxed);
        bus->publish(echo); // 重入 publish：绝不能自死锁
    }
};

/// 回调内部取消自身订阅的 listener（验证遍历快照 + 注册表可安全修改）。
class SelfUnsubscribingListener : public HyBusListener {
public:
    HyEmbeddedBus* bus = nullptr;
    std::string pattern;
    std::atomic<int> calls{0};

    void onBusMessage(const HyBusMessage&) override
    {
        calls.fetch_add(1, std::memory_order_relaxed);
        if (bus != nullptr) {
            bus->unsubscribe(pattern, this); // 回调内修改注册表：不得死锁
        }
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

    // ── Issue #1188：注册语义 ─────────────────────────────────
    void duplicateBroadcastRegistrationIsIdempotent();
    void duplicateSubscriptionIsIdempotent();
    void removeListenerStopsDelivery();
    void unsubscribeUnknownPatternIsNoop();
    void multiplePatternsDeliverOnlyOnce();

    // ── Issue #1188：回调重入 ─────────────────────────────────
    void listenerMayPublishInsideCallback();
    void listenerMayUnsubscribeInsideCallback();

    // ── Issue #1188：并发 ────────────────────────────────────
    void concurrentPublishAndSubscribe();
    void concurrentPublishAndUnsubscribe();
    void multiThreadedStressHasNoCrashOrDeadlock();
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

// ══════════════════════════════════════════════════════════════
// Issue #1188：注册语义
// ══════════════════════════════════════════════════════════════

void TestHyEmbeddedBus::duplicateBroadcastRegistrationIsIdempotent()
{
    HyEmbeddedBus bus;
    CollectingListener listener;

    bus.addListener(&listener);
    bus.addListener(&listener);
    bus.addListener(&listener);
    QCOMPARE(bus.listenerCount(), std::size_t(1));

    HyBusMessage message;
    message.topic = "sensors/temperature";
    bus.publish(message);

    QCOMPARE(listener.count(), 1);
}

void TestHyEmbeddedBus::duplicateSubscriptionIsIdempotent()
{
    HyEmbeddedBus bus;
    CollectingListener listener;

    bus.subscribe("sensors/#", &listener);
    bus.subscribe("sensors/#", &listener);
    QCOMPARE(bus.subscriptionCount(), std::size_t(1));

    HyBusMessage message;
    message.topic = "sensors/temperature";
    bus.publish(message);

    QCOMPARE(listener.count(), 1);
}

void TestHyEmbeddedBus::removeListenerStopsDelivery()
{
    HyEmbeddedBus bus;
    CollectingListener listener;

    bus.addListener(&listener);
    bus.removeListener(&listener);
    QCOMPARE(bus.listenerCount(), std::size_t(0));

    HyBusMessage message;
    message.topic = "sensors/temperature";
    bus.publish(message);

    QCOMPARE(listener.count(), 0);
}

void TestHyEmbeddedBus::unsubscribeUnknownPatternIsNoop()
{
    HyEmbeddedBus bus;
    CollectingListener listener;

    bus.subscribe("sensors/#", &listener);
    bus.unsubscribe("actuators/#", &listener);
    bus.unsubscribe("sensors/#", nullptr);
    QCOMPARE(bus.subscriptionCount(), std::size_t(1));

    HyBusMessage message;
    message.topic = "sensors/temperature";
    bus.publish(message);

    QCOMPARE(listener.count(), 1);
}

void TestHyEmbeddedBus::multiplePatternsDeliverOnlyOnce()
{
    HyEmbeddedBus bus;
    CollectingListener listener;

    bus.subscribe("sensors/#", &listener);
    bus.subscribe("sensors/+/value", &listener);
    QCOMPARE(bus.subscriptionCount(), std::size_t(2));

    HyBusMessage message;
    message.topic = "sensors/device1/value";
    bus.publish(message);

    QCOMPARE(listener.count(), 1);
}

// ══════════════════════════════════════════════════════════════
// Issue #1188：回调重入
// ══════════════════════════════════════════════════════════════

void TestHyEmbeddedBus::listenerMayPublishInsideCallback()
{
    HyEmbeddedBus bus;
    ReentrantPublishListener listener;
    listener.bus = &bus;

    bus.addListener(&listener);

    HyBusMessage message;
    message.topic = "sensors/temperature";
    bus.publish(message); // 若 publish 在持锁状态下回调，这里会自死锁

    QCOMPARE(listener.republished.load(), 1);
    QCOMPARE(listener.calls.load(), 2); // 原始消息 + 回调内 echo
}

void TestHyEmbeddedBus::listenerMayUnsubscribeInsideCallback()
{
    HyEmbeddedBus bus;
    SelfUnsubscribingListener listener;
    listener.bus = &bus;
    listener.pattern = "sensors/#";

    bus.subscribe(listener.pattern, &listener);

    HyBusMessage message;
    message.topic = "sensors/temperature";
    bus.publish(message);
    QCOMPARE(listener.calls.load(), 1);
    QCOMPARE(bus.subscriptionCount(), std::size_t(0));

    // 已取消订阅后不得再收到投递。
    bus.publish(message);
    QCOMPARE(listener.calls.load(), 1);
}

// ══════════════════════════════════════════════════════════════
// Issue #1188：并发
// ══════════════════════════════════════════════════════════════

void TestHyEmbeddedBus::concurrentPublishAndSubscribe()
{
    HyEmbeddedBus bus;

    constexpr int kListeners = 16;
    constexpr int kPublishes = 4000;

    std::vector<CountingListener> listeners(kListeners);
    std::atomic<bool> go{false};

    // 协议线程：持续 publish。
    std::thread publisher([&] {
        while (!go.load()) {
        }
        HyBusMessage message;
        message.topic = "huayan/v1/tags/Area/Device/Tag";
        for (int i = 0; i < kPublishes; ++i) {
            bus.publish(message);
        }
    });

    // UI 线程：持续 subscribe。
    std::thread subscriber([&] {
        while (!go.load()) {
        }
        for (int i = 0; i < kListeners; ++i) {
            bus.subscribe("huayan/v1/tags/#", &listeners[static_cast<std::size_t>(i)]);
        }
    });

    go.store(true);
    publisher.join();
    subscriber.join();

    QCOMPARE(bus.subscriptionCount(), std::size_t(kListeners));

    // 已注册的 listener 收到的消息数不得超过总发布数（无重复投递）。
    for (const CountingListener& listener : listeners) {
        QVERIFY(listener.calls.load() >= 0);
        QVERIFY(listener.calls.load() <= kPublishes);
    }

    // 全部注册完成后再发一条，所有 listener 必须都收到且只收到一次。
    for (CountingListener& listener : listeners) {
        listener.calls.store(0);
    }
    HyBusMessage tail;
    tail.topic = "huayan/v1/tags/Area/Device/Tag";
    bus.publish(tail);
    for (const CountingListener& listener : listeners) {
        QCOMPARE(listener.calls.load(), 1);
    }
}

void TestHyEmbeddedBus::concurrentPublishAndUnsubscribe()
{
    HyEmbeddedBus bus;

    constexpr int kListeners = 16;
    constexpr int kPublishes = 4000;

    std::vector<CountingListener> listeners(kListeners);
    for (int i = 0; i < kListeners; ++i) {
        bus.subscribe("huayan/v1/tags/#", &listeners[static_cast<std::size_t>(i)]);
    }
    QCOMPARE(bus.subscriptionCount(), std::size_t(kListeners));

    std::atomic<bool> go{false};

    std::thread publisher([&] {
        while (!go.load()) {
        }
        HyBusMessage message;
        message.topic = "huayan/v1/tags/Area/Device/Tag";
        for (int i = 0; i < kPublishes; ++i) {
            bus.publish(message);
        }
    });

    std::thread unsubscriber([&] {
        while (!go.load()) {
        }
        for (int i = 0; i < kListeners; ++i) {
            bus.unsubscribe("huayan/v1/tags/#", &listeners[static_cast<std::size_t>(i)]);
        }
    });

    go.store(true);
    publisher.join();
    unsubscriber.join();

    QCOMPARE(bus.subscriptionCount(), std::size_t(0));

    // 全部取消订阅后不得再有任何投递。
    for (CountingListener& listener : listeners) {
        listener.calls.store(0);
    }
    HyBusMessage tail;
    tail.topic = "huayan/v1/tags/Area/Device/Tag";
    bus.publish(tail);
    for (const CountingListener& listener : listeners) {
        QCOMPARE(listener.calls.load(), 0);
    }
}

void TestHyEmbeddedBus::multiThreadedStressHasNoCrashOrDeadlock()
{
    HyEmbeddedBus bus;

    constexpr int kPublisherThreads = 4;
    constexpr int kChurnThreads = 3;
    constexpr int kIterations = 3000;

    // listener 全程存活，避免测试自身制造悬空指针。
    CountingListener stable;
    ReentrantPublishListener reentrant;
    reentrant.bus = &bus;
    std::vector<CountingListener> churn(8);

    bus.addListener(&stable);
    bus.subscribe("huayan/v1/tags/#", &reentrant);

    std::atomic<bool> go{false};
    std::vector<std::thread> threads;

    for (int t = 0; t < kPublisherThreads; ++t) {
        threads.emplace_back([&, t] {
            while (!go.load()) {
            }
            HyBusMessage message;
            message.topic = "huayan/v1/tags/Area/Device/Tag" + std::to_string(t);
            for (int i = 0; i < kIterations; ++i) {
                bus.publish(message);
            }
        });
    }

    for (int t = 0; t < kChurnThreads; ++t) {
        threads.emplace_back([&, t] {
            while (!go.load()) {
            }
            for (int i = 0; i < kIterations; ++i) {
                auto& listener = churn[static_cast<std::size_t>((t * 3 + i) % churn.size())];
                bus.subscribe("huayan/v1/tags/#", &listener);
                bus.unsubscribe("huayan/v1/tags/#", &listener);
                bus.addListener(&listener);
                bus.removeListener(&listener);
            }
        });
    }

    go.store(true);
    for (std::thread& thread : threads) {
        thread.join();
    }

    // 无死锁即到达此处；注册表必须回到确定状态。
    QCOMPARE(bus.listenerCount(), std::size_t(1));
    QCOMPARE(bus.subscriptionCount(), std::size_t(1));
    QVERIFY(stable.calls.load() > 0);
    QVERIFY(reentrant.calls.load() > 0);
}

QTEST_MAIN(TestHyEmbeddedBus)
#include "test_hy_embedded_bus.moc"

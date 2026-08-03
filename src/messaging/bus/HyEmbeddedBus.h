#pragma once

#include "HyBusMessage.h"

#include <cstddef>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace Huayan::Messaging {

class HyBusListener {
public:
    virtual ~HyBusListener() = default;
    virtual void onBusMessage(const HyBusMessage& message) = 0;
};

/// @brief MQTT-style wildcard topic matcher.
///
/// Supports:
///   +  — matches exactly one level between separators
///   #  — matches zero or more remaining levels
class TopicMatcher {
public:
    /// @brief Check if @p topic matches @p pattern using MQTT-style wildcards.
    static bool matches(const std::string& pattern, const std::string& topic);

    /// @brief Split a topic or pattern string into level tokens by '/'.
    static std::vector<std::string> splitLevels(const std::string& path);
};

/// @brief 进程内受控消息总线（Issue #1188）。
///
/// 线程模型（明确契约）：
/// - 本类是 **线程安全** 的。协议线程（例如 Paho 回调线程）调用 publish()，
///   UI 线程（例如 Qt 主线程）调用 addListener/subscribe/unsubscribe，
///   两者可以并发发生。
/// - 注册表由内部互斥量保护；publish() 在持锁期间只生成 listener 快照，
///   **释放锁之后** 才回调 listener。因此 listener 回调内部可以再次调用
///   publish / subscribe / unsubscribe 而不会自死锁（互斥量非递归，
///   回调期间不持锁）。
/// - 遍历过程使用快照，绝不在遍历原容器时允许并发修改。
///
/// 行为契约：
/// - addListener()：同一 listener 重复注册为幂等，只保留一份广播登记。
/// - subscribe()：同一 (pattern, listener) 组合重复订阅为幂等，只保留一份。
/// - unsubscribe()：移除该 (pattern, listener) 组合的全部登记；未登记时为无操作。
/// - publish()：每条消息对每个 listener **最多回调一次**（广播登记与多个
///   匹配 pattern 会被去重），回调顺序为“广播 listener 优先，其后为订阅
///   listener”。
/// - 生命周期：listener 必须在自身析构 **之前** 完成 removeListener()/
///   unsubscribe()。本总线不持有 listener 所有权，也无法感知其析构。
///   已经进入快照的一次投递可能仍会到达刚被取消订阅的 listener
///   （与该次 publish 竞态），调用方需保证 listener 在取消订阅返回后
///   仍然存活到该次 publish 结束——实践中由“Qt 侧在自身线程 detach，
///   随后才析构”的顺序保证。
class HyEmbeddedBus {
public:
    /// @brief Register a broadcast listener that receives all messages.
    void addListener(HyBusListener* listener);

    /// @brief Remove a broadcast listener registered by addListener().
    void removeListener(HyBusListener* listener);

    /// @brief Subscribe a listener to a topic pattern.
    ///
    /// Wildcards:
    /// - + matches one topic level.
    /// - # matches zero or more remaining topic levels.
    void subscribe(const std::string& pattern, HyBusListener* listener);

    /// @brief Remove a listener from a topic pattern.
    void unsubscribe(const std::string& pattern, HyBusListener* listener);

    /// @brief Publish a message to broadcast listeners and matching subscribers.
    void publish(const HyBusMessage& message) const;

    /// @brief 当前广播 listener 数量（测试与诊断用）。
    std::size_t listenerCount() const;

    /// @brief 当前订阅登记数量（测试与诊断用）。
    std::size_t subscriptionCount() const;

private:
    mutable std::mutex m_mutex;
    std::vector<HyBusListener*> m_listeners;
    std::unordered_multimap<std::string, HyBusListener*> m_subscriptions;
};

} // namespace Huayan::Messaging

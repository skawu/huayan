#pragma once

#include <huayan/domain/runtime/RuntimeModels.h>

#include <filesystem>
#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace huayan::infrastructure::runtime {

/// @brief 运行监控仓储 — 统一管理 Alarm/Trend 两个子域
class MonitorRepository {
public:
    explicit MonitorRepository(std::filesystem::path storageRoot);
    ~MonitorRepository() = default;

    // ── 告警 ──
    domain::runtime::RuntimeAlarm raiseAlarm(const domain::runtime::RuntimeAlarm& alarm);
    domain::runtime::AlarmEvent   recordEvent(const domain::runtime::AlarmEvent& evt);
    domain::runtime::AlarmState   getAlarmState(std::string_view alarmId) const;
    std::vector<domain::runtime::AlarmState> listActiveAlarms(std::string_view instanceId = "") const;
    bool acknowledge(std::string_view alarmId, std::string_view by, std::string_view comment);

    /// 查询告警状态；**不存在** ⇒ `std::nullopt`。
    /// 与 `getAlarmState`（对未知 id 返回"空状态"）的区别：本方法可区分
    /// "不存在"与"存在但未激活"，供 `application::runtime::IAlarmService` 端口适配层使用。
    std::optional<domain::runtime::AlarmState> findAlarmState(std::string_view alarmId) const;

    /// 最近一次事件；无事件 ⇒ `std::nullopt`。
    /// 用途：把"已内部记录事件"的操作（如 `raiseAlarm`）的结果事件回传给端口调用方，
    /// 避免调用方重复 `recordEvent` 造成重复事件。
    std::optional<domain::runtime::AlarmEvent> latestEvent(std::string_view alarmId) const;

    // ── 趋势 ──
    domain::runtime::TrendPoint registerPoint(const domain::runtime::TrendPoint& pt);
    std::optional<domain::runtime::TrendPoint> getPoint(std::string_view pointId) const;
    void addSample(const domain::runtime::TrendSample& sample);
    std::vector<domain::runtime::TrendSample> getSamples(
        std::string_view pointId, std::int64_t since = 0) const;
    domain::runtime::TrendSeries getSeries(std::string_view pointId, std::int64_t since = 0) const;

    // ── 趋势订阅（注册表式；`#2836` 片 b4，**沿用** D73 Q3=A：只登记、不投递）──
    //
    // 与 `RuntimeRepository` 的状态订阅同构：**不保存回调、不创建线程、不主动推送**；
    // 仓储全方法持同一把锁（`m_mutex`），持锁回调会引入自锁/重入风险。
    // 注：`TrendSubscription::callbackInfo` 仅作**不透明字符串**原样保存（不做解释/不据此回调）。
    domain::runtime::TrendSubscription createTrendSubscription(
        const domain::runtime::TrendSubscription& subscription);
    bool removeTrendSubscription(std::string_view subscriptionId);
    std::optional<domain::runtime::TrendSubscription> getTrendSubscription(
        std::string_view subscriptionId) const;
    /// `pointId` 为空 ⇒ 全部。
    std::vector<domain::runtime::TrendSubscription> listTrendSubscriptions(
        std::string_view pointId = "") const;

    static std::string makeId(std::string_view prefix);

private:
    static int64_t nowSec();

    std::filesystem::path m_storageRoot;
    mutable std::mutex m_mutex;

    // 告警
    std::map<std::string, domain::runtime::RuntimeAlarm> m_alarms;
    std::map<std::string, std::vector<domain::runtime::AlarmEvent>> m_alarmEvents;
    std::map<std::string, domain::runtime::AlarmState> m_alarmStates;

    // 趋势
    std::map<std::string, domain::runtime::TrendPoint> m_points;
    std::map<std::string, std::vector<domain::runtime::TrendSample>> m_samples;
    std::map<std::string, domain::runtime::TrendSubscription> m_trendSubs;
    static constexpr int kMaxSamplesPerPoint = 1000;
};

}  // namespace huayan::infrastructure::runtime

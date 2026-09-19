#include "MonitorRepository.h"

#include <chrono>
#include <random>
#include <sstream>

namespace huayan::infrastructure::runtime {

int64_t MonitorRepository::nowSec()
{
    return std::chrono::duration_cast<std::chrono::seconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
}

std::string MonitorRepository::makeId(std::string_view prefix)
{
    static thread_local std::mt19937 rng(std::random_device{}());
    std::ostringstream oss;
    oss << prefix << "_" << std::hex << rng();
    return oss.str();
}

MonitorRepository::MonitorRepository(std::filesystem::path storageRoot)
    : m_storageRoot(std::move(storageRoot))
{
    std::filesystem::create_directories(m_storageRoot);
}

// ═══════════════════════════════════════════════
//  告警
// ═══════════════════════════════════════════════

domain::runtime::RuntimeAlarm MonitorRepository::raiseAlarm(
    const domain::runtime::RuntimeAlarm& alarm)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    const auto now = nowSec();

    domain::runtime::RuntimeAlarm a = alarm;
    a.alarmId  = a.alarmId.empty() ? makeId("alarm") : a.alarmId;
    a.createdAt = now;
    m_alarms[a.alarmId] = a;

    // 初始化报警状态
    domain::runtime::AlarmState state;
    state.alarmId    = a.alarmId;
    state.active     = true;
    state.severity   = a.severity == domain::runtime::AlarmSeverity::info    ? "info" :
                       a.severity == domain::runtime::AlarmSeverity::warning ? "warning" :
                       a.severity == domain::runtime::AlarmSeverity::error   ? "error" :
                       a.severity == domain::runtime::AlarmSeverity::critical? "critical" : "unknown";
    state.lastEventAt = now;
    m_alarmStates[a.alarmId] = state;

    // 记录 raised 事件
    domain::runtime::AlarmEvent evt;
    evt.eventId   = makeId("evt");
    evt.alarmId   = a.alarmId;
    evt.eventType = "raised";
    evt.createdAt = now;
    m_alarmEvents[a.alarmId].push_back(evt);

    return a;
}

domain::runtime::AlarmEvent MonitorRepository::recordEvent(const domain::runtime::AlarmEvent& evt)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    domain::runtime::AlarmEvent e = evt;
    e.eventId = evt.eventId.empty() ? makeId("evt") : evt.eventId;
    e.createdAt = nowSec();
    m_alarmEvents[e.alarmId].push_back(e);

    // 更新状态
    auto& state = m_alarmStates[e.alarmId];
    state.alarmId = e.alarmId;
    state.lastEventAt = e.createdAt;
    if (e.eventType == "recovered")        state.active = false;
    if (e.eventType == "acknowledged")     state.acknowledged = true;
    if (e.eventType == "suppressed")       state.suppressed = true;

    return e;
}

domain::runtime::AlarmState MonitorRepository::getAlarmState(std::string_view alarmId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_alarmStates.find(std::string(alarmId));
    if (it != m_alarmStates.end()) return it->second;
    domain::runtime::AlarmState empty;
    empty.alarmId = std::string(alarmId);
    return empty;
}

std::vector<domain::runtime::AlarmState> MonitorRepository::listActiveAlarms(
    std::string_view instanceId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    std::vector<domain::runtime::AlarmState> result;
    for (const auto& [_, state] : m_alarmStates) {
        if (!state.active) continue;
        if (!instanceId.empty()) {
            auto ait = m_alarms.find(state.alarmId);
            if (ait == m_alarms.end() || ait->second.instanceId != instanceId) continue;
        }
        result.push_back(state);
    }
    return result;
}

bool MonitorRepository::acknowledge(std::string_view alarmId, std::string_view by,
                                     std::string_view comment)
{
    domain::runtime::AlarmEvent evt;
    evt.eventId    = makeId("evt");
    evt.alarmId    = std::string(alarmId);
    evt.eventType  = "acknowledged";
    evt.m_operator  = std::string(by);
    evt.createdAt  = nowSec();
    recordEvent(evt);
    return true;
}

std::optional<domain::runtime::AlarmState> MonitorRepository::findAlarmState(
    std::string_view alarmId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_alarmStates.find(std::string(alarmId));
    if (it == m_alarmStates.end()) return std::nullopt;
    return it->second;
}

std::optional<domain::runtime::AlarmEvent> MonitorRepository::latestEvent(
    std::string_view alarmId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_alarmEvents.find(std::string(alarmId));
    if (it == m_alarmEvents.end() || it->second.empty()) return std::nullopt;
    return it->second.back();
}

// ═══════════════════════════════════════════════
//  趋势
// ═══════════════════════════════════════════════

domain::runtime::TrendPoint MonitorRepository::registerPoint(const domain::runtime::TrendPoint& pt)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    domain::runtime::TrendPoint p = pt;
    p.pointId  = p.pointId.empty() ? makeId("tpt") : p.pointId;
    p.createdAt = nowSec();
    m_points[p.pointId] = p;
    return p;
}

std::optional<domain::runtime::TrendPoint> MonitorRepository::getPoint(std::string_view pointId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_points.find(std::string(pointId));
    if (it == m_points.end()) return std::nullopt;
    return it->second;
}

void MonitorRepository::addSample(const domain::runtime::TrendSample& sample)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    auto s = sample;
    if (s.timestamp == 0) s.timestamp = nowSec();
    auto& buf = m_samples[s.pointId];
    buf.push_back(s);
    // FIFO 裁剪
    if (static_cast<int>(buf.size()) > kMaxSamplesPerPoint)
        buf.erase(buf.begin(), buf.begin() + (buf.size() - kMaxSamplesPerPoint));
}

std::vector<domain::runtime::TrendSample> MonitorRepository::getSamples(
    std::string_view pointId, std::int64_t since) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_samples.find(std::string(pointId));
    if (it == m_samples.end()) return {};

    std::vector<domain::runtime::TrendSample> result;
    for (const auto& s : it->second) {
        if (s.timestamp >= since) result.push_back(s);
    }
    return result;
}

domain::runtime::TrendSeries MonitorRepository::getSeries(std::string_view pointId,
                                                           std::int64_t since) const
{
    domain::runtime::TrendSeries series;
    series.pointId  = std::string(pointId);
    series.samples  = getSamples(pointId, since);
    return series;
}

// ─────────────────────────────────────────────────────────────────────
//  趋势订阅（注册表式；`#2836` 片 b4，沿用 D73 Q3=A：只登记、不投递）
// ─────────────────────────────────────────────────────────────────────

domain::runtime::TrendSubscription MonitorRepository::createTrendSubscription(
    const domain::runtime::TrendSubscription& subscription)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    domain::runtime::TrendSubscription sub = subscription;
    if (sub.subscriptionId.empty()) sub.subscriptionId = makeId("tsub");
    if (sub.status.empty()) sub.status = "active";
    sub.createdAt = nowSec();
    m_trendSubs[sub.subscriptionId] = sub;
    return sub;
}

bool MonitorRepository::removeTrendSubscription(std::string_view subscriptionId)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_trendSubs.erase(std::string(subscriptionId)) > 0;
}

std::optional<domain::runtime::TrendSubscription> MonitorRepository::getTrendSubscription(
    std::string_view subscriptionId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_trendSubs.find(std::string(subscriptionId));
    if (it == m_trendSubs.end()) return std::nullopt;
    return it->second;
}

std::vector<domain::runtime::TrendSubscription> MonitorRepository::listTrendSubscriptions(
    std::string_view pointId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    std::vector<domain::runtime::TrendSubscription> result;
    for (const auto& [_, s] : m_trendSubs) {
        if (pointId.empty() || s.pointId == pointId) result.push_back(s);
    }
    return result;
}

}  // namespace huayan::infrastructure::runtime

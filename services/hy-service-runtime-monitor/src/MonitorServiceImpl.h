#pragma once

#include "MonitorRepository.h"

#include <memory>
#include <string_view>

namespace huayan::infrastructure::runtime {

class MonitorServiceImpl {
public:
    explicit MonitorServiceImpl(std::shared_ptr<MonitorRepository> repo)
        : m_repo(std::move(repo)) {}

    // ── 告警 ──
    domain::runtime::RuntimeAlarm raise(
        std::string_view instanceId, std::string_view name,
        domain::runtime::AlarmSeverity severity, std::string_view message);
    domain::runtime::AlarmState   getState(std::string_view alarmId) const;
    std::vector<domain::runtime::AlarmState> activeAlarms(std::string_view instanceId = "") const;
    bool acknowledge(std::string_view alarmId, std::string_view by, std::string_view comment);
    void recover(std::string_view alarmId);
    void suppress(std::string_view alarmId);

    // ── 趋势 ──
    domain::runtime::TrendPoint registerTrend(
        std::string_view instanceId, std::string_view name, std::string_view unit);
    void sample(std::string_view pointId, double value);
    domain::runtime::TrendSeries getTrend(std::string_view pointId, std::int64_t since = 0) const;

private:
    std::shared_ptr<MonitorRepository> m_repo;
};

}  // namespace huayan::infrastructure::runtime

#include "MonitorServiceImpl.h"

namespace huayan::infrastructure::runtime {

domain::runtime::RuntimeAlarm MonitorServiceImpl::raise(
    std::string_view instanceId, std::string_view name,
    domain::runtime::AlarmSeverity severity, std::string_view message)
{
    domain::runtime::RuntimeAlarm alarm;
    alarm.alarmId    = "";
    alarm.alarmName  = std::string(name);
    alarm.instanceId = std::string(instanceId);
    alarm.severity   = severity;
    alarm.message    = std::string(message);
    return m_repo->raiseAlarm(alarm);
}

domain::runtime::AlarmState MonitorServiceImpl::getState(std::string_view alarmId) const
{
    return m_repo->getAlarmState(alarmId);
}

std::vector<domain::runtime::AlarmState> MonitorServiceImpl::activeAlarms(
    std::string_view instanceId) const
{
    return m_repo->listActiveAlarms(instanceId);
}

bool MonitorServiceImpl::acknowledge(std::string_view alarmId, std::string_view by,
                                      std::string_view comment)
{
    return m_repo->acknowledge(alarmId, by, comment);
}

void MonitorServiceImpl::recover(std::string_view alarmId)
{
    domain::runtime::AlarmEvent evt;
    evt.eventType = "recovered";
    evt.alarmId   = std::string(alarmId);
    m_repo->recordEvent(evt);
}

void MonitorServiceImpl::suppress(std::string_view alarmId)
{
    domain::runtime::AlarmEvent evt;
    evt.eventType = "suppressed";
    evt.alarmId   = std::string(alarmId);
    m_repo->recordEvent(evt);
}

domain::runtime::TrendPoint MonitorServiceImpl::registerTrend(
    std::string_view instanceId, std::string_view name, std::string_view unit)
{
    domain::runtime::TrendPoint pt;
    pt.instanceId = std::string(instanceId);
    pt.name       = std::string(name);
    pt.unit       = std::string(unit);
    return m_repo->registerPoint(pt);
}

void MonitorServiceImpl::sample(std::string_view pointId, double value)
{
    domain::runtime::TrendSample s;
    s.pointId = std::string(pointId);
    s.value   = value;
    s.timestamp = 0;  // Repository 自动设 nowSec()
    m_repo->addSample(s);
}

domain::runtime::TrendSeries MonitorServiceImpl::getTrend(
    std::string_view pointId, std::int64_t since) const
{
    return m_repo->getSeries(pointId, since);
}

}  // namespace huayan::infrastructure::runtime

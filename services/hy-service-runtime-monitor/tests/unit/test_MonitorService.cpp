#include "MonitorRepository.h"
#include "MonitorServiceImpl.h"

#include <huayan/domain/runtime/RuntimeModels.h>

#include <cassert>
#include <iostream>
#include <memory>
#include <string>

using namespace huayan::domain::runtime;
using namespace huayan::infrastructure::runtime;

static int passed = 0, failed = 0;
#define CHECK(c, m) do { if(c)++passed; else{++failed;std::cerr<<"FAIL:"<<m<<std::endl;} } while(0)

int main()
{
    auto repo = std::make_shared<MonitorRepository>("./_test_monitor_data");
    MonitorServiceImpl svc(repo);

    // ── 1. 产生告警 ──
    auto alarm = svc.raise("inst-1", "HighTemp", AlarmSeverity::warning, "temp=105°C");
    std::string alarmId = alarm.alarmId;
    CHECK(!alarmId.empty(), "alarm id generated");
    CHECK(alarm.alarmName == "HighTemp", "alarm name");

    // ── 2. 查询告警状态 ──
    auto state = svc.getState(alarmId);
    CHECK(state.active == true, "alarm active by default");
    CHECK(state.acknowledged == false, "not acknowledged");

    // ── 3. 确认告警 ──
    CHECK(svc.acknowledge(alarmId, "operator1", "noted") == true, "acknowledge ok");
    auto state2 = svc.getState(alarmId);
    CHECK(state2.acknowledged == true, "now acknowledged");

    // ── 4. 抑制告警 ──
    svc.suppress(alarmId);
    auto state3 = svc.getState(alarmId);
    CHECK(state3.suppressed == true, "suppressed");

    // ── 5. 释放告警 ──
    svc.recover(alarmId);
    auto state4 = svc.getState(alarmId);
    CHECK(state4.active == false, "recovered");

    // ── 6. 活跃告警列表 ──
    svc.raise("inst-1", "LowPressure", AlarmSeverity::error, "pressure=0.5");
    svc.raise("inst-2", "MotorFault", AlarmSeverity::critical, "overcurrent");
    auto active = svc.activeAlarms();
    CHECK(active.size() == 2, "2 active alarms (1st recovered)");
    auto inst1Alarms = svc.activeAlarms("inst-1");
    CHECK(inst1Alarms.size() == 1, "1 active on inst-1");

    // ── 7. 趋势 ──
    auto pt = svc.registerTrend("inst-1", "temperature", "°C");
    std::string ptId = pt.pointId;
    CHECK(!ptId.empty(), "trend point registered");
    CHECK(pt.name == "temperature", "trend name");

    svc.sample(ptId, 25.0);
    svc.sample(ptId, 26.0);
    svc.sample(ptId, 25.5);

    auto series = svc.getTrend(ptId);
    CHECK(series.samples.size() == 3, "3 trend samples");
    CHECK(series.samples[0].value == 25.0, "sample 1");
    CHECK(series.samples[1].value == 26.0, "sample 2");

    // ── 8. 按时间过滤趋势 ──
    int64_t midTs = series.samples[1].timestamp;
    auto recent = svc.getTrend(ptId, midTs);
    CHECK(recent.samples.size() >= 1, "time-filtered samples");

    std::cout << "Monitor service tests: " << passed << " PASS, " << failed << " FAIL" << std::endl;
    return failed > 0 ? 1 : 0;
}

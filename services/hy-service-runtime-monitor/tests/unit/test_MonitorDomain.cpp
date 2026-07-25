#include <huayan/domain/runtime/RuntimeModels.h>
#include <cassert>
#include <iostream>

using namespace huayan::domain::runtime;

static int passed = 0, failed = 0;
#define CHECK(c, m) do { if(c)++passed; else{++failed;std::cerr<<"FAIL:"<<m<<std::endl;} } while(0)

int main()
{
    // 告警模型
    RuntimeAlarm a;
    a.alarmId = "a1"; a.alarmName = "OverTemp"; a.instanceId = "i1";
    a.severity = AlarmSeverity::critical; a.message = "too hot";
    CHECK(a.alarmName == "OverTemp", "alarm name");
    CHECK(a.severity == AlarmSeverity::critical, "alarm critical");

    AlarmEvent evt;
    evt.eventId = "e1"; evt.alarmId = "a1";
    evt.eventType = "raised";
    CHECK(evt.eventType == "raised", "event raised");
    evt.eventType = "acknowledged";
    CHECK(evt.eventType == "acknowledged", "event acknowledged");

    AlarmState st;
    st.alarmId = "a1"; st.active = true; st.acknowledged = false;
    CHECK(st.active == true, "alarm active");
    CHECK(st.acknowledged == false, "not acknowledged");
    st.acknowledged = true;
    CHECK(st.acknowledged == true, "acknowledged");

    // 趋势模型
    TrendPoint tp;
    tp.pointId = "tp1"; tp.name = "temperature"; tp.instanceId = "i1";
    tp.unit = "°C"; tp.maxSamples = 500;
    CHECK(tp.name == "temperature", "trend name");
    CHECK(tp.maxSamples == 500, "max samples");

    TrendSample ts;
    ts.pointId = "tp1"; ts.value = 42.0; ts.timestamp = 1000;
    CHECK(ts.value == 42.0, "trend sample value");

    TrendSeries s;
    s.pointId = "tp1";
    s.samples.push_back(ts);
    s.samples.push_back({tp.pointId, 43.0, 2000});
    CHECK(s.samples.size() == 2, "series size 2");
    CHECK(s.samples[1].value == 43.0, "second sample");

    std::cout << "Monitor domain tests: " << passed << " PASS, " << failed << " FAIL" << std::endl;
    return failed > 0 ? 1 : 0;
}

huayan_hy_service_executable(hy-service-runtime-monitor
    SOURCES
        src/main.cpp
        src/MonitorRepository.cpp
        src/MonitorServiceImpl.cpp
        src/MonitorAlarmService.cpp
        src/MonitorTrendService.cpp
    LINK hy_foundation
    CONFIG config/default.json)

if(HUAYAN_BUILD_TESTS)
    huayan_hy_service_test(test_monitor_domain
        tests/unit/test_MonitorDomain.cpp
        LINK hy_foundation)
    huayan_hy_service_test(test_monitor_service
        tests/unit/test_MonitorService.cpp
        SOURCES src/MonitorRepository.cpp src/MonitorServiceImpl.cpp
        LINK hy_foundation)
    huayan_hy_service_test(test_monitor_alarm_service
        tests/unit/test_MonitorAlarmService.cpp
        SOURCES src/MonitorRepository.cpp src/MonitorAlarmService.cpp
        LINK hy_foundation)
    huayan_hy_service_test(test_monitor_trend_service
        tests/unit/test_MonitorTrendService.cpp
        SOURCES src/MonitorRepository.cpp src/MonitorTrendService.cpp
        LINK hy_foundation)
endif()

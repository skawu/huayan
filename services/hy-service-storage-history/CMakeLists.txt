huayan_hy_service_executable(hy-service-storage-history
    SOURCES
        src/main.cpp
        src/schema_wiring.cpp
        src/HistoryRepository.cpp
        src/HistoryServiceImpl.cpp
    LINK hy_foundation
    CONFIG config/default.json)

if(HUAYAN_BUILD_TESTS)
    huayan_hy_service_test(test_history_service
        tests/unit/test_HistoryService.cpp
        SOURCES src/HistoryRepository.cpp src/HistoryServiceImpl.cpp
        LINK hy_foundation)
    huayan_hy_service_schema_test(test_storage_history_schema_wiring)
endif()

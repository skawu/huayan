# Huayan V0.4.0.0 — Real-time service unit tests.
# 注：realtime 服务已归档至 archive/services-legacy/
set(HUAYAN_REALTIME_SRC ${CMAKE_SOURCE_DIR}/archive/services-legacy/realtime/src)

if(EXISTS ${HUAYAN_REALTIME_SRC}/TagManager.cpp)
    add_executable(huayan_realtime_test
        realtime_service_test.cpp
        ${HUAYAN_REALTIME_SRC}/TagManager.cpp
        ${HUAYAN_REALTIME_SRC}/DataCache.cpp
    )

    target_include_directories(huayan_realtime_test PRIVATE
        ${HUAYAN_REALTIME_SRC}
        ${CMAKE_SOURCE_DIR}/src/gateways/mqtt-bus
    )

    target_compile_features(huayan_realtime_test PRIVATE cxx_std_20)

    add_test(NAME huayan_realtime_test COMMAND huayan_realtime_test)
else()
    message(WARNING "Realtime service archived — skipping huayan_realtime_test")
endif()

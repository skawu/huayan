# Huayan V0.4.x — Service E2E integration tests CMake
#
# Tests offline integration contracts between services.
#
# Separate targets:
#   huayan_realtime_e2e — plain C++ asserts (links realtime service headers/sources)
#   huayan_project_mgmt_e2e — Qt Test (links HuayanShared + project-mgmt headers)

cmake_minimum_required(VERSION 3.20)

find_package(Qt6 REQUIRED COMPONENTS Test)

# ----- realtime E2E (plain C++ assert, no Qt) -----
# 注：realtime 服务已归档至 archive/services-legacy/
set(HUAYAN_REALTIME_SRC ${CMAKE_SOURCE_DIR}/archive/services-legacy/realtime/src)
set(HUAYAN_PROJECT_MGMT_SRC ${CMAKE_SOURCE_DIR}/archive/services-legacy/project-mgmt/src)

if(EXISTS ${HUAYAN_REALTIME_SRC}/TagManager.cpp)
    add_executable(huayan_realtime_e2e
        realtime_e2e.cpp
        ${HUAYAN_REALTIME_SRC}/TagManager.cpp
        ${HUAYAN_REALTIME_SRC}/DataCache.cpp
    )

    target_compile_features(huayan_realtime_e2e PRIVATE cxx_std_20)

    target_include_directories(huayan_realtime_e2e PRIVATE
        ${HUAYAN_REALTIME_SRC}
        ${CMAKE_SOURCE_DIR}/src/gateways/mqtt-bus
    )

    enable_testing()
    add_test(NAME huayan_realtime_e2e COMMAND huayan_realtime_e2e)
else()
    message(WARNING "Realtime service archived — skipping huayan_realtime_e2e")
endif()

# ----- project-mgmt E2E (Qt Test) -----
if(EXISTS ${HUAYAN_PROJECT_MGMT_SRC}/Database.cpp)
    add_executable(huayan_project_mgmt_e2e
        project_mgmt_e2e.cpp
    )

    target_compile_features(huayan_project_mgmt_e2e PRIVATE cxx_std_20)

    target_include_directories(huayan_project_mgmt_e2e PRIVATE
        ${HUAYAN_PROJECT_MGMT_SRC}
    )

    target_link_libraries(huayan_project_mgmt_e2e
        Qt6::Core
        Qt6::Test
        HuayanShared
    )

    set_target_properties(huayan_project_mgmt_e2e PROPERTIES AUTOMOC ON)

    add_test(NAME huayan_project_mgmt_e2e COMMAND huayan_project_mgmt_e2e)
    set_tests_properties(huayan_project_mgmt_e2e
        PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    )
else()
    message(WARNING "project-mgmt service archived — skipping huayan_project_mgmt_e2e")
endif()

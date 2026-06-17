# Huayan V0.4.x — Service E2E integration tests CMake
#
# Tests offline integration contracts between services:
#   realtime: TagManager + DataCache + Sparkplug B + Forwarder + DiscoveryService
#   project-mgmt: ProjectService CRUD + Database persistence + VersionService
#
# Separate targets:
#   huayan_realtime_e2e — plain C++ asserts (links realtime service headers/sources)
#   huayan_project_mgmt_e2e — Qt Test (links HuayanShared + project-mgmt headers)

cmake_minimum_required(VERSION 3.20)

find_package(Qt6 REQUIRED COMPONENTS Test)

# ----- realtime E2E (plain C++ assert, no Qt) -----

add_executable(huayan_realtime_e2e
    realtime_e2e.cpp
    ${CMAKE_SOURCE_DIR}/services/realtime/src/TagManager.cpp
    ${CMAKE_SOURCE_DIR}/services/realtime/src/DataCache.cpp
)

target_compile_features(huayan_realtime_e2e PRIVATE cxx_std_20)

target_include_directories(huayan_realtime_e2e PRIVATE
    ${CMAKE_SOURCE_DIR}/services/realtime/src
    ${CMAKE_SOURCE_DIR}/src/gateways/mqtt-bus
)

# No Qt needed for these plain-assert tests.
# They validate integration contracts and protocol compliance offline.

enable_testing()

add_test(NAME huayan_realtime_e2e
    COMMAND huayan_realtime_e2e
)

# ----- project-mgmt E2E (Qt Test) -----

add_executable(huayan_project_mgmt_e2e
    project_mgmt_e2e.cpp
)

target_compile_features(huayan_project_mgmt_e2e PRIVATE cxx_std_20)

target_include_directories(huayan_project_mgmt_e2e PRIVATE
    ${CMAKE_SOURCE_DIR}/services/project-mgmt/src
)

target_link_libraries(huayan_project_mgmt_e2e
    Qt6::Core
    Qt6::Test
    HuayanShared
)

# Workaround: Qt6::Test mocs
set_target_properties(huayan_project_mgmt_e2e PROPERTIES AUTOMOC ON)

add_test(NAME huayan_project_mgmt_e2e
    COMMAND huayan_project_mgmt_e2e
)

set_tests_properties(huayan_project_mgmt_e2e
    PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)

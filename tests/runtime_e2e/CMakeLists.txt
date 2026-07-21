# Huayan V0.5.x — Runtime E2E integration tests CMake
#
# Tests the full Runtime stack: DataBridge → BindingEngine →
# AlarmService → MemoryTrendService → Multi-project isolation.
#
# Uses Qt Test + HuayanShared library (same pattern as tests/unit/).

find_package(Qt6 REQUIRED COMPONENTS Test)

function(huayan_add_unit_test target source)
    add_executable(${target} ${source})
    target_link_libraries(${target}
        PRIVATE
        HuayanShared
        Qt6::Test
    )
    target_include_directories(${target}
        PRIVATE
        ${CMAKE_SOURCE_DIR}/src/qt-shared
    )
    add_test(NAME ${target} COMMAND ${target})
    set_tests_properties(${target}
        PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    )
endfunction()

huayan_add_unit_test(huayan_runtime_e2e runtime_e2e.cpp)

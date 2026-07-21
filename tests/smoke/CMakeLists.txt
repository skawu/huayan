# Huayan Smoke Tests

find_package(Qt6 REQUIRED COMPONENTS Test)

function(huayan_add_smoke_test target source)
    add_executable(${target}
        ${source}
    )
    target_link_libraries(${target}
        PRIVATE
        HuayanShared
        Qt6::Test
    )
    target_include_directories(${target}
        PRIVATE
        ${CMAKE_SOURCE_DIR}/src/qt-shared
    )
    target_compile_definitions(${target}
        PRIVATE
        HUAYAN_SOURCE_DIR="${CMAKE_SOURCE_DIR}"
    )
    add_test(NAME ${target}
        COMMAND ${target}
    )
    set_tests_properties(${target}
        PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    )
endfunction()

huayan_add_smoke_test(test_runtime_smoke test_runtime_smoke.cpp)

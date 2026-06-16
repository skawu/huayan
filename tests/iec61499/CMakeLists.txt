# IEC 61499 ECC Engine Unit Tests
#
# Tests for ECCEngine event-driven execution semantics.
# Links directly to huayan_iec61499_model static library.

find_package(Qt6 REQUIRED COMPONENTS Test)

# ── Convenience macro for IEC 61499 test targets ────────────
# Creates a test executable linked against huayan_iec61499_model + Qt6::Test,
# with proper include directories and CTest registration.
#
# Usage:
#   huayan_add_iec61499_test(my_test_name
#       SOURCES test_my_feature.cpp
#       LINK_LIBRARIES additional_lib          # optional
#   )
#
macro(huayan_add_iec61499_test TEST_NAME)
    set(options APPLESS)
    set(oneValueArgs)
    set(multiValueArgs SOURCES LINK_LIBRARIES COMPILE_DEFINITIONS)
    cmake_parse_arguments(IEC61499_TEST "${options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN})

    add_executable(${TEST_NAME}
        ${IEC61499_TEST_SOURCES}
    )

    target_link_libraries(${TEST_NAME}
        PRIVATE
        huayan_iec61499_model
        Qt6::Test
        ${IEC61499_TEST_LINK_LIBRARIES}
    )

    target_include_directories(${TEST_NAME}
        PRIVATE
        ${CMAKE_SOURCE_DIR}/src/iec61499
    )

    if(IEC61499_TEST_COMPILE_DEFINITIONS)
        target_compile_definitions(${TEST_NAME}
            PRIVATE
            ${IEC61499_TEST_COMPILE_DEFINITIONS}
        )
    endif()

    add_test(NAME ${TEST_NAME}
        COMMAND ${TEST_NAME}
    )

    set_tests_properties(${TEST_NAME}
        PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    )
endmacro()

# ═══════════════════════════════════════════════════════════

huayan_add_iec61499_test(test_basic_blocks
    SOURCES test_basic_blocks.cpp
)

huayan_add_iec61499_test(test_ecc_engine
    SOURCES test_ecc_engine.cpp
)

huayan_add_iec61499_test(test_fbnetwork_serializer
    SOURCES test_fbnetwork_serializer.cpp
)

huayan_add_iec61499_test(test_integration
    SOURCES test_integration.cpp
)

huayan_add_iec61499_test(test_model_validator
    SOURCES test_model_validator.cpp
    COMPILE_DEFINITIONS TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
)

# ═══════════════════════════════════════════════════════════
#  FBTypeDefinition / Registry / Adapter 测试（V0.2 序列化）
# ═══════════════════════════════════════════════════════════

huayan_add_iec61499_test(test_fbtype_definition
    SOURCES test_fbtype_definition.cpp
)

huayan_add_iec61499_test(test_fbtype_registry
    SOURCES test_fbtype_registry.cpp
)

huayan_add_iec61499_test(test_adapter
    SOURCES test_adapter.cpp
)

huayan_add_iec61499_test(test_hy_roundtrip
    SOURCES test_hy_roundtrip.cpp
    LINK_LIBRARIES HuayanShared
)
target_include_directories(test_hy_roundtrip
    PRIVATE
    ${CMAKE_SOURCE_DIR}/shared
)

# ═══════════════════════════════════════════════════════════════
#  IEC61499RuntimeManager Integration Test（T4）
# ═══════════════════════════════════════════════════════════════

huayan_add_iec61499_test(test_runtime_integration
    SOURCES
        test_runtime_integration.cpp
        ${CMAKE_SOURCE_DIR}/apps/runtime/src/core/iec61499/IEC61499RuntimeManager.cpp
    LINK_LIBRARIES HuayanShared
)
target_include_directories(test_runtime_integration
    PRIVATE
    ${CMAKE_SOURCE_DIR}/shared
    ${CMAKE_SOURCE_DIR}/apps/runtime/src
)

# ═══════════════════════════════════════════════════════════
#  Composite FB 类型 / 运行时 / 注册 / 适配器 测试（Task 6）
# ═══════════════════════════════════════════════════════════

huayan_add_iec61499_test(test_composite_fb_type
    SOURCES test_composite_fb_type.cpp
)

huayan_add_iec61499_test(test_composite_fb_runtime
    SOURCES test_composite_fb_runtime.cpp
)

huayan_add_iec61499_test(test_composite_fb_registry
    SOURCES test_composite_fb_registry.cpp
)

huayan_add_iec61499_test(test_composite_fb_adapter
    SOURCES test_composite_fb_adapter.cpp
)


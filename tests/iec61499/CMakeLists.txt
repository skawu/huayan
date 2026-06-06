# IEC 61499 ECC Engine Unit Tests
#
# Tests for ECCEngine event-driven execution semantics.
# Links directly to huayan_iec61499_model static library.

find_package(Qt6 REQUIRED COMPONENTS Test)

add_executable(IEC61499_ECC_Engine_Test
    test_ecc_engine.cpp
)

target_link_libraries(IEC61499_ECC_Engine_Test
    PRIVATE
    huayan_iec61499_model
    Qt6::Test
)

target_include_directories(IEC61499_ECC_Engine_Test
    PRIVATE
    ${CMAKE_SOURCE_DIR}/src/iec61499
)

add_test(NAME IEC61499_ECC_Engine_Test
    COMMAND IEC61499_ECC_Engine_Test
)

set_tests_properties(IEC61499_ECC_Engine_Test
    PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)

# FBNetwork + Serializer tests
add_executable(IEC61499_FBNETWORK
    test_fbnetwork_serializer.cpp
)

target_link_libraries(IEC61499_FBNETWORK
    PRIVATE
    huayan_iec61499_model
    Qt6::Test
)

target_include_directories(IEC61499_FBNETWORK
    PRIVATE
    ${CMAKE_SOURCE_DIR}/src/iec61499
)

add_test(NAME IEC61499_FBNETWORK
    COMMAND IEC61499_FBNETWORK
)

set_tests_properties(IEC61499_FBNETWORK
    PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)

# ── IEC 61499 Integration Tests ────────────────────────────

add_executable(IEC61499_INTEGRATION_TESTS
    test_integration.cpp
)

target_link_libraries(IEC61499_INTEGRATION_TESTS
    PRIVATE
    huayan_iec61499_model
    Qt6::Test
)

target_include_directories(IEC61499_INTEGRATION_TESTS
    PRIVATE
    ${CMAKE_SOURCE_DIR}/src/iec61499
)

add_test(NAME IEC61499_INTEGRATION_TESTS
    COMMAND IEC61499_INTEGRATION_TESTS
)

set_tests_properties(IEC61499_INTEGRATION_TESTS
    PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)

# ── IEC 61499 Basic Blocks Tests ────────────────────────────────

add_executable(IEC61499_BASICBLOCKS
    test_basic_blocks.cpp
)

target_link_libraries(IEC61499_BASICBLOCKS
    PRIVATE
    huayan_iec61499_model
    Qt6::Test
)

target_include_directories(IEC61499_BASICBLOCKS
    PRIVATE
    ${CMAKE_SOURCE_DIR}/src/iec61499
)

add_test(NAME IEC61499_BASICBLOCKS
    COMMAND IEC61499_BASICBLOCKS
)

set_tests_properties(IEC61499_BASICBLOCKS
    PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)

# ── IEC 61499 Model Validator Tests ──────────────────────────

add_executable(IEC61499_MODEL_VALIDATOR
    test_model_validator.cpp
)

target_compile_definitions(IEC61499_MODEL_VALIDATOR
    PRIVATE
    TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
)

target_link_libraries(IEC61499_MODEL_VALIDATOR
    PRIVATE
    huayan_iec61499_model
    Qt6::Test
)

target_include_directories(IEC61499_MODEL_VALIDATOR
    PRIVATE
    ${CMAKE_SOURCE_DIR}/src/iec61499
)

add_test(NAME IEC61499_MODEL_VALIDATOR
    COMMAND IEC61499_MODEL_VALIDATOR
)

set_tests_properties(IEC61499_MODEL_VALIDATOR
    PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)


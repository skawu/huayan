# Reuse the same standard C++ repository target as Designer diagnostics.
set(SRC
    src/main.cpp
    src/schema_wiring.cpp
    src/MqttServiceImpl.cpp)
huayan_hy_service_executable(hy-service-adapter-mqtt
    SOURCES ${SRC}
    LINK hy_mqtt_observer hy_foundation
    CONFIG config/default.json)

if(HUAYAN_BUILD_TESTS)
    huayan_hy_service_test(test_mqtt_adapter
        tests/unit/test_MqttAdapter.cpp
        SOURCES src/MqttServiceImpl.cpp
        LINK hy_mqtt_observer)
    huayan_hy_service_schema_test(test_adapter_mqtt_schema_wiring)

    # Real isolation/loss regression when the explicitly local broker fixture
    # is installed. Absence is reported, not substituted by simulated success.
    find_package(Python3 QUIET COMPONENTS Interpreter)
    find_program(HUAYAN_MOSQUITTO_EXECUTABLE NAMES mosquitto)
    if(Python3_Interpreter_FOUND AND HUAYAN_MOSQUITTO_EXECUTABLE)
        add_test(NAME test_mqtt_dual_broker
            COMMAND "${Python3_EXECUTABLE}"
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/integration/hymqtt_dual_broker_test.py"
                "$<TARGET_FILE:test_mqtt_adapter>" "${HUAYAN_MOSQUITTO_EXECUTABLE}")
        set_tests_properties(test_mqtt_dual_broker PROPERTIES TIMEOUT 35)
    else()
        message(STATUS "MQTT dual-broker integration fixture unavailable (Python3 / Mosquitto); not verified")
    endif()
endif()

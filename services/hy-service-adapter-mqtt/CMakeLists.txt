set(SRC src/main.cpp
    src/schema_wiring.cpp src/MqttRepository.cpp src/MqttServiceImpl.cpp)
set(LIB_SRC src/MqttRepository.cpp src/MqttServiceImpl.cpp)

# ── 集成 paho.mqtt.c（第三方协议库，选项集中在 cmake/dependencies/PahoMqtt.cmake） ──
include(${CMAKE_SOURCE_DIR}/cmake/dependencies/PahoMqtt.cmake)
if(TARGET paho-mqtt3c-static)
    set(PAHO_LINK paho-mqtt3c-static)
else()
    set(PAHO_LINK paho-mqtt3c)
endif()

add_executable(hy-service-adapter-mqtt ${SRC})
target_include_directories(hy-service-adapter-mqtt PRIVATE src ${CMAKE_SOURCE_DIR}/src/domain/include)
target_compile_features(hy-service-adapter-mqtt PRIVATE cxx_std_20)
target_link_libraries(hy-service-adapter-mqtt PRIVATE ${PAHO_LINK} hy_foundation)
install(TARGETS hy-service-adapter-mqtt RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/config/default.json")
    install(FILES config/default.json DESTINATION ${CMAKE_INSTALL_SYSCONFDIR}/huayan/hy-service-adapter-mqtt)
endif()
if(HUAYAN_BUILD_TESTS)
  add_executable(test_mqtt_adapter tests/unit/test_MqttAdapter.cpp ${LIB_SRC})
  target_include_directories(test_mqtt_adapter PRIVATE src ${CMAKE_SOURCE_DIR}/src/domain/include)
  target_compile_features(test_mqtt_adapter PRIVATE cxx_std_20)
  target_link_libraries(test_mqtt_adapter PRIVATE ${PAHO_LINK})
  add_test(NAME test_mqtt_adapter COMMAND test_mqtt_adapter)
endif()

# ── schema 接线自检（T6-4）─────────────────────────────
if(HUAYAN_BUILD_TESTS)
    add_executable(test_adapter_mqtt_schema_wiring
        tests/unit/test_schema_wiring.cpp
        src/schema_wiring.cpp
    )
    target_include_directories(test_adapter_mqtt_schema_wiring PRIVATE src)
    target_link_libraries(test_adapter_mqtt_schema_wiring PRIVATE
        hy_foundation
    )
    target_compile_features(test_adapter_mqtt_schema_wiring PRIVATE cxx_std_20)
    target_compile_definitions(test_adapter_mqtt_schema_wiring PRIVATE
        SCHEMA_DIR="${CMAKE_SOURCE_DIR}/schemas")
    add_test(NAME test_adapter_mqtt_schema_wiring
        COMMAND test_adapter_mqtt_schema_wiring
    )
endif()

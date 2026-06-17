# Huayan V0.4.0.0 — Real-time service unit tests.
#
# Links against the realtime service object files directly (no shared lib needed).
# No external test framework — uses plain C++ assert().

# Build the test executable by compiling the test file together with the
# service source files (in-source build for simplicity).

add_executable(huayan_realtime_test
    realtime_service_test.cpp
    ${CMAKE_SOURCE_DIR}/services/realtime/src/TagManager.cpp
    ${CMAKE_SOURCE_DIR}/services/realtime/src/DataCache.cpp
)

target_include_directories(huayan_realtime_test PRIVATE
    ${CMAKE_SOURCE_DIR}/services/realtime/src
    ${CMAKE_SOURCE_DIR}/src/gateways/mqtt-bus
)

target_compile_features(huayan_realtime_test PRIVATE cxx_std_20)

# The test does not need paho-mqtt or epoll — only TagManager and DataCache.
# (EventLoop and Forwarder depend on system/MQTT libraries, tested via
#  integration tests or the service binary itself.)

add_test(NAME huayan_realtime_test COMMAND huayan_realtime_test)

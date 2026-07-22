add_library(hy_protocols INTERFACE)

target_include_directories(hy_protocols INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/src/platform/common
)
# 规范契约复用 Huayan::Core::HyValue（hy_common，headless），替换既有 QVariant。
target_link_libraries(hy_protocols INTERFACE hy_domain hy_foundation hy_common)
target_compile_features(hy_protocols INTERFACE cxx_std_20)

# ── ADR-006 协议实现收口（canonical 目录骨架）──────────────────
# 每个协议一个子目录（src/protocols/mqtt 等），实现统一从 hy_protocols 契约派生。
#
# 注意：协议实现子目录（如 mqtt）依赖 hy_gateway（定义于 src/gateways），
# 而 src/gateways 在顶层 CMake 中晚于 src/protocols 加入。为避免“link 到尚未
# 定义的 target”的 CMake 配置错误，各实现子目录的 add_subdirectory 放在顶层
# CMakeLists.txt 中 src/gateways 之后（见顶层 if(HUAYAN_BUILD_GATEWAYS) 块），
# 而非本文件内。当前仅有 MQTT（其余 modbus/opcua/can 待后续 Atomic Task 归位）。

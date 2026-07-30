# 工程域微服务（目标态 hy-service-{category}-{name}）
add_subdirectory(hy-service-engineering-project)
add_subdirectory(hy-service-engineering-asset)
add_subdirectory(hy-service-engineering-package)
add_subdirectory(hy-service-engineering-deployment)
add_subdirectory(hy-service-engineering-release)

# 治理域微服务
add_subdirectory(hy-service-governance-version)

# 运行域微服务（18→13：合并 action/rule/state→engine，alarm/trend→monitor）
add_subdirectory(hy-service-runtime-engine)
add_subdirectory(hy-service-runtime-binding)
add_subdirectory(hy-service-runtime-monitor)

# 适配域微服务（第三方协议依赖：libmodbus / paho.mqtt.c / open62541）
# 每个适配器仅在对应协议功能开关开启时构建，使 Scope 能精确控制后台范围，
# 避免无协议依赖的 Scope（如 backend-local）拉起 bundled 协议库。
if(HUAYAN_BUILD_MODBUS)
    add_subdirectory(hy-service-adapter-modbus)
endif()
if(HUAYAN_BUILD_MQTT)
    add_subdirectory(hy-service-adapter-mqtt)
endif()
if(HUAYAN_BUILD_OPCUA)
    add_subdirectory(hy-service-adapter-opcua)
endif()

# 存储域微服务
add_subdirectory(hy-service-storage-history)

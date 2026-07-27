# 工程域微服务（目标态 hy-service-{category}-{name}）
add_subdirectory(hy-service-engineering-project)
add_subdirectory(hy-service-engineering-asset)
add_subdirectory(hy-service-engineering-package)
add_subdirectory(hy-service-engineering-deployment)
add_subdirectory(hy-service-engineering-release)

# 治理域微服务
add_subdirectory(hy-service-governance-version)

# 运行域微服务
add_subdirectory(hy-service-runtime-engine)
add_subdirectory(hy-service-runtime-state)
add_subdirectory(hy-service-runtime-rule)
add_subdirectory(hy-service-runtime-action)
add_subdirectory(hy-service-runtime-alarm)
add_subdirectory(hy-service-runtime-trend)
add_subdirectory(hy-service-runtime-binding)
add_subdirectory(hy-service-runtime-monitor)

# 适配域微服务（第三方协议依赖：libmodbus / paho.mqtt.c / open62541）
add_subdirectory(hy-service-adapter-modbus)
add_subdirectory(hy-service-adapter-mqtt)
add_subdirectory(hy-service-adapter-opcua)

# 存储域微服务
add_subdirectory(hy-service-storage-history)

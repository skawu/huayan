add_subdirectory(hy-runtime-service)
add_subdirectory(hy-project-service)

if(TARGET hy_gateway_core)
    add_subdirectory(hy-gateway-service)
else()
    message(STATUS "Skipping hy-gateway-service because HUAYAN_BUILD_GATEWAYS=OFF")
endif()

add_subdirectory(hy-storage-service)
add_subdirectory(hy-asset-service)

# 工程域微服务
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

# 安全域微服务
add_subdirectory(hy-service-security-identity)
add_subdirectory(hy-service-security-permission)

# 治理审计微服务
add_subdirectory(hy-service-governance-audit)

# 存储域微服务
add_subdirectory(hy-service-storage-history)

# 诊断域微服务
add_subdirectory(hy-service-diagnostics-health)

add_subdirectory(hy-runtime-service)
add_subdirectory(hy-project-service)

if(TARGET hy_gateway_core)
    add_subdirectory(hy-gateway-service)
else()
    message(STATUS "Skipping hy-gateway-service because HUAYAN_BUILD_GATEWAYS=OFF")
endif()

add_subdirectory(hy-storage-service)
add_subdirectory(hy-asset-service)

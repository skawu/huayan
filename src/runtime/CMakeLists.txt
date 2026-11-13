add_library(hy_runtime_core INTERFACE)

target_include_directories(hy_runtime_core INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(hy_runtime_core
    INTERFACE
        hy_application
        hy_infrastructure
        hy_protocols
)
target_compile_features(hy_runtime_core INTERFACE cxx_std_20)

# P0-E4: the ONE reusable home of the #2966 native package authority (admission +
# integrity). Previously vendored and recompiled independently in the package
# service, two service tests, and the runtime vertical test; now a single STATIC
# library linked by all of them, so it cannot drift into two copies. STATIC keeps
# it an internal implementation detail (no extra DLL, not installed).
add_library(hy_runtime_package_native STATIC
    runtime_native/RuntimePackageAdmission.cpp
    runtime_native/RuntimePackageIntegrity.cpp
)
target_include_directories(hy_runtime_package_native
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_SOURCE_DIR}/depends/rapidjson/include
)
target_compile_features(hy_runtime_package_native PUBLIC cxx_std_20)

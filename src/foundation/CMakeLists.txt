add_library(hy_foundation INTERFACE)

target_include_directories(hy_foundation INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(hy_foundation INTERFACE cxx_std_20)

# rapidjson：第三方 JSON 库（header-only），供 foundation 配置加载器使用。
# 沿用 dependence/ 子模块模式；子模块未初始化时（如 CI 未 checkout）跳过。
if(EXISTS "${CMAKE_SOURCE_DIR}/dependence/rapidjson/include")
    add_library(rapidjson INTERFACE)
    target_include_directories(rapidjson INTERFACE
        "${CMAKE_SOURCE_DIR}/dependence/rapidjson/include")
    target_link_libraries(hy_foundation INTERFACE rapidjson)
endif()

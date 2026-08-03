add_library(hy_foundation INTERFACE)

target_include_directories(hy_foundation INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(hy_foundation INTERFACE cxx_std_20)

# rapidjson：第三方 JSON 库（header-only），供 foundation 配置加载器使用。
# 沿用 dependence/ 子模块模式；子模块未初始化时（如 CI 未 checkout）跳过。
if(EXISTS "${CMAKE_SOURCE_DIR}/dependence/rapidjson/include")
    add_library(rapidjson INTERFACE)
    target_include_directories(rapidjson INTERFACE
        "${CMAKE_SOURCE_DIR}/dependence/rapidjson/include")

    # GCC 15 起会在模板“定义期”而非“实例化期”诊断模板体，vendored rapidjson
    # 的 GenericStringRef::length 赋值（document.h:319）因此被判为 error：
    #   error: assignment of read-only member
    #          'rapidjson::GenericStringRef<CharType>::length' [-Wtemplate-body]
    # 本仓约定不升级第三方依赖，故只把该诊断降回警告。
    #
    # 三条硬约束（踩过的坑，勿回退）：
    #   1. 必须带编译器与版本判定：GCC < 15 不认识 -Wtemplate-body，一旦加上
    #      会直接编译失败（实测 GCC 13.3：cc1plus: error:
    #      '-Wno-error=template-body': no option '-Wtemplate-body'）。
    #   2. 必须挂在 rapidjson INTERFACE 目标上，让所有消费者（hy_foundation 及
    #      其下游全部标准 C++ 服务）自动继承，而不是逐个目标重复声明。
    #   3. 不得改由 CI 注入环境变量：CMake 只认 CXXFLAGS，不认名为
    #      CMAKE_CXX_FLAGS 的环境变量，脚本入口也不消费它——那样是空操作，
    #      且会让本地构建与 CI 行为不一致。构建口径必须由 CMake 自身决定。
    if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU"
            AND CMAKE_CXX_COMPILER_VERSION VERSION_GREATER_EQUAL 15)
        target_compile_options(rapidjson INTERFACE -Wno-error=template-body)
    endif()

    target_link_libraries(hy_foundation INTERFACE rapidjson)
endif()

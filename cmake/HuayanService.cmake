# HuayanService.cmake — 微服务 CMake 样板收敛（审查改进 #2）
#
# 所有 hy-service-* 的「可执行 + install + 标准 include + cxx_std_20 + 测试」
# 长期逐字复制（见各 service 历史 CMakeLists）。本文件把这些重复收敛为函数，
# 使「新增一个服务」只需三步：建目录 → 一行 huayan_hy_service_executable →
# 在 services/CMakeLists.txt 加一行 add_subdirectory。
#
# 标准 include 统一为 src + application/domain/foundation/infrastructure 四根。
# 多余 -I 无害；各服务原本只列其中一部分，统一后行为不变，且新增标准 C++ 根目录时
# 不再需要逐个 service 补 include（CACHE 清单 HUAYAN_STDCPP_ROOTS 仍须同步）。

include_guard(GLOBAL)

# huayan_hy_service_executable(<name>
#     [SOURCES <srcs...>] [LINK <libs...>]
#     [EXTRA_INCLUDES <dirs...>] [CONFIG <rel-path>])
# 创建标准 C++ 微服务可执行、设置标准 include / C++20、install 到 bin，
# 以及可选 config/default.json 安装（按存在性守卫，缺失不报错）。
function(huayan_hy_service_executable name)
    cmake_parse_arguments(_a "" "CONFIG" "SOURCES;LINK;EXTRA_INCLUDES" ${ARGN})
    add_executable(${name} ${_a_SOURCES})
    target_include_directories(${name} PRIVATE
        src
        ${CMAKE_SOURCE_DIR}/src/application/include
        ${CMAKE_SOURCE_DIR}/src/domain/include
        ${CMAKE_SOURCE_DIR}/src/foundation/include
        ${CMAKE_SOURCE_DIR}/src/infrastructure/include
        ${_a_EXTRA_INCLUDES})
    target_compile_features(${name} PRIVATE cxx_std_20)
    if(_a_LINK)
        target_link_libraries(${name} PRIVATE ${_a_LINK})
    endif()
    install(TARGETS ${name} RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
    if(_a_CONFIG AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${_a_CONFIG}")
        install(FILES ${_a_CONFIG}
            DESTINATION ${CMAKE_INSTALL_SYSCONFDIR}/huayan/${name})
    endif()
endfunction()

# huayan_hy_service_test(<name> <test-src>
#     [SOURCES <extra-srcs...>] [LINK <libs...>]
#     [EXTRA_INCLUDES <dirs...>] [DEFINITIONS <defs...>] [TIMEOUT <sec>])
# 标准单元测试可执行 + add_test，统一 include / C++20 / 链接 / 编译定义。
# 不 install（测试二进制不进安装树）。
function(huayan_hy_service_test name testsrc)
    cmake_parse_arguments(_a "" "TIMEOUT" "SOURCES;LINK;EXTRA_INCLUDES;DEFINITIONS" ${ARGN})
    add_executable(${name} ${testsrc} ${_a_SOURCES})
    target_include_directories(${name} PRIVATE
        src
        ${CMAKE_SOURCE_DIR}/src/application/include
        ${CMAKE_SOURCE_DIR}/src/domain/include
        ${CMAKE_SOURCE_DIR}/src/foundation/include
        ${CMAKE_SOURCE_DIR}/src/infrastructure/include
        ${_a_EXTRA_INCLUDES})
    target_compile_features(${name} PRIVATE cxx_std_20)
    if(_a_LINK)
        target_link_libraries(${name} PRIVATE ${_a_LINK})
    endif()
    if(_a_DEFINITIONS)
        target_compile_definitions(${name} PRIVATE ${_a_DEFINITIONS})
    endif()
    add_test(NAME ${name} COMMAND ${name})
    if(_a_TIMEOUT)
        set_tests_properties(${name} PROPERTIES TIMEOUT ${_a_TIMEOUT})
    endif()
endfunction()

# huayan_hy_service_schema_test(<name> [SERVICE_SRC <schema_wiring.cpp>])
# 统一的 schema 接线自检（T6-4）：编译 test_schema_wiring.cpp + 本服务 schema_wiring.cpp，
# 链接 hy_foundation，定义 SCHEMA_DIR。各服务原逐字复制此块。
function(huayan_hy_service_schema_test name)
    cmake_parse_arguments(_a "" "" "SERVICE_SRC" ${ARGN})
    set(_sw ${_a_SERVICE_SRC})
    if(NOT _sw)
        set(_sw tests/unit/test_schema_wiring.cpp src/schema_wiring.cpp)
    endif()
    add_executable(${name} ${_sw})
    target_include_directories(${name} PRIVATE src)
    target_link_libraries(${name} PRIVATE hy_foundation)
    target_compile_features(${name} PRIVATE cxx_std_20)
    target_compile_definitions(${name} PRIVATE
        SCHEMA_DIR="${CMAKE_SOURCE_DIR}/schemas")
    add_test(NAME ${name} COMMAND ${name})
endfunction()

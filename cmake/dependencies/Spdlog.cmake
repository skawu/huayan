# spdlog dependency helper.
#
# 唯一的 spdlog 解析入口。所有消费方（src/common、src/gateways/modbus、
# src/gateways/opcua）都必须经由 huayan_resolve_spdlog() 获取 spdlog 目标，
# 不得再各自 FetchContent 联网下载：
#   * 默认离线：优先消费 dependence/spdlog 子模块（锁文件声明的 v1.17.0），
#     构建过程不产生任何网络请求；
#   * 版本真值唯一：SBOM / dependencies.lock.json 声明的版本即实际编译的版本，
#     不会出现"锁文件写 v1.17.0、实际编译 v1.15.0"的偏差；
#   * 联网仅作显式逃生口：只有 HUAYAN_ALLOW_FETCHCONTENT=ON 才允许 FetchContent。

include_guard(GLOBAL)

# FetchContent 逃生口使用的 tag，与 dependence/dependencies.lock.json 保持一致。
# 调用方可在 include 之前覆盖。
if(NOT DEFINED HUAYAN_SPDLOG_GIT_TAG)
    set(HUAYAN_SPDLOG_GIT_TAG "v1.17.0" CACHE STRING
        "spdlog git tag used only when HUAYAN_ALLOW_FETCHCONTENT is ON")
endif()

# huayan_resolve_spdlog()
# 幂等：spdlog 目标一旦存在即直接返回，可在任意多个子目录中安全重复调用。
function(huayan_resolve_spdlog)
    if(TARGET spdlog::spdlog OR TARGET spdlog::spdlog_header_only)
        return()
    endif()

    # 优先消费本地 submodule（dependence/spdlog），去除联网 FetchContent 依赖。
    set(huayan_spdlog_submodule ${CMAKE_SOURCE_DIR}/dependence/spdlog)
    if(EXISTS ${huayan_spdlog_submodule}/CMakeLists.txt)
        # ── Qt autogen 隔离（必须保留，勿删）────────────────────────────────
        # 本函数的第一个调用方可能是 Qt 目录（src/common 在根 CMakeLists 的
        # AUTOMOC/AUTOUIC/AUTORCC=ON 区段内），而 add_subdirectory() 会把这些
        # 目录级变量继承给子目录，于是纯 C++ 的 spdlog 编译型目标也会被打上
        # AUTOMOC 属性。
        #
        # 后果不是编译错误，而是架构门禁失败：cmake/HuayanQtPolicy.cmake 把
        # "带 AUTOMOC 的目标"视为使用 Qt，任何链接它的标准 C++ 目标（如
        # src/gateways 下的 huayan_modbus_gateway / huayan_opcua_gateway）都会
        # 被判定为 "transitively depends on Qt"，full-platform 配置期直接 FATAL。
        #
        # 已实测：在 function 作用域内置空这三个变量，能正确传播到 add_subdirectory
        # 创建的子目录作用域（编译型目标 AUTOMOC=OFF），且不影响调用方自身。
        set(CMAKE_AUTOMOC OFF)
        set(CMAKE_AUTOUIC OFF)
        set(CMAKE_AUTORCC OFF)

        add_subdirectory(
            ${huayan_spdlog_submodule}
            ${CMAKE_BINARY_DIR}/_deps/spdlog-submodule-build
        )

        # 兜底：即便将来有人改动上面的作用域处理，也把已创建的编译型 spdlog 目标
        # 属性显式清干净。INTERFACE 库（spdlog_header_only）不会被初始化 AUTOMOC，
        # 无需也不应在其上设置。
        if(TARGET spdlog)
            get_target_property(huayan_spdlog_type spdlog TYPE)
            if(NOT huayan_spdlog_type STREQUAL "INTERFACE_LIBRARY")
                set_target_properties(spdlog PROPERTIES
                    AUTOMOC OFF AUTOUIC OFF AUTORCC OFF)
            endif()
        endif()
        return()
    endif()

    find_package(spdlog QUIET)
    if(spdlog_FOUND)
        return()
    endif()

    if(NOT HUAYAN_ALLOW_FETCHCONTENT)
        message(FATAL_ERROR
            "spdlog 未找到：dependence/spdlog 子模块未初始化，系统也没有安装 spdlog。\n"
            "请执行 git submodule update --init --recursive（推荐，离线可复现），\n"
            "或显式开启 -DHUAYAN_ALLOW_FETCHCONTENT=ON 以允许联网下载。")
    endif()

    include(FetchContent)
    FetchContent_Declare(spdlog
        GIT_REPOSITORY https://github.com/gabime/spdlog.git
        GIT_TAG ${HUAYAN_SPDLOG_GIT_TAG}
    )
    FetchContent_MakeAvailable(spdlog)
endfunction()

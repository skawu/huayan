# spdlog dependency helper.
#
# Phase 1 provides a central helper while existing service CMakeLists remain
# compatible. Follow-up PRs can replace local FetchContent blocks with this
# function one directory at a time.

include_guard(GLOBAL)

function(huayan_resolve_spdlog)
    if(TARGET spdlog::spdlog)
        return()
    endif()

    # 优先消费本地 submodule（dependence/spdlog），去除联网 FetchContent 依赖。
    set(huayan_spdlog_submodule ${CMAKE_SOURCE_DIR}/dependence/spdlog)
    if(EXISTS ${huayan_spdlog_submodule}/CMakeLists.txt)
        add_subdirectory(
            ${huayan_spdlog_submodule}
            ${CMAKE_BINARY_DIR}/_deps/spdlog-submodule-build
        )
        return()
    endif()

    find_package(spdlog QUIET)
    if(spdlog_FOUND)
        return()
    endif()

    if(NOT HUAYAN_ALLOW_FETCHCONTENT)
        message(FATAL_ERROR "spdlog was not found and HUAYAN_ALLOW_FETCHCONTENT is OFF")
    endif()

    include(FetchContent)
    FetchContent_Declare(spdlog
        GIT_REPOSITORY https://github.com/gabime/spdlog.git
        GIT_TAG ${HUAYAN_SPDLOG_GIT_TAG}
    )
    FetchContent_MakeAvailable(spdlog)
endfunction()

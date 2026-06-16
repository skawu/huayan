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

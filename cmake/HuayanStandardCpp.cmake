# HuayanStandardCpp.cmake — Standard C++ target contract.
#
# Targets whose SOURCE_DIR is under any HUAYAN_STDCPP_ROOTS must remain pure
# standard C++: they must never depend (directly or transitively) on Qt. This
# module hosts the authoritative root list (mirroring the boundary baseline in
# tools/architecture/boundaries.json and tools/build/huayan_build/boundary.py)
# and the helpers consumed by HuayanQtPolicy.cmake.

include_guard(GLOBAL)

# Source roots that must remain Qt-free. Kept in sync with the static boundary
# gate so the configure-time check and the source-tree scan agree.
set(HUAYAN_STDCPP_ROOTS
    "src/foundation"
    "src/domain"
    "src/application"
    "src/infrastructure"
    "src/protocols"
    "src/runtime"
    "src/storage"
    "src/platform"
    "src/model"
    "src/messaging"
    "src/adapters"
    "src/tags"
    "src/binding"
    "src/gateways"
    "services"
    CACHE INTERNAL "Source roots that must remain pure standard C++ (no Qt)")

# huayan_is_under_stdcpp(<dir> <out-var>)
# TRUE when <dir> is located under one of HUAYAN_STDCPP_ROOTS.
function(huayan_is_under_stdcpp DIR OUT)
    set(_res FALSE)
    get_filename_component(_dir_abs "${DIR}" ABSOLUTE)
    foreach(_r ${HUAYAN_STDCPP_ROOTS})
        # Match the root as a full path component (prefix or standalone).
        if(_dir_abs MATCHES "(^|/)${_r}(/|$)")
            set(_res TRUE)
        endif()
    endforeach()
    set(${OUT} ${_res} PARENT_SCOPE)
endfunction()

# huayan_add_standard_cpp_target(<target>)
# Opt a target into the standard C++ contract. Subdirectories may call this so
# the link-closure gate can verify them explicitly; targets under a stdcpp root
# are also verified automatically by huayan_enforce_qt_boundary().
function(huayan_add_standard_cpp_target TARGET)
    if(NOT TARGET ${TARGET})
        message(AUTHOR_WARNING
            "huayan_add_standard_cpp_target: '${TARGET}' is not (yet) a target.")
        return()
    endif()
    set_property(GLOBAL APPEND PROPERTY HUAYAN_STDCPP_TARGETS "${TARGET}")
endfunction()

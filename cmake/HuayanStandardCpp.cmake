# HuayanStandardCpp.cmake — Standard C++ target contract.
#
# Targets whose SOURCE_DIR is under any HUAYAN_STDCPP_ROOTS must remain pure
# standard C++: they must never depend (directly or transitively) on Qt. This
# module hosts the authoritative root list (mirroring the boundary baseline in
# tools/architecture/boundaries.json and tools/build/huayan_build/boundary.py)
# and the helpers consumed by HuayanQtPolicy.cmake.

include_guard(GLOBAL)

# Source roots that must remain Qt-free. Kept in sync with the static boundary
# gate (tools/build/huayan_build/boundary.py + tools/architecture/boundaries.json)
# so the configure-time check and the source-tree scan agree.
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

# Roots that live *under* a HUAYAN_STDCPP_ROOTS entry but are legitimately
# Qt-bearing. These mirror the `qt_legacy_exceptions` list in
# tools/build/huayan_build/boundary.py so both gates exempt the same paths.
# `src/storage/rustfs` is a Qt-backed object-storage adapter (QFile/QDir) that
# lives under the otherwise std-C++ `src/storage` root.
set(HUAYAN_STDCPP_ROOT_EXCEPTIONS
    "src/storage/rustfs"
    CACHE INTERNAL "Sub-paths under HUAYAN_STDCPP_ROOTS that are allowed to use Qt")

# huayan_is_under_stdcpp(<dir> <out-var>)
# TRUE when <dir> is located under one of HUAYAN_STDCPP_ROOTS and NOT under a
# HUAYAN_STDCPP_ROOT_EXCEPTIONS entry.
function(huayan_is_under_stdcpp DIR OUT)
    set(_res FALSE)
    get_filename_component(_dir_abs "${DIR}" ABSOLUTE)
    foreach(_r ${HUAYAN_STDCPP_ROOTS})
        # Match the root as a full path component (prefix or standalone).
        if(_dir_abs MATCHES "(^|/)${_r}(/|$)")
            set(_res TRUE)
        endif()
    endforeach()
    if(_res)
        foreach(_x ${HUAYAN_STDCPP_ROOT_EXCEPTIONS})
            if(_dir_abs MATCHES "(^|/)${_x}(/|$)")
                set(_res FALSE)
                break()
            endif()
        endforeach()
    endif()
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

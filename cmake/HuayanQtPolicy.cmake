# HuayanQtPolicy.cmake — Qt / standard C++ boundary enforcement.
#
# Enforces the hard rule from the build-system design baseline:
#   STANDARD_CPP targets must never depend (directly or transitively) on Qt.
#   Dependency direction is fixed: Designer/Runtime -> Qt Adapter -> Std C++.
#
# Two layers of checks run at configure time (after all targets are defined):
#   1. Scope-level Qt usage gate:
#        - qtUsage=forbidden  -> no Qt-bearing target may be configured.
#        - qtUsage=required   -> Qt must have been found (HUAYAN_HAS_QT).
#        - qtUsage=mixed      -> both are allowed; the link-closure gate catches
#                                any illegal cross-dependency.
#   2. Link-closure gate: every target located under a standard C++ root must
#      not transitively link a Qt target (Qt6::* / Qt5::*), nor carry AUTOMOC/
#      AUTOUIC/AUTORCC.

include_guard(GLOBAL)

include(${CMAKE_CURRENT_LIST_DIR}/HuayanStandardCpp.cmake)

# Category registry (explicit opt-in from subdirectories).
set_property(GLOBAL PROPERTY HUAYAN_STDCPP_TARGETS "")
set_property(GLOBAL PROPERTY HUAYAN_QT_TARGETS "")

# huayan_declare_target(<target> <category>)
#   category ∈ {QT_APPLICATION, QT_ADAPTER, STANDARD_CPP}
function(huayan_declare_target TARGET CATEGORY)
    if(NOT TARGET ${TARGET})
        message(AUTHOR_WARNING "huayan_declare_target: '${TARGET}' is not a target.")
        return()
    endif()
    if(CATEGORY STREQUAL "STANDARD_CPP")
        set_property(GLOBAL APPEND PROPERTY HUAYAN_STDCPP_TARGETS "${TARGET}")
    elseif(CATEGORY STREQUAL "QT_APPLICATION" OR CATEGORY STREQUAL "QT_ADAPTER")
        set_property(GLOBAL APPEND PROPERTY HUAYAN_QT_TARGETS "${TARGET}")
    else()
        message(FATAL_ERROR "huayan_declare_target: unknown category '${CATEGORY}'")
    endif()
endfunction()

# _huayan_collect_targets(<dir> <out-var>)
# Recursively collect every BUILDSYSTEM_TARGETS under <dir>.
function(_huayan_collect_targets DIR OUT)
    get_property(_subs DIRECTORY "${DIR}" PROPERTY SUBDIRECTORIES)
    get_property(_tgts DIRECTORY "${DIR}" PROPERTY BUILDSYSTEM_TARGETS)
    set(_result ${_tgts})
    foreach(_s ${_subs})
        _huayan_collect_targets("${_s}" _child)
        list(APPEND _result ${_child})
    endforeach()
    set(${OUT} ${_result} PARENT_SCOPE)
endfunction()

# _huayan_target_uses_qt(<target> <out-var>)
# TRUE when the target directly links a Qt library or enables AUTOMOC/UIC/RCC.
function(_huayan_target_uses_qt TARGET OUT)
    if(NOT TARGET ${TARGET})
        set(${OUT} FALSE PARENT_SCOPE)
        return()
    endif()
    set(_uses FALSE)
    get_target_property(_libs ${TARGET} LINK_LIBRARIES)
    if(_libs)
        foreach(_l ${_libs})
            if(_l MATCHES "^Qt[56]::" OR _l MATCHES "^Qt[56]")
                set(_uses TRUE)
            endif()
        endforeach()
    endif()
    foreach(_prop AUTOMOC AUTOUIC AUTORCC)
        get_target_property(_v ${TARGET} ${_prop})
        if(_v)
            set(_uses TRUE)
        endif()
    endforeach()
    set(${OUT} ${_uses} PARENT_SCOPE)
endfunction()

# _huayan_closure_uses_qt(<target> <out-var> <seen>)
# TRUE when the target or any target it links (transitively) uses Qt.
function(_huayan_closure_uses_qt TARGET OUT SEEN)
    if(NOT TARGET ${TARGET})
        set(${OUT} FALSE PARENT_SCOPE)
        return()
    endif()
    list(FIND SEEN ${TARGET} _idx)
    if(_idx GREATER -1)
        set(${OUT} FALSE PARENT_SCOPE)
        return()
    endif()
    list(APPEND SEEN ${TARGET})
    _huayan_target_uses_qt(${TARGET} _direct)
    if(_direct)
        set(${OUT} TRUE PARENT_SCOPE)
        return()
    endif()
    get_target_property(_libs ${TARGET} LINK_LIBRARIES)
    set(_found FALSE)
    if(_libs)
        foreach(_l ${_libs})
            if(TARGET ${_l})
                _huayan_closure_uses_qt(${_l} _r "${SEEN}")
                if(_r)
                    set(_found TRUE)
                endif()
            endif()
        endforeach()
    endif()
    set(${OUT} ${_found} PARENT_SCOPE)
endfunction()

# huayan_enforce_qt_boundary()
# Run once after all add_subdirectory() calls. Performs the scope gate and the
# standard C++ link-closure gate described above.
function(huayan_enforce_qt_boundary)
    _huayan_collect_targets("${CMAKE_SOURCE_DIR}" _all)

    # (1) Scope-level Qt usage gate.
    if(DEFINED HUAYAN_SCOPE_QT_USAGE AND NOT HUAYAN_SCOPE_QT_USAGE STREQUAL "")
        set(_any_qt FALSE)
        foreach(_t ${_all})
            _huayan_target_uses_qt(${_t} _u)
            if(_u)
                set(_any_qt TRUE)
                break()
            endif()
        endforeach()

        if(HUAYAN_SCOPE_QT_USAGE STREQUAL "forbidden" AND _any_qt)
            message(FATAL_ERROR
                "Scope '${HUAYAN_SCOPE}' forbids Qt, but Qt-bearing targets were "
                "configured. Boundary violation.")
        endif()
        if(HUAYAN_SCOPE_QT_USAGE STREQUAL "required" AND NOT HUAYAN_HAS_QT)
            message(FATAL_ERROR
                "Scope '${HUAYAN_SCOPE}' requires Qt, but Qt was not found by "
                "find_package(Qt6).")
        endif()
    endif()

    # (2) Link-closure gate for standard C++ roots.
    foreach(_t ${_all})
        if(NOT TARGET ${_t})
            continue()
        endif()
        get_target_property(_src ${_t} SOURCE_DIR)
        if(NOT _src)
            continue()
        endif()
        huayan_is_under_stdcpp("${_src}" _is_std)
        if(NOT _is_std)
            continue()
        endif()
        _huayan_closure_uses_qt(${_t} _r "")
        if(_r)
            message(FATAL_ERROR
                "Standard C++ target '${_t}' (in ${_src}) transitively depends on "
                "Qt. Boundary violation.")
        endif()
    endforeach()

    message(STATUS "Huayan: Qt / standard C++ boundary check passed.")
endfunction()

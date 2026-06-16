# libmodbus dependency helper.
#
# Phase 1 helper only. Existing root CMake still adds third_party/libmodbus
# directly until a follow-up PR migrates that logic.

include_guard(GLOBAL)

function(huayan_resolve_libmodbus out_target)
    if(TARGET libmodbus)
        set(${out_target} libmodbus PARENT_SCOPE)
        return()
    endif()

    if(TARGET modbus)
        set(${out_target} modbus PARENT_SCOPE)
        return()
    endif()

    set(huayan_libmodbus_dir ${CMAKE_SOURCE_DIR}/third_party/libmodbus)
    if(EXISTS ${huayan_libmodbus_dir}/CMakeLists.txt)
        add_subdirectory(${huayan_libmodbus_dir} ${CMAKE_BINARY_DIR}/third_party/libmodbus)
        if(TARGET libmodbus)
            set(${out_target} libmodbus PARENT_SCOPE)
            return()
        endif()
        if(TARGET modbus)
            set(${out_target} modbus PARENT_SCOPE)
            return()
        endif()
    endif()

    message(FATAL_ERROR "libmodbus target was not found and third_party/libmodbus could not be resolved")
endfunction()

# PostgreSQL / libpq dependency helper.
#
# The helper centralizes libpq discovery variables. It does not change the
# current project-management service until that service is migrated in a
# follow-up PR.

include_guard(GLOBAL)

function(huayan_resolve_libpq out_include_dir out_library out_runtime_dir)
    find_package(PostgreSQL QUIET)

    if(PostgreSQL_FOUND)
        set(${out_include_dir} ${PostgreSQL_INCLUDE_DIRS} PARENT_SCOPE)
        set(${out_library} ${PostgreSQL_LIBRARIES} PARENT_SCOPE)
        set(${out_runtime_dir} "" PARENT_SCOPE)
        return()
    endif()

    if(NOT HUAYAN_LIBPQ_ROOT)
        message(FATAL_ERROR "PostgreSQL libpq was not found. Set HUAYAN_LIBPQ_ROOT for local/offline builds.")
    endif()

    set(huayan_libpq_include_dir ${HUAYAN_LIBPQ_ROOT}/usr/include/postgresql)
    set(huayan_libpq_library ${HUAYAN_LIBPQ_ROOT}/usr/lib/x86_64-linux-gnu/libpq.so)
    set(huayan_libpq_runtime_dir ${HUAYAN_LIBPQ_ROOT}/usr/lib/x86_64-linux-gnu)

    set(${out_include_dir} ${huayan_libpq_include_dir} PARENT_SCOPE)
    set(${out_library} ${huayan_libpq_library} PARENT_SCOPE)
    set(${out_runtime_dir} ${huayan_libpq_runtime_dir} PARENT_SCOPE)
endfunction()

# Huayan Protobuf dependency helper.
#
# This helper is intentionally offline-safe: it never downloads Protobuf.
# Callers can decide whether a missing Protobuf installation should disable
# protobuf-backed features or fail the build.

function(huayan_resolve_protobuf out_found)
    find_package(Protobuf QUIET)
    if(Protobuf_FOUND)
        set(${out_found} TRUE PARENT_SCOPE)
    else()
        set(${out_found} FALSE PARENT_SCOPE)
    endif()
endfunction()

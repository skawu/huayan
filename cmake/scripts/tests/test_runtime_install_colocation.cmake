# S0 install-smoke negative/positive oracle: a complete bundle must be
# co-located beside the SAME installed HuayanRuntime executable.
cmake_minimum_required(VERSION 3.22)

if(NOT DEFINED HUAYAN_ROOT)
    message(FATAL_ERROR "HUAYAN_ROOT is required")
endif()
include("${HUAYAN_ROOT}/cmake/scope-targets.cmake")
include("${HUAYAN_ROOT}/cmake/scripts/HuayanSmoke.cmake")

set(_fixture "${CMAKE_CURRENT_BINARY_DIR}/huayan-s0-install-colocation-fixture")

function(_reset_fixture)
    file(REMOVE_RECURSE "${_fixture}")
    file(MAKE_DIRECTORY "${_fixture}")
endfunction()

function(_put _relative)
    get_filename_component(_parent "${_fixture}/${_relative}" DIRECTORY)
    file(MAKE_DIRECTORY "${_parent}")
    file(WRITE "${_fixture}/${_relative}" "")
endfunction()

function(_expect_smoke _expected _case)
    huayan_smoke_install("${_fixture}" "runtime-minimal" _actual)
    if(_expected AND NOT _actual)
        message(FATAL_ERROR "[FAIL] ${_case}: complete S0 co-location rejected")
    endif()
    if(NOT _expected AND _actual)
        message(FATAL_ERROR "[FAIL] ${_case}: dispersed/incomplete S0 falsely accepted")
    endif()
endfunction()

# Both executables and both fixture files exist; none shares one Runtime bin/.
# The former broad filename search incorrectly considered this installation PASS.
_reset_fixture()
_put("app/bin/HuayanRuntime.exe")
_put("engine/bin/hy-service-runtime-engine.exe")
_put("assets/bin/trialbundle/reference-pump/manifest.json")
_put("assets/bin/trialbundle/reference-pump/runtime-snapshot.json")
_expect_smoke(FALSE "dispersed executables and fixture")

# A colocated engine is insufficient if the pump assets are on another bin/.
_reset_fixture()
_put("app/bin/HuayanRuntime.exe")
_put("app/bin/hy-service-runtime-engine.exe")
_put("assets/bin/trialbundle/reference-pump/manifest.json")
_put("assets/bin/trialbundle/reference-pump/runtime-snapshot.json")
_expect_smoke(FALSE "pump assets outside runtime bin")

# Both assets must exist together next to the Runtime and engine.
_reset_fixture()
_put("app/bin/HuayanRuntime.exe")
_put("app/bin/hy-service-runtime-engine.exe")
_put("app/bin/trialbundle/reference-pump/manifest.json")
_expect_smoke(FALSE "incomplete co-located pump fixture")

# Canonical install root: one valid Windows-style runtime bin/ is acceptable.
_reset_fixture()
_put("bin/HuayanRuntime.exe")
_put("bin/hy-service-runtime-engine.exe")
_put("bin/trialbundle/reference-pump/manifest.json")
_put("bin/trialbundle/reference-pump/runtime-snapshot.json")
_expect_smoke(TRUE "canonical runtime bin")

# CPack may wrap the same valid bin/ inside a product root; keep it supported.
_reset_fixture()
_put("wrapped/product/bin/HuayanRuntime.exe")
_put("wrapped/product/bin/hy-service-runtime-engine.exe")
_put("wrapped/product/bin/trialbundle/reference-pump/manifest.json")
_put("wrapped/product/bin/trialbundle/reference-pump/runtime-snapshot.json")
_expect_smoke(TRUE "wrapped runtime bin")

file(REMOVE_RECURSE "${_fixture}")
message(NOTICE "[OK] S0 install-smoke co-location contract")

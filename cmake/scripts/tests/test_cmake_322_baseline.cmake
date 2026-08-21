cmake_minimum_required(VERSION 3.22)

if(NOT DEFINED HUAYAN_ROOT OR HUAYAN_ROOT STREQUAL "")
    message(FATAL_ERROR "HUAYAN_ROOT is required")
endif()

set(_presets "${HUAYAN_ROOT}/CMakePresets.json")
set(_dispatcher "${HUAYAN_ROOT}/cmake/scripts/HuayanBuild.cmake")
set(_doctor "${HUAYAN_ROOT}/cmake/scripts/HuayanDoctor.cmake")
set(_entry "${HUAYAN_ROOT}/build.cmd")
set(_root_cmake "${HUAYAN_ROOT}/CMakeLists.txt")

foreach(_file IN ITEMS "${_presets}" "${_dispatcher}" "${_doctor}" "${_entry}" "${_root_cmake}")
    if(NOT EXISTS "${_file}")
        message(FATAL_ERROR "required build baseline file missing: ${_file}")
    endif()
endforeach()

# CMake 3.22 can consume CMakePresets schema v3. Newer-only fields are deliberately
# excluded so Ubuntu 22.04's distro CMake can parse the repository without a toolchain download.
file(READ "${_presets}" _preset_text)
string(JSON _preset_version ERROR_VARIABLE _json_error GET "${_preset_text}" version)
if(_json_error)
    message(FATAL_ERROR "CMakePresets.json is not valid JSON: ${_json_error}")
endif()
if(NOT _preset_version EQUAL 3)
    message(FATAL_ERROR "CMakePresets.json must stay on schema v3 for CMake 3.22 compatibility; got v${_preset_version}")
endif()

string(JSON _min_major GET "${_preset_text}" cmakeMinimumRequired major)
string(JSON _min_minor GET "${_preset_text}" cmakeMinimumRequired minor)
if(NOT _min_major EQUAL 3 OR NOT _min_minor EQUAL 22)
    message(FATAL_ERROR "CMakePresets minimum must be 3.22; got ${_min_major}.${_min_minor}")
endif()

foreach(_forbidden IN ITEMS "\"include\"" "\"packagePresets\"" "\"workflowPresets\"")
    string(FIND "${_preset_text}" "${_forbidden}" _found)
    if(NOT _found EQUAL -1)
        message(FATAL_ERROR "CMakePresets contains CMake >3.22-only field: ${_forbidden}")
    endif()
endforeach()

file(READ "${_root_cmake}" _root_cmake_text)
if(NOT _root_cmake_text MATCHES "cmake_minimum_required\\(VERSION 3\\.22\\)")
    message(FATAL_ERROR "root CMakeLists.txt minimum must remain 3.22")
endif()

file(READ "${_dispatcher}" _dispatcher_text)
if(NOT _dispatcher_text MATCHES "cmake_minimum_required\\(VERSION 3\\.22\\)")
    message(FATAL_ERROR "HuayanBuild.cmake minimum must be 3.22")
endif()
if(_dispatcher_text MATCHES "CMake 3\\.25|VERSION_LESS \"3\\.25\"")
    message(FATAL_ERROR "HuayanBuild.cmake still contains the retired 3.25 minimum")
endif()

file(READ "${_doctor}" _doctor_text)
if(NOT _doctor_text MATCHES "HUAYAN_MINIMUM_CMAKE_VERSION \"3\\.22\"")
    message(FATAL_ERROR "HuayanDoctor.cmake minimum must remain 3.22")
endif()
if(_doctor_text MATCHES "HUAYAN_MINIMUM_CMAKE_VERSION \"3\\.25\"")
    message(FATAL_ERROR "HuayanDoctor.cmake still contains the retired 3.25 minimum")
endif()

file(READ "${_entry}" _entry_text)
if(_entry_text MATCHES "CMake 3\\.25")
    message(FATAL_ERROR "build.cmd still tells developers to install CMake 3.25")
endif()

# Every native build-system script test must itself be runnable on the minimum baseline.
# A single test that declares 3.25 would make Ubuntu 22.04 validation self-contradictory.
file(GLOB _script_tests "${HUAYAN_ROOT}/cmake/scripts/tests/*.cmake")
foreach(_test IN LISTS _script_tests)
    file(READ "${_test}" _test_text)
    string(REGEX MATCH "cmake_minimum_required\\(VERSION ([0-9]+\\.[0-9]+)\\)" _minimum_match "${_test_text}")
    if(_minimum_match)
        set(_minimum "${CMAKE_MATCH_1}")
        if(_minimum VERSION_GREATER "3.22")
            file(RELATIVE_PATH _test_rel "${HUAYAN_ROOT}" "${_test}")
            message(FATAL_ERROR "${_test_rel} raises native script-test minimum to ${_minimum}; maximum allowed is 3.22")
        endif()
    endif()
endforeach()

# Removed v6 split preset files must not reappear as a second preset source of truth.
foreach(_legacy IN ITEMS
        "${HUAYAN_ROOT}/cmake/presets/common.json"
        "${HUAYAN_ROOT}/cmake/presets/platforms.json"
        "${HUAYAN_ROOT}/cmake/presets/scopes.json")
    if(EXISTS "${_legacy}")
        message(FATAL_ERROR "retired CMakePresets v6 split file reappeared: ${_legacy}")
    endif()
endforeach()

message(STATUS "Huayan Ubuntu 22.04 / CMake 3.22 baseline guard: PASS")

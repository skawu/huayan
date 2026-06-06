# Huayan SDK v1.0.0 — CMake build
cmake_minimum_required(VERSION 3.27)
project(huayan-sdk VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find nlohmann_json (required)
find_package(nlohmann_json 3.11 QUIET)
if(NOT nlohmann_json_FOUND)
    include(FetchContent)
    FetchContent_Declare(json
        GIT_REPOSITORY https://github.com/nlohmann/json.git
        GIT_TAG v3.11.3)
    FetchContent_MakeAvailable(json)
endif()

# SDK is header-only by default (use HUAYAN_SDK_IMPLEMENTATION for single-header mode)
add_library(huayan-sdk INTERFACE)
add_library(huayan::sdk ALIAS huayan-sdk)

target_include_directories(huayan-sdk INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(huayan-sdk INTERFACE nlohmann_json::nlohmann_json)

# SDK test (compilation check only — requires running services)
add_executable(huayan-sdk-test huayan.hpp)
set_target_properties(huayan-sdk-test PROPERTIES
    EXCLUDE_FROM_ALL TRUE
    EXCLUDE_FROM_DEFAULT_BUILD TRUE)

# Build examples as separate targets
add_subdirectory(examples)

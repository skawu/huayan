# Product version authority regression for #2727.
cmake_minimum_required(VERSION 3.22)

include("${HUAYAN_ROOT}/cmake/scripts/HuayanScriptUtils.cmake")

huayan_product_version(_current)
if(NOT _current STREQUAL "0.0.0.0")
    message(FATAL_ERROR "current product version mismatch: '${_current}'")
endif()

set(_fixture "${CMAKE_CURRENT_BINARY_DIR}/product-version-fixture")
file(MAKE_DIRECTORY "${_fixture}")
file(WRITE "${_fixture}/CMakeLists.txt"
     "project(HuayanSCADA VERSION 0.1.2.3 LANGUAGES CXX)\n")
set(HUAYAN_ROOT "${_fixture}")
huayan_product_version(_configured)
if(NOT _configured STREQUAL "0.1.2.3")
    message(FATAL_ERROR "configured product version mismatch: '${_configured}'")
endif()

message(STATUS "product-version authority regression passed: current=${_current}; configured=${_configured}")

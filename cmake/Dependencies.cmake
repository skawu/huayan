# Huayan central dependency entry.
#
# Phase 1 goal:
# - provide a single include point for dependency policy;
# - keep existing per-module dependency logic compatible;
# - prepare later PRs to migrate runtime/services/gateways incrementally.

include_guard(GLOBAL)

include(${CMAKE_CURRENT_LIST_DIR}/dependencies/DependencyOptions.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/dependencies/PahoMqtt.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/dependencies/Spdlog.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/dependencies/PostgreSQL.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/dependencies/LibModbus.cmake)

set(HUAYAN_DEPENDENCY_ENTRY_READY ON CACHE INTERNAL "Huayan central dependency entry has been loaded")

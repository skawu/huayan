# Huayan Project Management Service (V0.4.2.0)
# Standalone C++20 service with PostgreSQL persistence via libpq.
# Uses cpp-httplib (header-only) for HTTP server via FetchContent.

cmake_minimum_required(VERSION 3.22)

# ── cpp-httplib (header-only HTTP library) ─────────────────────
include(FetchContent)
FetchContent_Declare(cpp_httplib
    GIT_REPOSITORY https://github.com/yhirose/cpp-httplib.git
    GIT_TAG v0.18.0
)
set(HTTPLIB_USE_NON_POSIX_STRERROR ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(cpp_httplib)

# ── libpq (PostgreSQL C client library, static) ────────────────
set(LIBPQ_ROOT /tmp/libpq-install)
set(LIBPQ_INCLUDE_DIR ${LIBPQ_ROOT}/usr/include/postgresql)
set(LIBPQ_LIBRARY ${LIBPQ_ROOT}/usr/lib/x86_64-linux-gnu/libpq.so)

# ── spdlog (structured JSON logging) ──────────────────────────
include(FetchContent)
FetchContent_Declare(spdlog
    GIT_REPOSITORY https://github.com/gabime/spdlog.git
    GIT_TAG v1.15.0
)
FetchContent_MakeAvailable(spdlog)

# ── huayan_project_service executable ──────────────────────────
add_executable(huayan_project_service
    src/main.cpp
    src/Database.cpp
    src/ProjectService.cpp
    src/VersionService.cpp
    src/ApiRouter.cpp
)

target_include_directories(huayan_project_service PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${cpp_httplib_SOURCE_DIR}
    ${LIBPQ_INCLUDE_DIR}
)

target_link_libraries(huayan_project_service PRIVATE
    ${LIBPQ_LIBRARY}
    spdlog::spdlog
    pthread
    dl
    m
)

# Set rpath so libpq.so can be found at runtime
set_target_properties(huayan_project_service PROPERTIES
    INSTALL_RPATH "${LIBPQ_ROOT}/usr/lib/x86_64-linux-gnu"
    BUILD_RPATH "${LIBPQ_ROOT}/usr/lib/x86_64-linux-gnu"
)

target_compile_features(huayan_project_service PRIVATE cxx_std_20)

# Install to standard bin directory
install(TARGETS huayan_project_service RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

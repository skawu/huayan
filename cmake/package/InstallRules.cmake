# ============================================================================
# Huayan repository-level install rules — single source of truth for packaging.
#
# Every artifact that reaches an end-user package is installed through a CMake
# `install()` rule: target rules live next to their targets, and the
# repository-level (non-target) rules live here. CPack (see Packaging.cmake)
# only packages what `cmake --install` produces; it never copies files on its
# own. Keep this file the canonical home for repository-level install rules so
# the install tree is the sole, auditable source for packaged artifacts.
#
# IMPORTANT: this file is `include()`d from the root CMakeLists, so
# `CMAKE_CURRENT_SOURCE_DIR` points at `cmake/package/`. All repository-relative
# paths below use `CMAKE_SOURCE_DIR` (the top-level project) on purpose.
# ============================================================================

# ── Windows Qt Quick deploy libraries (official Qt, guarded by HUAYAN_HAS_QT) ──
# The per-app windeployqt step (qt_generate_deploy_script, see QtDeploy.cmake)
# already copies the Qt runtime. This explicit list covers the Quick style
# plugins that the generic deploy sometimes misses on Windows. No-op on non-Qt
# builds and on non-Windows hosts.
if(HUAYAN_HAS_QT AND WIN32 AND HUAYAN_WINDOWS_QT_QUICK_DEPLOY_LIBRARIES)
    install(
        FILES ${HUAYAN_WINDOWS_QT_QUICK_DEPLOY_LIBRARIES}
        DESTINATION ${CMAKE_INSTALL_BINDIR}
    )
endif()

# ── V1 example projects ────────────────────────────────────────────────────
# Authored in the repo; guarded so a minimal checkout without examples still
# installs cleanly.
if(EXISTS "${CMAKE_SOURCE_DIR}/examples/projects/v1")
    install(
        DIRECTORY "${CMAKE_SOURCE_DIR}/examples/projects/v1"
        DESTINATION "examples/projects"
    )
endif()

# ── User docs (authored separately; may be absent in minimal checkouts) ────
# Never fail the install when these docs are missing.
set(_huayan_user_docs "")
foreach(_doc
        "${CMAKE_SOURCE_DIR}/docs/user/sample-projects-v1.md"
        "${CMAKE_SOURCE_DIR}/docs/user/quick-start-from-package-v1.md"
        "${CMAKE_SOURCE_DIR}/docs/user/first-hour-experience-v1.md")
    if(EXISTS "${_doc}")
        list(APPEND _huayan_user_docs "${_doc}")
    endif()
endforeach()

if(_huayan_user_docs)
    install(FILES ${_huayan_user_docs} DESTINATION "docs/user")
endif()
if(EXISTS "${CMAKE_SOURCE_DIR}/docs/user/quick-start-from-package-v1.md")
    install(
        FILES "${CMAKE_SOURCE_DIR}/docs/user/quick-start-from-package-v1.md"
        DESTINATION "."
        RENAME "README_CN.md"
    )
endif()

# ============================================================================
# Huayan CPack packaging — the ONLY place CPack variables are configured.
#
# `include(CPack)` MUST come last: it reads every `install()` rule defined so
# far (target rules, per-app rules and InstallRules.cmake) and turns the
# install tree into native packages. Do not set CPACK_* variables anywhere
# else. CMake install is the single source of truth; CPack only packages it.
# ============================================================================

set(CPACK_PACKAGE_NAME "Huayan")
set(CPACK_PACKAGE_VENDOR "Huayan")
set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
set(CPACK_PACKAGE_INSTALL_DIRECTORY "Huayan")
set(CPACK_PACKAGE_CHECKSUM SHA256)
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_SOURCE_DIR}/LICENSE")

if(WIN32)
    # NSIS 安装包只有在宿主机确实存在 makensis 时才启用；否则 CPack 会在
    # ZIP 已成功生成后因 NSIS 初始化失败而整体报错。ZIP 是 Windows 的
    # 基线制品，NSIS 是可选增强。迁移自 #1117 的 MSVC 流水线 CPack NSIS 漂移修复。
    set(CPACK_GENERATOR "ZIP")
    find_program(HUAYAN_MAKENSIS_EXECUTABLE makensis)
    if(HUAYAN_MAKENSIS_EXECUTABLE)
        list(APPEND CPACK_GENERATOR "NSIS")
        set(CPACK_NSIS_DISPLAY_NAME "Huayan")
        set(CPACK_NSIS_PACKAGE_NAME "Huayan")
        set(CPACK_NSIS_CONTACT "Huayan Team")
        set(CPACK_NSIS_ENABLE_UNINSTALL_BEFORE_INSTALL ON)
        set(CPACK_NSIS_MODIFY_PATH OFF)
        # Keep the (optional) NSIS installer/uninstaller icon consistent with the app icon.
        set(CPACK_NSIS_MUI_ICON "${CMAKE_SOURCE_DIR}/apps/designer/huayan-designer.ico")
        set(CPACK_NSIS_MUI_UNIICON "${CMAKE_SOURCE_DIR}/apps/designer/huayan-designer.ico")
    else()
        message(STATUS "Huayan packaging: 未找到 makensis，跳过 NSIS 生成器（仅 ZIP）。")
    endif()
elseif(UNIX AND NOT APPLE)
    set(CPACK_GENERATOR "DEB;TGZ")
    set(CPACK_DEBIAN_PACKAGE_MAINTAINER "Huayan Team")
    set(CPACK_DEBIAN_PACKAGE_SECTION "devel")
    set(CPACK_DEBIAN_PACKAGE_PRIORITY "optional")
    set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS OFF)
endif()

include(CPack)

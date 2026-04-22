cmake_minimum_required(VERSION 3.22)
project(HuayanSCADA VERSION 1.0.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(GNUInstallDirs)

# 默认安装前缀收口到构建目录内，避免未显式指定时落到系统目录。
if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
    set(CMAKE_INSTALL_PREFIX "${CMAKE_BINARY_DIR}/install" CACHE PATH "Huayan 默认安装目录" FORCE)
endif()

find_package(Qt6 6.8 REQUIRED COMPONENTS
    Core Quick QuickControls2 Network Sql Charts
)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

add_subdirectory(shared)
add_subdirectory(designer)
add_subdirectory(runtime)

set(CPACK_PACKAGE_NAME "HuayanSCADA")
set(CPACK_PACKAGE_VENDOR "Huayan")
set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
set(CPACK_PACKAGE_INSTALL_DIRECTORY "HuayanSCADA")
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE")

if(WIN32)
    set(CPACK_GENERATOR "ZIP;NSIS")
    # 安装器骨架：先落 NSIS 配置主线，后续再继续补完整安装器细节。
    set(CPACK_NSIS_DISPLAY_NAME "Huayan SCADA")
    set(CPACK_NSIS_PACKAGE_NAME "Huayan SCADA")
    set(CPACK_NSIS_CONTACT "Huayan Team")
    set(CPACK_NSIS_ENABLE_UNINSTALL_BEFORE_INSTALL ON)
    set(CPACK_NSIS_MODIFY_PATH OFF)
elseif(UNIX AND NOT APPLE)
    set(CPACK_GENERATOR "TGZ")
endif()

include(CPack)

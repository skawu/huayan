cmake_minimum_required(VERSION 3.22)
project(HuayanSCADA VERSION 2.0.0 LANGUAGES CXX)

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
    set(CPACK_GENERATOR "ZIP")
elseif(UNIX AND NOT APPLE)
    set(CPACK_GENERATOR "TGZ")
endif()

include(CPack)

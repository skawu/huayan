cmake_minimum_required(VERSION 3.22)
project(HuayanSCADA VERSION 1.0.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(GNUInstallDirs)

# 默认安装前缀收口到构建目录内，避免未显式指定时落到系统目录。
if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
    set(CMAKE_INSTALL_PREFIX "${CMAKE_CURRENT_BINARY_DIR}/install" CACHE PATH "Huayan 默认安装目录" FORCE)
endif()

# 确保使用绝对路径
get_filename_component(CMAKE_INSTALL_PREFIX "${CMAKE_INSTALL_PREFIX}" ABSOLUTE CACHE)

find_package(Qt6 6.8 REQUIRED COMPONENTS
    Core Quick QuickControls2 Network Sql Charts Test
)

include(CTest)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

add_subdirectory(shared)
add_subdirectory(designer)
add_subdirectory(runtime)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()

# V1 正式样例与用户说明进入安装/打包产物，保证开箱即用。
install(
    DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/examples/projects/v1"
    DESTINATION "examples/projects"
)

install(
    FILES
        "${CMAKE_CURRENT_SOURCE_DIR}/docs/user/sample-projects-v1.md"
        "${CMAKE_CURRENT_SOURCE_DIR}/docs/user/quick-start-from-package-v1.md"
        "${CMAKE_CURRENT_SOURCE_DIR}/docs/user/first-hour-experience-v1.md"
    DESTINATION "docs/user"
)

install(
    FILES "${CMAKE_CURRENT_SOURCE_DIR}/docs/user/quick-start-from-package-v1.md"
    DESTINATION "."
    RENAME "README_CN.md"
)




if(WIN32)
    set(HUAYAN_D3D_HELPER_SEARCH_ROOTS
        "C:/Program Files/Microsoft VS Code"
        "C:/Program Files/Trae CN"
    )

    foreach(_huayan_d3d_file IN ITEMS dxcompiler.dll dxil.dll)
        set(_huayan_d3d_source "")
        foreach(_huayan_d3d_root IN LISTS HUAYAN_D3D_HELPER_SEARCH_ROOTS)
            file(GLOB_RECURSE _huayan_d3d_matches "${_huayan_d3d_root}/*/${_huayan_d3d_file}")
            if(NOT _huayan_d3d_matches)
                file(GLOB _huayan_d3d_matches "${_huayan_d3d_root}/${_huayan_d3d_file}")
            endif()
            list(LENGTH _huayan_d3d_matches _huayan_d3d_count)
            if(_huayan_d3d_count GREATER 0)
                list(GET _huayan_d3d_matches 0 _huayan_d3d_source)
                break()
            endif()
        endforeach()

        if(_huayan_d3d_source)
            install(FILES "${_huayan_d3d_source}" DESTINATION ${CMAKE_INSTALL_BINDIR})
        else()
            message(WARNING "Huayan did not find ${_huayan_d3d_file}; visible Qt Quick launch may still depend on external deployment.")
        endif()
    endforeach()
endif()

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

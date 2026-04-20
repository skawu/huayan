cmake_minimum_required(VERSION 3.16)
project(HuayanDesigner LANGUAGES CXX)

if(DEFINED ENV{QTDIR})
    set(CMAKE_PREFIX_PATH "$ENV{QTDIR}")
endif()

include(GNUInstallDirs)

find_package(Qt6 6.8 REQUIRED COMPONENTS
    Core Quick QuickControls2 QuickDialogs2 Network
)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

qt_add_executable(SCADADesigner
    src/designer_entry.cpp
    src/projectdocumentcontroller.cpp
    src/projectdocumentcontroller.h
    ../resources.qrc
)

target_include_directories(SCADADesigner
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

set_target_properties(SCADADesigner PROPERTIES
    WIN32_EXECUTABLE TRUE
)

target_link_libraries(SCADADesigner PRIVATE
    Qt6::Core
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::QuickDialogs2
    Qt6::Network
    HuayanShared
)

install(TARGETS SCADADesigner
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    BUNDLE DESTINATION .
)

qt_generate_deploy_qml_app_script(
    TARGET SCADADesigner
    OUTPUT_SCRIPT designer_deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)

install(SCRIPT ${designer_deploy_script})

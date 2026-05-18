include("/home/hdzk/workspace/scada/huayan/build/.qt/QtDeploySupport.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/SCADARuntime-plugins.cmake" OPTIONAL)
set(__QT_DEPLOY_I18N_CATALOGS "qtbase;qtdeclarative;qtdeclarative;qtdeclarative;qtdeclarative;qtdeclarative;qtdeclarative;qtdeclarative;qtdeclarative;qtdeclarative;qtdeclarative;qtdeclarative;qtdeclarative;qtdeclarative;qtdeclarative")

set(_huayan_deploy_tool_options "")
if(__QT_DEPLOY_SYSTEM_NAME STREQUAL "Windows")
    list(APPEND _huayan_deploy_tool_options
        --qmldir [[/home/hdzk/workspace/scada/huayan/runtime/qml]]
        --qmldir [[/home/hdzk/workspace/scada/huayan/runtime/templates]]
        --qmldir [[/home/hdzk/workspace/scada/huayan/runtime/../shared/qml]]
    )
endif()

qt_deploy_runtime_dependencies(
    EXECUTABLE /home/hdzk/workspace/scada/huayan/build/bin/SCADARuntime
    PLUGINS_DIR .
    QML_DIR qml
    GENERATE_QT_CONF
    DEPLOY_TOOL_OPTIONS 
)

qt_deploy_qml_imports(
    TARGET SCADARuntime
    QML_DIR qml
    PLUGINS_DIR .
)

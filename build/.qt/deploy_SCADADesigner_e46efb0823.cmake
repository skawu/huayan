include("/home/hdzk/workspace/scada/huayan/build/.qt/QtDeploySupport.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/SCADADesigner-plugins.cmake" OPTIONAL)
set(__QT_DEPLOY_I18N_CATALOGS "qtbase;qtdeclarative;qtdeclarative;qtdeclarative;qtdeclarative;qtdeclarative;qtdeclarative;qtdeclarative;qtdeclarative;qtdeclarative;qtdeclarative;qtdeclarative;qtdeclarative;qtdeclarative;qtdeclarative")

set(_huayan_deploy_tool_options "")
if(__QT_DEPLOY_SYSTEM_NAME STREQUAL "Windows")
    list(APPEND _huayan_deploy_tool_options
        --qmldir [[/home/hdzk/workspace/scada/huayan/designer/qml]]
        --qmldir [[/home/hdzk/workspace/scada/huayan/designer/../shared/qml]]
    )
endif()

qt_deploy_runtime_dependencies(
    EXECUTABLE /home/hdzk/workspace/scada/huayan/build/bin/SCADADesigner
    PLUGINS_DIR .
    QML_DIR qml
    GENERATE_QT_CONF
    DEPLOY_TOOL_OPTIONS 
)

qt_deploy_qml_imports(
    TARGET SCADADesigner
    QML_DIR qml
    PLUGINS_DIR .
)

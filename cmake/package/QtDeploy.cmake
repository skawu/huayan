# ============================================================================
# Huayan Qt 6 official application deployment.
#
# This is the single, sanctioned way Qt runtime dependencies (DLLs, plugins,
# QML imports, qt.conf) reach the install tree. It wraps the Qt6Deployment
# module (qt_generate_deploy_script / qt_deploy_runtime_dependencies /
# qt_deploy_qml_imports) which front-ends windeployqt / macdeployqt. Do NOT
# copy Qt libraries by hand: use huayan_deploy_qt_app() for every Qt executable
# so the deploy contract stays in one place.
#
# The function is a no-op on builds without Qt (e.g. backend-local /
# gateway-dev scopes), so it is safe to call unconditionally from any app that
# may be built under a Qt scope. The function body only touches Qt deploy
# commands when HUAYAN_HAS_QT is true.
#
# The if(NOT COMMAND ...) guard makes this file safe to include more than once.
# ============================================================================

if(NOT COMMAND huayan_deploy_qt_app)
    function(huayan_deploy_qt_app)
        set(options "")
        set(oneValueArgs TARGET)
        set(multiValueArgs QML_DIRS)
        cmake_parse_arguments(HUAYAN_DEPLOY "${options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN})

        if(NOT HUAYAN_HAS_QT)
            # No Qt in this build (e.g. backend-local / gateway-dev scope): nothing to deploy.
            return()
        endif()

        # On Windows, windeployqt needs the QML import roots to resolve imports.
        # On Linux there is no windeployqt, so the options are simply unused there.
        set(_huayan_deploy_tool_options "")
        if(WIN32)
            foreach(_qml_dir ${HUAYAN_DEPLOY_QML_DIRS})
                string(APPEND _huayan_deploy_tool_options " --qmldir [[${_qml_dir}]]")
            endforeach()
        endif()

        # OUTPUT_SCRIPT 接收的是"变量名"，生成的脚本路径写入该变量，
        # 因此 install(SCRIPT ...) 必须对该变量名再解引用一次。
        set(_huayan_deploy_script_var "${HUAYAN_DEPLOY_TARGET}_deploy_script")

        qt_generate_deploy_script(
            TARGET ${HUAYAN_DEPLOY_TARGET}
            OUTPUT_SCRIPT ${_huayan_deploy_script_var}
            CONTENT "
qt_deploy_runtime_dependencies(
    EXECUTABLE $<TARGET_FILE:${HUAYAN_DEPLOY_TARGET}>
    PLUGINS_DIR .
    QML_DIR qml
    GENERATE_QT_CONF
    DEPLOY_TOOL_OPTIONS ${_huayan_deploy_tool_options}
)

qt_deploy_qml_imports(
    TARGET ${HUAYAN_DEPLOY_TARGET}
    QML_DIR qml
    PLUGINS_DIR .
)
"
        )
        install(SCRIPT "${${_huayan_deploy_script_var}}")

        # The Runtime must be runnable headless (-platform offscreen) for CI,
        # selftest (test_runtime_package_vertical) and edge scenarios, not only on a
        # visible desktop. windeployqt only bundles the default qwindows plugin, so
        # copy the offscreen platform plugin explicitly from the Qt installation.
        get_filename_component(_huayan_qt_plugins_dir "${Qt6_DIR}/../../../plugins" ABSOLUTE)
        if(CMAKE_BUILD_TYPE STREQUAL "Debug")
            set(_huayan_offscreen_plugin "${_huayan_qt_plugins_dir}/platforms/qoffscreend.dll")
        else()
            set(_huayan_offscreen_plugin "${_huayan_qt_plugins_dir}/platforms/qoffscreen.dll")
        endif()
        if(EXISTS "${_huayan_offscreen_plugin}")
            install(FILES "${_huayan_offscreen_plugin}" DESTINATION bin/platforms)
        endif()
    endfunction()
endif()

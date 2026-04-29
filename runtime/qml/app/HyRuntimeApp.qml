pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Window
import QtQuick.Controls

/**
 * @file HyRuntimeApp.qml
 * @brief Huayan SCADA Runtime 顶层应用入口
 *
 * 状态机管理 Runtime 启动生命周期：
 *   welcome  →  loading  →  running
 *                              ↓
 *                           error
 *
 * - welcome:  无参数启动时显示欢迎页/工程选择器
 * - loading:  加载 .hy 工程文件时显示加载中
 * - running:  主界面 HyRuntimeWindow 正常运行
 * - error:    QML 加载失败或工程加载失败时显示错误页
 */

ApplicationWindow {
    id: root
    title: "Huayan SCADA Runtime"
    width: 1280
    height: 800
    visible: true
    color: "#081119"
    flags: Qt.Window

    // ============================================================
    // 状态枚举
    // ============================================================
    enum State {
        Welcome,
        Loading,
        Running,
        Error
    }

    property int appState: RuntimeApp.State.Welcome
    property string errorMessage: ""
    property var projectDocument: typeof projectDocument !== "undefined" ? projectDocument : ({})

    // ============================================================
    // 状态切换
    // ============================================================
    function enterWelcome() {
        appState = RuntimeApp.State.Welcome
        errorMessage = ""
    }

    function enterLoading() {
        appState = RuntimeApp.State.Loading
        errorMessage = ""
    }

    function enterRunning() {
        appState = RuntimeApp.State.Running
        errorMessage = ""
    }

    function enterError(msg) {
        appState = RuntimeApp.State.Error
        errorMessage = msg || "Unknown error"
        console.warn("RuntimeApp entered error state:", errorMessage)
    }

    // ============================================================
    // 初始化 — 根据 projectDocument 决定初始状态
    // ============================================================
    Component.onCompleted: {
        var hasProject = false
        try {
            hasProject = !!(projectDocument && projectDocument.project &&
                           projectDocument.project.pages &&
                           projectDocument.project.pages.length > 0)
        } catch (e) {
            // projectDocument 可能未定义或格式异常
        }

        if (hasProject) {
            // 有工程文件 → 直接进入 running
            enterRunning()
        } else {
            // 无参数启动 → 进入 welcome，显示欢迎页
            enterWelcome()
        }
    }

    // ============================================================
    // Welcome 状态 — 欢迎页 / 工程选择器
    // ============================================================
    Rectangle {
        anchors.fill: parent
        visible: root.appState === RuntimeApp.State.Welcome
        color: "#081119"

        Column {
            anchors.centerIn: parent
            spacing: 24

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: "🏭"
                font.pixelSize: 64
            }

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: "Huayan SCADA Runtime"
                color: "#dbe8f2"
                font.pixelSize: 32
                font.bold: true
            }

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: "V1.0.0.0"
                color: "#7e97ac"
                font.pixelSize: 16
            }

            Rectangle {
                anchors.horizontalCenter: parent.horizontalCenter
                width: 200
                height: 1
                color: "#214767"
            }

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: "No project loaded."
                color: "#94afc3"
                font.pixelSize: 14
            }

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: "Use --project <file.hy> to load a project."
                color: "#7e97ac"
                font.pixelSize: 12
            }

            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                text: "Enter Preview Mode"
                onClicked: {
                    root.enterRunning()
                }
                background: Rectangle {
                    color: parent.pressed ? "#1a4a6a" : "#0d2a3a"
                    radius: 6
                    border.width: 1
                    border.color: "#2dc6ff"
                }
                contentItem: Text {
                    text: parent.text
                    color: "#dbe8f2"
                    font.pixelSize: 14
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }
        }
    }

    // ============================================================
    // Loading 状态 — 加载中
    // ============================================================
    Rectangle {
        anchors.fill: parent
        visible: root.appState === RuntimeApp.State.Loading
        color: "#081119"

        Column {
            anchors.centerIn: parent
            spacing: 16

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: "Loading project..."
                color: "#dbe8f2"
                font.pixelSize: 20
            }

            BusyIndicator {
                anchors.horizontalCenter: parent.horizontalCenter
                running: parent.visible
            }
        }
    }

    // ============================================================
    // Running 状态 — 主界面
    // ============================================================
    HyRuntimeWindow {
        id: runtimeWindow
        anchors.fill: parent
        visible: root.appState === RuntimeApp.State.Running
        projectDocument: root.projectDocument
    }

    // ============================================================
    // Error 状态 — 错误页
    // ============================================================
    Rectangle {
        anchors.fill: parent
        visible: root.appState === RuntimeApp.State.Error
        color: "#1a1a2e"

        ColumnLayout {
            anchors.centerIn: parent
            spacing: 20
            width: parent.width * 0.8

            Text {
                Layout.alignment: Qt.AlignHCenter
                text: "⚠️"
                font.pixelSize: 48
            }

            Text {
                Layout.alignment: Qt.AlignHCenter
                text: "Runtime Startup Error"
                font.pixelSize: 24
                font.bold: true
                color: "#ff6b6b"
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 1
                color: "#444466"
            }

            Text {
                Layout.alignment: Qt.AlignHCenter
                Layout.fillWidth: true
                text: root.errorMessage
                font.pixelSize: 14
                color: "#aabbcc"
                wrapMode: Text.WordWrap
                horizontalAlignment: Text.AlignHCenter
                lineHeight: 1.5
            }

            Button {
                Layout.alignment: Qt.AlignHCenter
                text: "Exit Application"
                onClicked: Qt.quit()
                background: Rectangle {
                    color: parent.pressed ? "#cc5555" : "#ff6b6b"
                    radius: 4
                }
                contentItem: Text {
                    text: parent.text
                    color: "white"
                    font.pixelSize: 14
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }
        }
    }
}

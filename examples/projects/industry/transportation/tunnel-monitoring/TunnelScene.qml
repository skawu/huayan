pragma ComponentBehavior: Bound

/*!
    \qmltype TunnelScene
    \brief Transportation tunnel environmental monitoring scene.

    Multi-page prototype scene for tunnel monitoring covering environmental sensors
    (CO/VI, visibility, wind speed), fire detection, traffic signals, and CCTV status
    across overview, process, and detail pages.

    Pages: Overview (P0) → Process (P1) → Detail (P2)
    Data source: mock/tunnel-scene.json
*/

import QtQuick
import "../../../../../shared/qml/components/base"
import "../../../../../shared/qml/components/display"
import "../../../../../shared/qml/components/alarm"
import "../../../../../shared/qml/components/equipment"
import "../../../../../shared/qml/components/process"
import "../../../../../shared/qml/components/video"
import "../../../../../shared/qml/components/state"
import "../../../../../apps/common/qml/scenegraph"

Item {
    id: root
    width: 640
    height: 600

    /* ----- Data model ----- */
    readonly property string sceneJsonPath: Qt.resolvedUrl("tunnel-scene.json")
    property int currentPage: 0  // 0=Overview, 1=Process, 2=Detail

    /* ----- Appearance ----- */
    // Background
    Rectangle {
        anchors.fill: parent
        color: "#2D2D2D"
    }

    /* ----- Data loading ----- */
    // SceneGraph components
    HySceneTemplate {
        id: sceneLoader
        onSceneLoaded: function(sceneId) {
            console.log("Scene loaded:", sceneId)
            statusText.text = "场景已加载: " + sceneId
        }
        onSceneError: function(msg) {
            console.error("Scene error:", msg)
            statusText.text = "场景错误: " + msg
        }
    }

    HySceneInstance {
        id: sceneInstance
        onInstanceReady: { console.log("Instance ready") }
    }

    HySceneDataBinder {
        id: dataBinder
    }

    HySceneRenderer {
        id: sceneRenderer
        onRenderComplete: {
            console.log("Render complete")
            statusText.text = "场景渲染完成"
        }
    }

    /* ----- Page navigation ----- */
    // ── Page Navigation ──
    Item {
        x: 30; y: 8
        width: 580; height: 28

        Row {
            spacing: 4
            Repeater {
                model: [
                    {label: "总览", page: 0},
                    {label: "子系统", page: 1},
                    {label: "设备详情", page: 2}
                ]
                delegate: Rectangle {
                    width: 80; height: 24; radius: 4
                    color: currentPage === modelData.page ? "#5a4a3a" : "#1a1a2e"
                    border.width: 1
                    border.color: currentPage === modelData.page ? "#8a7a5a" : "#2a3a55"

                    Text {
                        anchors.centerIn: parent
                        text: modelData.label
                        font.pixelSize: 11
                        color: currentPage === modelData.page ? "#FFFFFF" : "#9E9E9E"
                    }
                    MouseArea {
                        anchors.fill: parent
                        onClicked: currentPage = modelData.page
                    }
                }
            }
        }
    }

    // ══════════════════════════════════════════════════════════════
    // PAGE 0 — Overview (Tunnel cross-section + environment)
    // ══════════════════════════════════════════════════════════════
    TunnelOverviewPage {
        visible: currentPage === 0
    }

    // ══════════════════════════════════════════════════════════════
    // PAGE 1 — Subsystems (Fan groups, lighting, traffic signals)
    // ══════════════════════════════════════════════════════════════
    TunnelSubsystemsPage {
        visible: currentPage === 1
    }

    // ══════════════════════════════════════════════════════════════
    // PAGE 2 — Detail (FAS, DTS, traffic, equipment detail)
    // ══════════════════════════════════════════════════════════════
    TunnelDetailPage {
        visible: currentPage === 2
    }

    // ── Page indicator dots ──
    Row {
        anchors.bottom: parent.bottom
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottomMargin: 28
        spacing: 6

        Repeater {
            model: 3
            delegate: Rectangle {
                width: 8; height: 8; radius: 4
                color: currentPage === index ? "#8a7a5a" : "#3a3a3a"
                border.width: 1
                border.color: currentPage === index ? "#b09a7a" : "#555555"
            }
        }
    }

    /* ----- Status bar ----- */
    // Status bar
    Rectangle {
        anchors.bottom: parent.bottom
        anchors.horizontalCenter: parent.horizontalCenter
        width: 300; height: 24
        radius: 4
        color: "#1a1a1a"
        Text {
            id: statusText
            anchors.centerIn: parent
            text: "隧道监控场景就绪 | 总览"
            font.pixelSize: 10
            color: "#4CAF50"
        }
    }

    // Update status text on page change
    onCurrentPageChanged: {
        var pages = ["总览", "子系统", "设备详情"]
        statusText.text = "隧道监控场景就绪 | " + pages[currentPage]
    }

    Component.onCompleted: {
        sceneLoader.loadScene(sceneJsonPath)
    }
}

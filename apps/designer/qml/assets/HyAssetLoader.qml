// HyAssetLoader — 统一 loading / ready / missing / corrupt / incompatible / error
// 占位与恢复表现。不拥有业务控制逻辑，只做资产加载状态的视觉合成。
import QtQuick
import QtQuick.Controls

Item {
    id: root
    implicitWidth: 160
    implicitHeight: 100

    // 由 DesignerAssets 只读投影驱动（不持有可写仓库对象）
    property string loadState: "ready"   // loading|ready|missing|corrupt|incompatible|error
    readonly property string errorCode: (root.loadState === "ready" || root.loadState === "loading") ? "none" : root.loadState
    property string errorMessage: ""
    property alias contentItem: inner

    // 状态占位层：失败关闭时给出明确、可恢复的诊断入口
    Rectangle {
        id: placeholder
        anchors.fill: parent
        radius: 4
        visible: root.loadState !== "ready"
        color: {
            if (root.loadState === "missing") return "#2a1414"
            if (root.loadState === "corrupt") return "#2a1414"
            if (root.loadState === "incompatible") return "#2a2410"
            if (root.loadState === "error") return "#2a1414"
            return "#0e1722"
        }
        border.color: {
            if (root.loadState === "missing" || root.loadState === "corrupt" || root.loadState === "error") return "#ff6b6b"
            if (root.loadState === "incompatible") return "#ffb454"
            return "#3a4a5a"
        }
        border.width: 1

        // 非颜色提示：图标 + 文本
        Row {
            anchors.centerIn: parent
            spacing: 6
            HyIcon {
                id: phIcon
                iconSize: 18
                tint: placeholder.border.color
                icon: {
                    if (root.loadState === "missing") return "qrc:/assets/primitives/icons/generic/missing.svg"
                    if (root.loadState === "corrupt") return "qrc:/assets/primitives/icons/generic/alert-octagon.svg"
                    if (root.loadState === "incompatible") return "qrc:/assets/primitives/icons/generic/alert-triangle.svg"
                    if (root.loadState === "error") return "qrc:/assets/primitives/icons/generic/alert-octagon.svg"
                    return "qrc:/assets/primitives/icons/generic/spinner.svg"
                }
            }
            Text {
                text: {
                    if (root.loadState === "loading") return "加载中…"
                    return root.errorMessage !== "" ? root.errorMessage
                                                    : (root.errorCode !== "none" ? root.errorCode : "未知错误")
                }
                color: placeholder.border.color
                font.pixelSize: 11
                wrapMode: Text.Wrap
                width: root.width - phIcon.width - 16
            }
        }

        // 恢复入口：点击触发 reload（由使用方绑定）
        MouseArea {
            anchors.fill: parent
            onClicked: root.reloadRequested()
        }
    }

    signal reloadRequested()

    Item { id: inner; anchors.fill: parent; visible: root.loadState === "ready" }
}

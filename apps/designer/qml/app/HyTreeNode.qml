import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Non-recursive tree node: renders itself and its immediate children as flat items.
// Grandchildren are NOT expandable (leaf only) to avoid self-referencing issues.
import "../../../common/qml/theme" as SharedTokens
ColumnLayout {
    property var tokens: SharedTokens.HySharedDesignTokens {}
    id: root
    property var node: ({ title: "", leaf: false, expanded: false, active: false, children: [] })
    property string title: node.title || ""
    property bool leaf: node.leaf || false
    property bool expanded: node.expanded || false
    property bool active: node.active || false
    property var children: node.children || []

    spacing: 2

    function iconFor(text) {
        if (!text) return ""
        var t = text
        if (t.indexOf("工程") >= 0) return "\u2699" // gear
        if (t === "设备模型" || t === "设备实例") return "\u25A4" // folder-like
        if (t === "点位") return "\u25CF"
        if (t === "画面") return "\u25A6"
        if (t === "报警") return "\u26A0"
        if (t === "趋势") return "\u25B2"
        if (t === "通信") return "\u25A0"
        if (t === "权限") return "\u26BF"
        if (t.indexOf("皮带") >= 0) return "\u27A4"
        if (t.indexOf("转载") >= 0) return "\u21C4"
        if (t.indexOf("破碎") >= 0) return "\u26A1"
        if (t.indexOf("水泵房") >= 0) return "\u2302"
        if (t.indexOf("水泵") >= 0) return "\u2652"
        if (t.indexOf("摄像") >= 0 || t.indexOf("相机") >= 0) return "\u25CE"
        if (t.indexOf("电机") >= 0) return "\u2699"
        if (t.indexOf("风机") >= 0) return "\u2726"
        return "\u25A0"
    }

    Rectangle {
        Layout.fillWidth: true
        implicitHeight: 26
        radius: 4
        color: active ? tokens.colorBgPanelAlt : "transparent"

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 8
            anchors.rightMargin: 8
            spacing: 6

            Label {
                text: leaf ? "" : (expanded ? "\u25BC" : "\u25B6")
                color: tokens.pageTextSecondary
                font.pixelSize: 9
                visible: !leaf
                Layout.preferredWidth: 12
            }

            Label {
                text: root.iconFor(title)
                color: active ? tokens.pageAccentLight : tokens.pageTextMuted
                font.pixelSize: 12
                Layout.preferredWidth: 16
            }

            Label {
                text: title
                color: active ? tokens.pageTextPrimary : tokens.pageTextSecondary
                font.pixelSize: 12
                font.bold: active
                Layout.fillWidth: true
            }
        }

        MouseArea {
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: { if (!leaf) expanded = !expanded }
        }
    }

    // NON-RECURSIVE: render children as flat items only
    ColumnLayout {
        Layout.fillWidth: true
        Layout.leftMargin: 18
        spacing: 2
        visible: expanded && children.length > 0

        Repeater {
            model: children
            delegate: Rectangle {
                property var modelData: model.modelData
                Layout.fillWidth: true
                implicitHeight: 26
                radius: 4
                color: modelData.active ? tokens.colorBgPanelAlt : "transparent"

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 8
                    anchors.rightMargin: 8
                    spacing: 6

                    Label {
                        text: root.iconFor(modelData.title)
                        color: modelData.active ? tokens.pageAccentLight : tokens.pageTextMuted
                        font.pixelSize: 12
                        Layout.preferredWidth: 16
                    }

                    Label {
                        Layout.fillWidth: true
                        text: modelData.title || ""
                        color: modelData.active ? tokens.pageTextPrimary : tokens.pageTextSecondary
                        font.pixelSize: 12
                        font.bold: modelData.active || false
                    }
                }
            }
        }
    }
}

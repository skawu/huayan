pragma ComponentBehavior: Bound

// #1177 模型创作 UI（P09）：模型实例与影响。
// 展示画布(P11)上各实例继承自哪个可复用类型、继承了多少默认绑定；并说明"类型变更影响"——
// 在 P07 改类型默认、重开/重载画布(P11)即传播到全部实例（轻量变更影响，非逐 item 重写）。
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../prototype"

Rectangle {
    id: root
    color: HyPrototypeTheme.bgDark

    readonly property color panelColor: HyPrototypeTheme.panel
    readonly property color panelAltColor: HyPrototypeTheme.panelAlt
    readonly property color borderColor: HyPrototypeTheme.border
    readonly property color inkColor: HyPrototypeTheme.ink
    readonly property color mutedColor: HyPrototypeTheme.muted
    readonly property color accentColor: HyPrototypeTheme.accent
    readonly property color successColor: HyPrototypeTheme.success

    // 由壳注入：用于跨页导航（去 P11）与读取画布实例快照（lastCanvasWidgets）。
    property var shellRoot: null

    property var instances: []
    function reload() {
        root.instances = shellRoot ? (shellRoot.lastCanvasWidgets || []) : []
    }
    Connections {
        target: shellRoot
        function onLastCanvasWidgetsChanged() { if (shellRoot) root.reload() }
    }
    // #1177 模型创作 UI 打磨：实例→画布跳转——点击实例行去 P11 高亮该实例（按 id）。
    function goToWidget(w) {
        if (typeof root.shellRoot === "undefined" || !root.shellRoot || !w) return
        root.shellRoot.pendingHighlightWidgetId = w.id || ""
        root.shellRoot.activatePage("P11")
    }

    Component.onCompleted: root.reload()

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        Rectangle {
            Layout.fillWidth: true; Layout.preferredHeight: 52
            color: root.panelColor; border.width: 1; border.color: root.borderColor
            RowLayout {
                anchors.fill: parent; anchors.leftMargin: 14; anchors.rightMargin: 14
                Text { text: "模型实例与影响"; color: root.inkColor; font.bold: true; font.family: HyPrototypeTheme.headingFont; font.pixelSize: 15 }
                Text { text: root.instances.length + " 个画布实例"; color: root.mutedColor; font.family: HyPrototypeTheme.bodyFont; font.pixelSize: 11 }
                Item { Layout.fillWidth: true }
                Button { text: "去 P11 画布"; font.family: HyPrototypeTheme.bodyFont; onClicked: { if (root.shellRoot) root.shellRoot.activatePage("P11") } }
            }
        }

        Rectangle {
            Layout.fillWidth: true; Layout.preferredHeight: 40
            color: root.panelAltColor
            Text {
                anchors.verticalCenter: parent.verticalCenter; anchors.left: parent.left; anchors.leftMargin: 14
                text: "变更影响：在 P07 修改类型默认绑定 → 重开/重载画布(P11) → 此处全部实例继承更新（类型默认 ∪ 实例覆盖）。"
                color: root.mutedColor; font.family: HyPrototypeTheme.bodyFont; font.pixelSize: 10; wrapMode: Text.Wrap
            }
        }

        ListView {
            Layout.fillWidth: true; Layout.fillHeight: true
            Layout.margins: 12
            model: root.instances
            spacing: 6
            clip: true
            delegate: Rectangle {
                required property var modelData
                width: ListView.view.width
                implicitHeight: 48
                radius: 8
                color: root.panelAltColor
                border.width: 1; border.color: (modelData.fromAssetCatalog ? root.successColor : root.borderColor)
                RowLayout {
                    anchors.fill: parent; anchors.leftMargin: 12; anchors.rightMargin: 10
                    Column {
                        Layout.fillWidth: true
                        MouseArea { anchors.fill: parent; onClicked: root.goToWidget(modelData) }
                        Text { text: (modelData.label || modelData.id || ""); color: root.inkColor; font.bold: true; font.family: HyPrototypeTheme.bodyFont; font.pixelSize: 12 }
                        Text {
                            text: "继承类型：" + (modelData.componentType || modelData.assetId || modelData.type || "—") + (modelData.fromAssetCatalog ? "（资产/类型继承）" : "（原型）")
                            color: root.mutedColor; font.family: HyPrototypeTheme.bodyFont; font.pixelSize: 10
                        }
                    }
                    Button {
                        text: "定位"
                        font.family: HyPrototypeTheme.bodyFont; font.pixelSize: 10
                        onClicked: root.goToWidget(modelData)
                    }
                    Text {
                        text: "↳ 继承 " + ((modelData.bindingModels || []).length) + " 条默认绑定"
                        color: root.successColor; font.family: HyPrototypeTheme.bodyFont; font.pixelSize: 10
                    }
                }
            }
        }
    }
}

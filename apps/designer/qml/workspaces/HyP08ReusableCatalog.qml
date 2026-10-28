pragma ComponentBehavior: Bound

// #1177 模型创作 UI（P08）：复用类型浏览器（只读）。
// 展示「规范资产目录（内置）+ 本工程用户定义类型」合并后的全部可复用构件，
// 让用户看到可拖入画布(P12/P11)的复用来源；内置与用户定义清晰区分。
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

    // 由壳注入：用于跨页导航（去 P12）。
    property var shellRoot: null

    // 合并目录：内置资产 + 本工程用户定义（与 P12 库同源）。
    function merged() {
        const builtin = (typeof projectDocumentController !== "undefined" && projectDocumentController && projectDocumentController.assetCatalog)
            ? (projectDocumentController.assetCatalog().components || []) : []
        const user = (typeof projectDocumentController !== "undefined" && projectDocumentController && projectDocumentController.userComponentCatalog)
            ? (projectDocumentController.userComponentCatalog().components || []) : []
        const out = []
        for (let i = 0; i < builtin.length; ++i)
            out.push(Object.assign({}, builtin[i], { _source: "内置资产" }))
        for (let i = 0; i < user.length; ++i)
            out.push(Object.assign({}, user[i], { _source: "本工程定义" }))
        return out
    }

    property var catalog: root.merged()
    Connections {
        target: projectDocumentController
        function onUserComponentsChanged() { root.catalog = root.merged() }
    }
    // #1177 模型创作 UI 打磨：类型→实例跳转——点击类型行去看该类型在 P11 的实例（高亮），
    // 点「实例化」去 P12 拖拽落位新实例。
    function goToInstances(t) {
        if (typeof root.shellRoot === "undefined" || !root.shellRoot) return
        root.shellRoot.pendingHighlightType = t.type || t.id || ""
        root.shellRoot.selectedComponentType = t.type || t.id || ""
        root.shellRoot.activatePage("P11")
    }
    function goToInstantiate(t) {
        if (typeof root.shellRoot === "undefined" || !root.shellRoot) return
        root.shellRoot.pendingHighlightType = t.type || t.id || ""
        root.shellRoot.selectedComponentType = t.type || t.id || ""
        root.shellRoot.activatePage("P12")
    }

    Component.onCompleted: root.catalog = root.merged()

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        Rectangle {
            Layout.fillWidth: true; Layout.preferredHeight: 52
            color: root.panelColor; border.width: 1; border.color: root.borderColor
            RowLayout {
                anchors.fill: parent; anchors.leftMargin: 14; anchors.rightMargin: 14
                Text { text: "可复用构件库"; color: root.inkColor; font.bold: true; font.family: HyPrototypeTheme.headingFont; font.pixelSize: 15 }
                Text { text: root.catalog.length + " 个可复用类型（含本工程定义）"; color: root.mutedColor; font.family: HyPrototypeTheme.bodyFont; font.pixelSize: 11 }
                Item { Layout.fillWidth: true }
                Button {
                    text: "去 P12 拖拽使用"
                    font.family: HyPrototypeTheme.bodyFont
                    onClicked: { if (root.shellRoot) root.shellRoot.activatePage("P12") }
                }
            }
        }

        ListView {
            Layout.fillWidth: true; Layout.fillHeight: true
            Layout.margins: 12
            model: root.catalog
            spacing: 6
            clip: true
            delegate: Rectangle {
                required property var modelData
                width: ListView.view.width
                implicitHeight: 56
                radius: 8
                color: root.panelAltColor
                border.width: 1; border.color: root.borderColor
                RowLayout {
                    anchors.fill: parent; anchors.leftMargin: 12; anchors.rightMargin: 10
                    Column {
                        Layout.fillWidth: true
                        MouseArea { anchors.fill: parent; onClicked: root.goToInstances(modelData) }
                        Text { text: (modelData.name || modelData.id || ""); color: root.inkColor; font.bold: true; font.family: HyPrototypeTheme.bodyFont; font.pixelSize: 13 }
                        Text {
                            text: (modelData.category || "") + " · " + ((modelData.bindingModels || []).length) + " 默认绑定 · " + ((modelData.editableProperties || []).length) + " 默认属性"
                            color: root.mutedColor; font.family: HyPrototypeTheme.bodyFont; font.pixelSize: 10
                        }
                    }
                    Button {
                        text: "实例化"
                        font.family: HyPrototypeTheme.bodyFont; font.pixelSize: 10
                        onClicked: root.goToInstantiate(modelData)
                    }
                    Rectangle {
                        Layout.preferredWidth: 74; Layout.preferredHeight: 22; radius: 11
                        color: modelData._source === "本工程定义" ? HyPrototypeTheme.rowActive : "transparent"
                        border.width: 1; border.color: modelData._source === "本工程定义" ? root.successColor : root.borderColor
                        Label {
                            anchors.centerIn: parent
                            text: modelData._source
                            color: modelData._source === "本工程定义" ? root.successColor : root.mutedColor
                            font.family: HyPrototypeTheme.bodyFont; font.pixelSize: 10
                        }
                    }
                }
            }
        }
    }
}

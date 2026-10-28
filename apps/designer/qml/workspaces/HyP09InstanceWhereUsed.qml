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
    property var typeVersions: ({})     // 本工程用户类型 id → 当前版本
    property var typeNames: ({})        // 本工程用户类型 id → 显示名
    property var typeSummary: []        // where-used 摘要：按类型分组（实例数 / 待升级数）
    function reload() {
        root.instances = shellRoot ? (shellRoot.lastCanvasWidgets || []) : []
        const map = {}; const names = {}; const byType = {}
        if (typeof projectDocumentController !== "undefined" && projectDocumentController && projectDocumentController.userComponentCatalog) {
            const comps = projectDocumentController.userComponentCatalog().components || []
            for (let i = 0; i < comps.length; ++i) {
                map[comps[i].id] = comps[i].version || "1.0.0"
                names[comps[i].id] = comps[i].name || comps[i].id
            }
        }
        for (let k = 0; k < root.instances.length; ++k) {
            const w = root.instances[k]
            const id = w.componentType || w.assetId || ""
            if (!map[id]) continue
            if (!byType[id]) byType[id] = { id: id, name: names[id] || id, version: map[id], count: 0, drifted: 0 }
            byType[id].count += 1
            if (w.sourceVersion && w.sourceVersion !== map[id]) byType[id].drifted += 1
        }
        const summary = []
        for (const key in byType) summary.push(byType[key])
        root.typeVersions = map
        root.typeNames = names
        root.typeSummary = summary
    }
    Connections {
        target: shellRoot
        function onLastCanvasWidgetsChanged() { if (shellRoot) root.reload() }
    }
    // #1177 版本化模板：实例是否「待升级」——实例来源类型版本落后于类型当前版本（仅本工程用户类型纳入）。
    function isDrifted(w) {
        if (!w) return false
        const id = w.componentType || w.assetId || ""
        if (!root.typeVersions[id]) return false
        return (w.sourceVersion || "") !== root.typeVersions[id]
    }
    function currentVersionOf(w) { return root.typeVersions[w.componentType || w.assetId || ""] || "" }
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
                text: "变更影响：在 P07 修改类型默认 → P11 落位实例钉定该版本快照（重载不自动覆盖）；类型升级后此处标记「待升级」，可逐实例「升级」采纳新默认。"
                color: root.mutedColor; font.family: HyPrototypeTheme.bodyFont; font.pixelSize: 10; wrapMode: Text.Wrap
            }
        }

        // #1177 版本化模板：where-used / 变更影响摘要——按本工程用户类型分组，展示实例数与待升级数。
        ListView {
            Layout.fillWidth: true; Layout.preferredHeight: Math.min(132, 44 * Math.max(1, root.typeSummary.length) + 12)
            Layout.leftMargin: 12; Layout.rightMargin: 12
            model: root.typeSummary
            spacing: 4
            clip: true
            visible: root.typeSummary.length > 0
            delegate: Rectangle {
                required property var modelData
                width: ListView.view.width
                implicitHeight: 40
                radius: 6
                color: root.panelAltColor
                border.width: 1; border.color: root.borderColor
                RowLayout {
                    anchors.fill: parent; anchors.leftMargin: 10; anchors.rightMargin: 8
                    Text { text: (modelData.name || modelData.id); color: root.inkColor; font.bold: true; font.family: HyPrototypeTheme.bodyFont; font.pixelSize: 12 }
                    Text { text: "v" + modelData.version; color: root.mutedColor; font.family: HyPrototypeTheme.bodyFont; font.pixelSize: 10 }
                    Item { Layout.fillWidth: true }
                    Text {
                        text: modelData.count + " 实例" + (modelData.drifted > 0 ? " · " + modelData.drifted + " 待升级" : " · 已同步")
                        color: modelData.drifted > 0 ? root.accentColor : root.successColor
                        font.family: HyPrototypeTheme.bodyFont; font.pixelSize: 10
                    }
                }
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
                            text: "继承类型：" + (root.typeNames[modelData.componentType || modelData.assetId || ""] || (modelData.componentType || modelData.assetId || modelData.type || "—"))
                                + "（v" + (modelData.sourceVersion || "?") + (root.isDrifted(modelData) ? " → 类型 v" + root.currentVersionOf(modelData) + " 待升级" : "）")
                            color: root.mutedColor; font.family: HyPrototypeTheme.bodyFont; font.pixelSize: 10
                        }
                    }
                    Button {
                        visible: root.isDrifted(modelData)
                        text: "升级"
                        font.family: HyPrototypeTheme.bodyFont; font.pixelSize: 10
                        onClicked: { if (root.shellRoot) { root.shellRoot.pendingUpgradeWidgetId = modelData.id; root.shellRoot.activatePage("P11") } }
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

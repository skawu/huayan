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

    // All-page read-only instance projection from the active engineering authority.
    property var shellRoot: null

    property var instances: []
    property var typeVersions: ({})     // 类型 id（用户类型 ∪ 内置资产）→ 当前版本
    property var typeNames: ({})        // 类型 id → 显示名
    property var typeSummary: []        // where-used 摘要：按类型分组（实例数 / 待升级数）
    property int driftedCount: 0        // 全部待升级实例数（用于批量升级）
    // #1177 GUI 打磨：壳级选中类型（P07/P08 选中类型、P09 点击实例均写入），用于高亮其 where-used 分组。
    property string highlightedType: (typeof shellRoot !== "undefined" && shellRoot) ? shellRoot.selectedComponentType : ""
    function reload() {
        root.instances = shellRoot && typeof shellRoot.projectModelInstances === "function"
            ? shellRoot.projectModelInstances() : []
        const map = {}; const names = {}; const byType = {}
        if (typeof projectDocumentController !== "undefined" && projectDocumentController) {
            const uc = (projectDocumentController.userComponentCatalog && projectDocumentController.userComponentCatalog()) || {}
            const ucComps = uc.components || []
            for (let i = 0; i < ucComps.length; ++i) {
                map[ucComps[i].id] = ucComps[i].version || "1.0.0"
                names[ucComps[i].id] = ucComps[i].name || ucComps[i].id
            }
            const ac = (projectDocumentController.assetCatalog && projectDocumentController.assetCatalog()) || {}
            const acComps = ac.components || []
            for (let i = 0; i < acComps.length; ++i) {
                const aid = acComps[i].id || ""
                if (acComps[i].version) map[aid] = acComps[i].version   // 无版本的内置资产不纳入 drift
                if (!names[aid]) names[aid] = acComps[i].name || acComps[i].displayName || aid
            }
        }
        let totalDrifted = 0
        for (let k = 0; k < root.instances.length; ++k) {
            const w = root.instances[k]
            const id = w.componentType || w.assetId || ""
            if (!map[id]) continue
            if (!byType[id]) byType[id] = { id: id, name: names[id] || id, version: map[id], count: 0, drifted: 0 }
            byType[id].count += 1
            if (w.sourceVersion && w.sourceVersion !== map[id]) { byType[id].drifted += 1; totalDrifted += 1 }
        }
        const summary = []
        for (const key in byType) summary.push(byType[key])
        root.typeVersions = map
        root.typeNames = names
        root.typeSummary = summary
        root.driftedCount = totalDrifted
    }
    Connections {
        target: projectDocumentController
        function onEditingDocumentChanged() { root.reload() }
    }
    // #1177 GUI 打磨：用户类型被编辑/保存/导入（userComponentsChanged）后，where-used 摘要即时反映
    // 类型最新显示名与版本（与 P08 同源刷新），保证影响分析所见即定义端当前态。
    Connections {
        target: projectDocumentController
        function onUserComponentsChanged() { root.reload() }
    }
    // #1177 版本化模板：实例是否「待升级」——实例来源类型版本落后于类型当前版本（用户类型 + 内置资产均纳入）。
    function isDrifted(w) {
        if (!w) return false
        const id = w.componentType || w.assetId || ""
        if (!root.typeVersions[id]) return false
        return (w.sourceVersion || "") !== root.typeVersions[id]
    }
    function currentVersionOf(w) { return root.typeVersions[w.componentType || w.assetId || ""] || "" }
    // #1177 模型创作 UI 打磨：实例→画布跳转——点击实例行去 P11 高亮该实例（按 id）。
    // 同时把该实例的来源类型广播为壳级选中类型，使 P11 高亮同类型全部实例（类型→实例联动）。
    function goToWidget(w) {
        if (typeof root.shellRoot === "undefined" || !root.shellRoot || !w) return
        root.shellRoot.pendingHighlightWidgetId = w.id || ""
        root.shellRoot.selectedComponentType = w.componentType || w.assetId || ""
        if (w._pageId) root.shellRoot.openCanvasScreen(w._pageId)
        else root.shellRoot.activatePage("P11")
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
                Text { text: root.instances.length + " 个画布实例" + (root.driftedCount > 0 ? " · " + root.driftedCount + " 待升级" : " · 全同步"); color: root.driftedCount > 0 ? root.accentColor : root.mutedColor; font.family: HyPrototypeTheme.bodyFont; font.pixelSize: 11 }
                Item { Layout.fillWidth: true }
                // Cross-page bulk upgrade is intentionally not offered until
                // one atomic, revision-checked authority operation exists.
                Button { text: "去 P11 画布"; font.family: HyPrototypeTheme.bodyFont; onClicked: { if (root.shellRoot) root.shellRoot.activatePage("P11") } }
            }
        }

        Rectangle {
            Layout.fillWidth: true; Layout.preferredHeight: 40
            color: root.panelAltColor
            Text {
                anchors.verticalCenter: parent.verticalCenter; anchors.left: parent.left; anchors.leftMargin: 14
                text: "统计当前工程全部画面的实例及类型版本。点击实例可定位到对应画面；升级逐实例执行，避免把单画面操作误称为跨页批量修改。"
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
                // #1177 GUI 打磨：选中类型（P07/P08）实时高亮其 where-used 分组（accent 边框 + 浅底）。
                color: (modelData.id === root.highlightedType) ? HyPrototypeTheme.rowActive : root.panelAltColor
                border.width: 1; border.color: (modelData.id === root.highlightedType) ? root.accentColor : root.borderColor
                // #1177 版本化模板：依赖图视觉提示——左侧连接条，漂移/选中高亮 accent。
                Rectangle {
                    anchors { left: parent.left; top: parent.top; bottom: parent.bottom }
                    width: 4; radius: 2
                    color: (modelData.id === root.highlightedType || modelData.drifted > 0) ? root.accentColor : root.borderColor
                }
                RowLayout {
                    anchors.fill: parent; anchors.leftMargin: 12; anchors.rightMargin: 8
                    Text { text: (modelData.name || modelData.id); color: root.inkColor; font.bold: true; font.family: HyPrototypeTheme.bodyFont; font.pixelSize: 12 }
                    Text { text: "v" + modelData.version; color: root.mutedColor; font.family: HyPrototypeTheme.bodyFont; font.pixelSize: 10 }
                    Item { Layout.fillWidth: true }
                    Text {
                        text: modelData.count + " 实例" + (modelData.drifted > 0 ? " · " + modelData.drifted + " 待升级" : " · 已同步")
                        color: modelData.drifted > 0 ? root.accentColor : root.successColor
                        font.family: HyPrototypeTheme.bodyFont; font.pixelSize: 10
                    }
                    Button {
                        visible: modelData.count > 0
                        text: "定位同类实例"
                        font.family: HyPrototypeTheme.bodyFont; font.pixelSize: 10
                        onClicked: {
                            for (let i = 0; i < root.instances.length; ++i) {
                                const w = root.instances[i]
                                if ((w.componentType || w.assetId || "") === modelData.id) {
                                    root.goToWidget(w)
                                    break
                                }
                            }
                        }
                    }
                }
            }
        }

        // #1177 GUI 打磨：无类型实例分布时的摘要空态引导（与下方实例空态呼应）。
        RowLayout {
            Layout.fillWidth: true; Layout.leftMargin: 14; Layout.rightMargin: 14; Layout.preferredHeight: 36
            visible: root.typeSummary.length === 0
            Text { text: "暂无类型实例分布——在 P11 落位用户类型实例后，将在此按类型汇总实例数与待升级数。"; color: root.mutedColor; font.family: HyPrototypeTheme.bodyFont; font.pixelSize: 10; wrapMode: Text.Wrap }
        }

        ListView {
            Layout.fillWidth: true; Layout.fillHeight: true
            Layout.margins: 12
            model: root.instances
            spacing: 6
            clip: true
            visible: root.instances.length > 0
            delegate: Rectangle {
                required property var modelData
                width: ListView.view.width
                implicitHeight: 48
                radius: 8
                color: root.panelAltColor
                border.width: 1; border.color: (root.isDrifted(modelData) ? root.accentColor : (modelData.fromAssetCatalog ? root.successColor : root.borderColor))
                RowLayout {
                    anchors.fill: parent; anchors.leftMargin: 12; anchors.rightMargin: 10
                    Column {
                        Layout.fillWidth: true
                        MouseArea { anchors.fill: parent; onClicked: root.goToWidget(modelData) }
                        Text { text: (modelData.label || modelData.id || "") + " · " + (modelData._pageTitle || modelData._pageId || "未知画面"); color: root.inkColor; font.bold: true; font.family: HyPrototypeTheme.bodyFont; font.pixelSize: 12 }
                        Text {
                            text: (modelData.inherit === false)
                                ? ("已冻结 · 钉定 v" + (modelData.sourceVersion || "?"))
                                : ("继承类型：" + (root.typeNames[modelData.componentType || modelData.assetId || ""] || (modelData.componentType || modelData.assetId || modelData.type || "—"))
                                    + "（v" + (modelData.sourceVersion || "?") + (root.isDrifted(modelData) ? " → 类型 v" + root.currentVersionOf(modelData) + " 待升级" : "）"))
                            color: root.mutedColor; font.family: HyPrototypeTheme.bodyFont; font.pixelSize: 10
                        }
                    }
                    // #1177 GUI 打磨：冻结态可视化——该实例在画布被「冻结」，重载保留钉定快照。
                    Rectangle {
                        visible: (modelData.inherit === false)
                        Layout.preferredWidth: 42; Layout.preferredHeight: 20; radius: 10
                        color: "transparent"; border.width: 1; border.color: root.accentColor
                        Label { anchors.centerIn: parent; text: "冻结"; color: root.accentColor; font.family: HyPrototypeTheme.bodyFont; font.pixelSize: 10 }
                    }
                    Button {
                        visible: root.isDrifted(modelData)
                        text: "升级"
                        font.family: HyPrototypeTheme.bodyFont; font.pixelSize: 10
                        onClicked: {
                            if (!root.shellRoot) return
                            root.shellRoot.pendingUpgradeWidgetId = modelData.id
                            if (modelData._pageId) root.shellRoot.openCanvasScreen(modelData._pageId)
                            else root.shellRoot.activatePage("P11")
                        }
                    }
                    Button {
                        text: "定位"
                        font.family: HyPrototypeTheme.bodyFont; font.pixelSize: 10
                        onClicked: root.goToWidget(modelData)
                    }
                    Text {
                        text: "↳ 继承 " + ((modelData.bindingModels || []).length) + " 条默认绑定"
                        color: root.isDrifted(modelData) ? root.accentColor : root.successColor
                        font.family: HyPrototypeTheme.bodyFont; font.pixelSize: 10
                    }
                }
            }
        }
        // #1177 GUI 打磨：无实例时的空态引导（与 P11 画布空态呼应）。
        Item {
            Layout.fillWidth: true; Layout.fillHeight: true
            visible: root.instances.length === 0
            ColumnLayout {
                anchors.centerIn: parent
                spacing: 10
                Text { text: "画布暂无实例"; color: root.inkColor; font.bold: true; font.pixelSize: 15; font.family: HyPrototypeTheme.headingFont; Layout.alignment: Qt.AlignHCenter }
                Text { text: "在 P11 放置组件或从 P08 实例化后，将在此显示「模型实例与影响」分析（继承 / 冻结 / 待升级）。"; color: root.mutedColor; font.family: HyPrototypeTheme.bodyFont; font.pixelSize: 11; Layout.alignment: Qt.AlignHCenter; Layout.maximumWidth: 420; wrapMode: Text.WordWrap; horizontalAlignment: Text.AlignHCenter }
            }
        }
    }
}

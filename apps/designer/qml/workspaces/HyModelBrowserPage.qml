pragma ComponentBehavior: Bound

// #1177 模型创作 UI（modelBrowser）：复用类型浏览器（只读）。
// 展示「规范资产目录（内置）+ 本工程用户定义类型」合并后的全部可复用构件，
// 让用户看到可拖入画布(library/canvas)的复用来源；内置与用户定义清晰区分。
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

Rectangle {
    id: root
    color: HyDesignerPageTheme.bgDark

    readonly property color panelColor: HyDesignerPageTheme.panel
    readonly property color panelAltColor: HyDesignerPageTheme.panelAlt
    readonly property color borderColor: HyDesignerPageTheme.border
    readonly property color inkColor: HyDesignerPageTheme.ink
    readonly property color mutedColor: HyDesignerPageTheme.muted
    readonly property color accentColor: HyDesignerPageTheme.accent
    readonly property color successColor: HyDesignerPageTheme.success

    // 由壳注入：用于跨页导航（去 library）。
    property var shellRoot: null

    // 两类模型必须分开：工业对象/应用定义是工程领域模型，表现资产用于画面组态。
    // 不把画面组件编辑器堆叠成工业对象模型。
    property string modelSection: "industrial"   // industrial | presentation
    property int userTypeCount: 0
    function industrialModels() {
        const types = (typeof projectDocumentController !== "undefined"
            && projectDocumentController && projectDocumentController.editingObjectTypes)
            ? projectDocumentController.editingObjectTypes() : []
        const apps = (typeof projectDocumentController !== "undefined"
            && projectDocumentController && projectDocumentController.editingApplicationDefinitions)
            ? projectDocumentController.editingApplicationDefinitions() : []
        const out = []
        for (let i = 0; i < types.length; ++i)
            out.push(Object.assign({}, types[i], {
                _kind: "工业对象类型", _members: (types[i].members || []).length,
                _detail: "版本 " + (types[i].version || "?") + " · "
                    + (types[i].members || []).length + " 个定义成员"
            }))
        for (let i = 0; i < apps.length; ++i)
            out.push(Object.assign({}, apps[i], {
                _kind: "工业应用定义", _members: (apps[i].roles || []).length,
                _detail: "版本 " + (apps[i].version || "?") + " · "
                    + (apps[i].roles || []).length + " 个角色"
            }))
        return out
    }
    // 表现资产目录：内置资产 + 本工程用户定义（画面工作区同源）。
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
        // #1177 GUI 打磨：记录本工程自定义类型数，用于「暂无自定义类型」引导（与 modelDefinition 定义端呼应）。
        root.userTypeCount = user.length
        return out
    }

    property var catalog: root.merged()
    property var industrial: root.industrialModels()
    Connections {
        target: projectDocumentController
        function onUserComponentsChanged() { root.catalog = root.merged() }
        function onEditingDocumentChanged() { root.industrial = root.industrialModels() }
        function onEditingRevisionChanged() { root.industrial = root.industrialModels() }
    }
    // 工业模型行：按稳定 id 跳到对象/应用实例工作区，绝不当作画面组件拖拽。
    function goToIndustrial(t) {
        if (typeof root.shellRoot === "undefined" || !root.shellRoot) return
        root.shellRoot.activatePage("modelInstances")
    }
    // 表现资产行：去画面画布/组件库落位实例。
    function goToInstances(t) {
        if (typeof root.shellRoot === "undefined" || !root.shellRoot) return
        root.shellRoot.pendingHighlightType = t.type || t.id || ""
        root.shellRoot.selectedComponentType = t.type || t.id || ""
        root.shellRoot.activatePage("canvas")
    }
    function goToInstantiate(t) {
        if (typeof root.shellRoot === "undefined" || !root.shellRoot) return
        root.shellRoot.pendingHighlightType = t.type || t.id || ""
        root.shellRoot.selectedComponentType = t.type || t.id || ""
        root.shellRoot.activatePage("library")
    }

    Component.onCompleted: {
        root.catalog = root.merged()
        root.industrial = root.industrialModels()
    }

    // 资源对象按三类严格分离：工业对象类型 / 工业应用定义 / 表现组件资产。
    // 不把画面组件当工业模型，也不把工业对象拖进画布。
    property string selectedCategory: "industrialObject"
    property string selectedResourceId: ""
    function categoryResources(cat) {
        const out = []
        for (const m of root.industrial)
            if ((cat === "industrialObject" && m._kind === "工业对象类型")
                || (cat === "industrialApp" && m._kind === "工业应用定义"))
                out.push({ id: m.id || "", label: m.name || m.id || "", fact: m })
        if (cat === "presentation")
            for (const a of root.catalog)
                out.push({ id: a.type || a.id || "", label: a.name || a.id || "", fact: a })
        return out
    }
    property var currentResources: root.categoryResources(root.selectedCategory)
    property var selectedFact: {
        for (const r of root.currentResources)
            if (r.id === root.selectedResourceId) return r.fact
        return null
    }
    function selectCategory(cat) {
        root.selectedCategory = cat
        root.selectedResourceId = ""
    }

    HyWorkspaceFrame {
        anchors.fill: parent
        resourcesTitle: "模型资源"
        editorTitle: root.selectedCategory === "presentation" ? "表现组件资产" : "工业模型定义"
        inspectorTitle: "上下文检查器"
        selectedResourceId: root.selectedCategory
        emptyHint: "当前工程暂无该类模型资源"

        // 左列是三类模型资源导航（严格分离工业对象/工业应用/表现组件）。
        resources: [
            { id: "industrialObject", label: "工业对象类型（" + root.categoryResources("industrialObject").length + "）" },
            { id: "industrialApp", label: "工业应用定义（" + root.categoryResources("industrialApp").length + "）" },
            { id: "presentation", label: "表现组件资产（" + root.categoryResources("presentation").length + "）" }
        ]
        onResourceSelected: function (id) { root.selectCategory(id) }

        editorContent: ColumnLayout {
            anchors.fill: parent
            spacing: HyTokens.spaceSm
            Repeater {
                model: root.categoryResources(root.selectedCategory)
                delegate: Rectangle {
                    required property var modelData
                    Layout.fillWidth: true
                    Layout.preferredHeight: 58
                    radius: HyTokens.radiusSm
                    color: HyTokens.surfacePanelAlt
                    border.width: 1
                    border.color: modelData.id === root.selectedResourceId
                        ? HyTokens.brandPrimary : HyTokens.borderSubtle
                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: HyTokens.spaceSm
                        anchors.rightMargin: HyTokens.spaceSm
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2
                            Label {
                                Layout.fillWidth: true
                                text: modelData.label
                                color: HyTokens.textPrimary
                                font.pixelSize: HyTokens.fontSizeBody
                                font.bold: true
                                font.family: HyTokens.fontFamily
                                elide: Text.ElideRight
                            }
                            Label {
                                Layout.fillWidth: true
                                text: root.selectedCategory === "presentation"
                                    ? ((modelData.fact.category || "画面组件") + " · "
                                       + ((modelData.fact.bindingModels || []).length) + " 默认绑定")
                                    : (modelData.fact._detail || "")
                                color: HyTokens.textSecondary
                                font.pixelSize: HyTokens.fontSizeCaption
                                font.family: HyTokens.fontFamily
                                elide: Text.ElideRight
                            }
                        }
                        Button {
                            text: root.selectedCategory === "presentation" ? "实例化到画面"
                                  : root.selectedCategory === "industrialApp" ? "配置应用与角色" : "配置实例"
                            onClicked: {
                                root.selectedResourceId = modelData.id
                                root.selectedCategory === "presentation"
                                    ? root.goToInstantiate(modelData.fact) : root.goToIndustrial(modelData.fact)
                            }
                        }
                    }
                    MouseArea {
                        anchors.fill: parent
                        onClicked: root.selectedResourceId = modelData.id
                        z: -1
                    }
                }
            }
            // 吸收剩余高度，让资源列表从顶部开始，不被布局居中推到中部。
            Item { Layout.fillWidth: true; Layout.fillHeight: true }
        }

        inspectorContent: ColumnLayout {
            anchors.fill: parent
            spacing: HyTokens.spaceSm
            Label {
                Layout.fillWidth: true
                text: root.selectedFact ? (root.selectedFact.name || root.selectedFact.id || "")
                                        : "未选择模型资源"
                color: HyTokens.textPrimary
                font.pixelSize: HyTokens.fontSizeBody
                font.bold: true
                font.family: HyTokens.fontFamily
                wrapMode: Text.WordWrap
            }
            Label {
                Layout.fillWidth: true
                text: !root.selectedFact ? "在左侧选择一类模型资源，再在中间选择一个对象查看其工程事实。"
                      : root.selectedCategory === "presentation"
                        ? ("来源：" + (root.selectedFact._source || "内置资产")
                           + "\n类别：" + (root.selectedFact.category || "画面组件")
                           + "\n默认绑定：" + ((root.selectedFact.bindingModels || []).length))
                        : ("类别：" + (root.selectedFact._kind || "")
                           + "\n" + (root.selectedFact._detail || "")
                           + "\n身份：" + (root.selectedFact.id || ""))
                color: HyTokens.textSecondary
                font.pixelSize: HyTokens.fontSizeCaption
                font.family: HyTokens.fontFamily
                wrapMode: Text.WordWrap
            }
            Item { Layout.fillHeight: true }
            Button {
                Layout.fillWidth: true
                visible: root.selectedCategory === "presentation"
                text: "打开组件与图元库"
                onClicked: { if (root.shellRoot) root.shellRoot.activatePage("library") }
            }
        }
    }
}

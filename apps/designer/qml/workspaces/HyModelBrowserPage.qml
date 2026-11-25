pragma ComponentBehavior: Bound

// #1177 模型工作区入口：只承载四类工业业务对象——对象类型/实例、应用定义/实例。
// 表现资产已归画面工作区（canvas/library），本页不再混编表现组件，也不做嵌套资源树。
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Huayan.DesignSystem 1.0
import "../components"

Rectangle {
    id: root
    // 统一取 DesignSystem 令牌；本页不再保留旧令牌桥的冗余属性副本。
    color: HyTokens.surfaceCanvas

    // 由壳注入：用于跨页导航（去 library）。
    property var shellRoot: null

    // 四类工业业务对象，全部来自 controller 的权威编辑投影，不复制工程事实。
    function controllerList(name) {
        if (typeof projectDocumentController === "undefined" || !projectDocumentController) return []
        const fn = projectDocumentController[name]
        return typeof fn === "function" ? fn.call(projectDocumentController) : []
    }
    function businessObjects() {
        const out = []
        for (const t of controllerList("editingObjectTypes"))
            out.push({ id: t.id || "", label: t.name || t.id || "",
                       category: "industrialObjectType", fact: t,
                       detail: "v" + (t.version || "?") + " · " + ((t.members || []).length) + " 成员" })
        for (const o of controllerList("editingObjectInstances"))
            out.push({ id: o.id || "", label: o.name || o.id || "",
                       category: "industrialObject", fact: o,
                       detail: "实例 · 类型 " + ((o.typeRef || {}).id || "—") })
        for (const d of controllerList("editingApplicationDefinitions"))
            out.push({ id: d.id || "", label: d.name || d.id || "",
                       category: "industrialAppDefinition", fact: d,
                       detail: "v" + (d.version || "?") + " · " + ((d.roles || []).length) + " 角色" })
        for (const a of controllerList("editingApplicationInstances"))
            out.push({ id: a.id || "", label: a.name || a.id || "",
                       category: "industrialApp", fact: a,
                       detail: "实例 · 定义 " + ((a.definitionRef || {}).id || "—") })
        return out
    }
    property var objects: root.businessObjects()
    Connections {
        target: projectDocumentController
        function onEditingDocumentChanged() { root.objects = root.businessObjects() }
        function onEditingRevisionChanged() { root.objects = root.businessObjects() }
    }
    function targetPageFor(category) {
        return (category === "industrialObjectType" || category === "industrialAppDefinition")
            ? "modelDefinition" : "modelInstances"
    }
    function openObject(o) {
        if (!root.shellRoot || !o) return
        if (o.category === "industrialObject" || o.category === "industrialObjectType")
            root.shellRoot.selectedObjectId = o.id
        if (o.category === "industrialApp" || o.category === "industrialAppDefinition")
            root.shellRoot.selectedApplicationId = o.id
        root.shellRoot.activatePage(root.targetPageFor(o.category))
    }
    Component.onCompleted: { root.objects = root.businessObjects(); root.syncInspector() }

    // 四类业务对象导航；表现组件资产不在此页出现（归画面工作区）。
    property string selectedCategory: "industrialObjectType"
    property string selectedResourceId: ""
    function categoryResources(cat) {
        return root.objects.filter(function (o) { return o.category === cat })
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
    // 选中对象时把真实工程事实投影到 Shell 全局上下文检查器（第四层）。
    function syncInspector() {
        if (!root.shellRoot || typeof root.shellRoot.setContextSelection !== "function") return
        const f = root.selectedFact
        if (!f) {
            root.shellRoot.clearContextSelection()
            return
        }
        root.shellRoot.setContextSelection(f.label, [
            { label: "业务对象类别", value: f.category },
            { label: "详情", value: f.detail },
            { label: "身份", value: f.id },
            { label: "边界", value: "四类工业业务对象编辑；表现资产在画面工作区。" }
        ])
    }
    onSelectedResourceIdChanged: root.syncInspector()
    onSelectedCategoryChanged: root.syncInspector()

    // 唯一资源导航在 Shell/HyContextTree；本页只呈现真实统计与编辑引导，不再嵌套分类导航。
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: HyTokens.spaceLg
        spacing: HyTokens.spaceMd
        Label {
            text: "工业业务对象概览"
            color: HyTokens.textPrimary
            font.pixelSize: HyTokens.fontSizeWorkspaceTitle
            font.bold: true
            font.family: HyTokens.fontFamily
        }
        Label {
            Layout.fillWidth: true
            text: "在左侧资源树选择对象类型/实例或应用定义/实例，进入对应编辑器。表现资产在画面工作区维护。"
            color: HyTokens.textSecondary
            font.pixelSize: HyTokens.fontSizeBody
            font.family: HyTokens.fontFamily
            wrapMode: Text.WordWrap
        }
        GridLayout {
            Layout.fillWidth: true
            columns: 2
            columnSpacing: HyTokens.spaceMd
            rowSpacing: HyTokens.spaceMd
            Repeater {
                model: [
                    { category: "industrialObjectType", label: "对象类型" },
                    { category: "industrialObject", label: "对象实例" },
                    { category: "industrialAppDefinition", label: "应用定义" },
                    { category: "industrialApp", label: "应用实例" }
                ]
                delegate: Rectangle {
                    required property var modelData
                    Layout.fillWidth: true
                    Layout.preferredHeight: 96
                    radius: HyTokens.radiusMd
                    color: HyTokens.surfacePanelAlt
                    border.width: 1; border.color: HyTokens.borderSubtle
                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: HyTokens.spaceMd
                        Label {
                            text: modelData.label
                            color: HyTokens.textSecondary
                            font.pixelSize: HyTokens.fontSizeCaption
                            font.family: HyTokens.fontFamily
                        }
                        Label {
                            text: String(root.categoryResources(modelData.category).length)
                            color: HyTokens.textPrimary
                            font.pixelSize: 28; font.bold: true
                            font.family: HyTokens.fontFamily
                        }
                    }
                }
            }
        }
        Item { Layout.fillWidth: true; Layout.fillHeight: true }
    }
}

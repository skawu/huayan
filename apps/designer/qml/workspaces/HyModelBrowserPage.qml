pragma ComponentBehavior: Bound

// #1177 模型创作 UI（modelBrowser）：复用类型浏览器（只读）。
// 展示「规范资产目录（内置）+ 本工程用户定义类型」合并后的全部可复用构件，
// 让用户看到可拖入画布(library/canvas)的复用来源；内置与用户定义清晰区分。
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../prototype"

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

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        Rectangle {
            Layout.fillWidth: true; Layout.preferredHeight: 52
            color: root.panelColor; border.width: 1; border.color: root.borderColor
            RowLayout {
                anchors.fill: parent; anchors.leftMargin: 14; anchors.rightMargin: 14
                Text { text: "模型与资产"; color: root.inkColor; font.bold: true; font.family: HyDesignerPageTheme.headingFont; font.pixelSize: 15 }
                Button {
                    text: "工业模型"
                    highlighted: root.modelSection === "industrial"
                    onClicked: root.modelSection = "industrial"
                }
                Button {
                    text: "表现资产"
                    highlighted: root.modelSection === "presentation"
                    onClicked: root.modelSection = "presentation"
                }
                Text {
                    text: root.modelSection === "industrial"
                        ? (root.industrial.length + " 个工程工业模型定义")
                        : (root.catalog.length + " 个画面可复用资产")
                    color: root.mutedColor; font.family: HyDesignerPageTheme.bodyFont; font.pixelSize: 11
                }
                Item { Layout.fillWidth: true }
                Button {
                    text: "打开组件与图元库"
                    visible: root.modelSection === "presentation"
                    onClicked: { if (root.shellRoot) root.shellRoot.activatePage("library") }
                }
            }
        }

        // #1177 GUI 打磨：本工程暂无自定义可复用类型时的引导（与 modelDefinition 定义端呼应）。
        Rectangle {
            Layout.fillWidth: true; Layout.preferredHeight: 40
            visible: root.modelSection === "presentation" && root.userTypeCount === 0
            color: root.panelAltColor
            Text {
                anchors.verticalCenter: parent.verticalCenter; anchors.left: parent.left; anchors.leftMargin: 14
                text: "本工程暂无自定义画面资产——在模型定义中建立后，会出现在表现资产分区。"
                color: root.mutedColor; font.family: HyDesignerPageTheme.bodyFont; font.pixelSize: 10; wrapMode: Text.Wrap
            }
        }

        ListView {
            Layout.fillWidth: true; Layout.fillHeight: true
            Layout.margins: 12
            model: root.modelSection === "industrial" ? root.industrial : root.catalog
            spacing: 6
            clip: true
            visible: (root.modelSection === "industrial" ? root.industrial.length : root.catalog.length) > 0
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
                        MouseArea {
                            anchors.fill: parent
                            onClicked: root.modelSection === "industrial"
                                ? root.goToIndustrial(modelData) : root.goToInstances(modelData)
                        }
                        Text { text: (modelData.name || modelData.id || ""); color: root.inkColor; font.bold: true; font.family: HyDesignerPageTheme.bodyFont; font.pixelSize: 13 }
                        Text {
                            text: root.modelSection === "industrial"
                                ? (modelData._kind + " · " + modelData._detail)
                                : ((modelData.category || "") + " · " + ((modelData.bindingModels || []).length) + " 默认绑定 · " + ((modelData.editableProperties || []).length) + " 默认属性")
                            color: root.mutedColor; font.family: HyDesignerPageTheme.bodyFont; font.pixelSize: 10
                        }
                    }
                    Button {
                        text: root.modelSection === "industrial" ? "配置实例与角色" : "实例化到画面"
                        font.family: HyDesignerPageTheme.bodyFont; font.pixelSize: 10
                        onClicked: root.modelSection === "industrial"
                            ? root.goToIndustrial(modelData) : root.goToInstantiate(modelData)
                    }
                    Rectangle {
                        visible: root.modelSection === "presentation"
                        Layout.preferredWidth: 74; Layout.preferredHeight: 22; radius: 11
                        color: modelData._source === "本工程定义" ? HyDesignerPageTheme.rowActive : "transparent"
                        border.width: 1; border.color: modelData._source === "本工程定义" ? root.successColor : root.borderColor
                        Label {
                            anchors.centerIn: parent
                            text: modelData._source
                            color: modelData._source === "本工程定义" ? root.successColor : root.mutedColor
                            font.family: HyDesignerPageTheme.bodyFont; font.pixelSize: 10
                        }
                    }
                }
            }
        }

        // #1177 GUI 打磨：整个可复用构件库为空时的空态引导（防御性，与 modelInstances/canvas 空态呼应）。
        Item {
            Layout.fillWidth: true; Layout.fillHeight: true
            visible: (root.modelSection === "industrial" ? root.industrial.length : root.catalog.length) === 0
            ColumnLayout {
                anchors.centerIn: parent
                spacing: 10
                Text {
                    text: root.modelSection === "industrial" ? "工程暂无工业模型定义" : "画面可复用资产为空"
                    color: root.inkColor; font.bold: true; font.pixelSize: 15
                    font.family: HyDesignerPageTheme.headingFont; Layout.alignment: Qt.AlignHCenter
                }
                Text {
                    text: root.modelSection === "industrial"
                        ? "在模型定义中建立工业对象类型或应用定义后显示。"
                        : "确认工程已加载，或切换到工业模型分区。"
                    color: root.mutedColor; font.family: HyDesignerPageTheme.bodyFont
                    font.pixelSize: 11; Layout.alignment: Qt.AlignHCenter
                }
            }
        }
    }
}

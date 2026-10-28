pragma ComponentBehavior: Bound

// #1177 模型创作 UI（P07）：可复用类型/模板定义编辑器。
// 职责：让用户在本工程「正式拥有的本地定义」(content.definitions) 中定义可复用类型——
// 一次定义 editableProperties 默认 + bindingModels 默认；落位到画布(P11/P12)的实例继承这些默认，
// 而非逐 item 重写（差异化闭环的"定义"端）。仅改工程本地定义，不改冻结的 assetCatalog() 输出。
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
    readonly property color dangerColor: HyPrototypeTheme.danger
    readonly property color successColor: HyPrototypeTheme.success

    property var types: []
    property var draft: ({})
    property string selectedId: ""

    function refreshTypes() {
        if (typeof projectDocumentController === "undefined" || !projectDocumentController) { root.types = []; return }
        const cat = projectDocumentController.userComponentCatalog()
        root.types = cat.components || []
    }

    function newDraft() {
        root.selectedId = ""
        root.draft = {
            id: "", name: "", type: "CustomComponent", category: "用户组件",
            defaultWidth: 160, defaultHeight: 100, description: "",
            editableProperties: [], bindingModels: []
        }
    }

    function selectType(id) {
        for (let i = 0; i < root.types.length; ++i) {
            if (root.types[i].id === id) {
                const t = root.types[i]
                root.selectedId = id
                root.draft = {
                    id: t.id, name: t.name || "", type: t.type || "CustomComponent",
                    category: t.category || "用户组件",
                    defaultWidth: t.defaultWidth || 160, defaultHeight: t.defaultHeight || 100,
                    description: t.description || "",
                    editableProperties: (t.editableProperties || []).map(function (p) {
                        return { id: p.id, defaultValue: p.defaultValue !== undefined ? String(p.defaultValue) : "" }
                    }),
                    bindingModels: (t.bindingModels || []).map(function (b) {
                        return { sourceRef: b.sourceRef || "", targetProperty: b.targetProperty || "" }
                    })
                }
                return
            }
        }
    }

    function deleteType(id) {
        if (typeof projectDocumentController === "undefined" || !projectDocumentController) return
        projectDocumentController.removeUserComponentType(id)
        if (root.selectedId === id) root.newDraft()
        root.refreshTypes()
    }

    function addPropRow() {
        const d = root.draft
        d.editableProperties = d.editableProperties.concat([{ id: "", defaultValue: "" }])
        root.draft = d
    }
    function removePropRow(i) {
        const d = root.draft
        d.editableProperties.splice(i, 1)
        root.draft = d
    }
    function addBindingRow() {
        const d = root.draft
        d.bindingModels = d.bindingModels.concat([{ sourceRef: "", targetProperty: "" }])
        root.draft = d
    }
    function removeBindingRow(i) {
        const d = root.draft
        d.bindingModels.splice(i, 1)
        root.draft = d
    }

    function saveDraft() {
        if (typeof projectDocumentController === "undefined" || !projectDocumentController) return
        const d = root.draft
        if (!d.id || !d.id.trim()) { root.statusText = "类型 id 不能为空"; return }
        const props = {}
        for (let i = 0; i < d.editableProperties.length; ++i) {
            const p = d.editableProperties[i]
            if (p.id && p.id.trim()) props[p.id.trim()] = p.defaultValue
        }
        const def = {
            id: d.id.trim(),
            type: (d.type || "CustomComponent").trim(),
            name: d.name || d.id.trim(),
            category: d.category || "用户组件",
            description: d.description || "",
            defaultWidth: d.defaultWidth ? parseInt(d.defaultWidth) : 160,
            defaultHeight: d.defaultHeight ? parseInt(d.defaultHeight) : 100,
            defaultProperties: props,
            bindingModels: d.bindingModels.filter(function (b) {
                return b.sourceRef && b.sourceRef.trim() && b.targetProperty && b.targetProperty.trim()
            }).map(function (b) {
                return { sourceRef: b.sourceRef.trim(), targetProperty: b.targetProperty.trim() }
            })
        }
        const ok = projectDocumentController.saveUserComponentType(def)
        root.statusText = ok ? ("已保存类型 " + def.id + "（实例将继承其默认）") : ("保存失败：" + (projectDocumentController.lastError || ""))
        root.refreshTypes()
        root.selectedId = def.id
    }

    Component.onCompleted: root.refreshTypes()
    Connections {
        target: projectDocumentController
        function onUserComponentsChanged() { root.refreshTypes() }
    }

    property string statusText: "定义可复用类型：一次定义默认属性与绑定，画布实例自动继承（差异化闭环·定义端）。"

    RowLayout {
        anchors.fill: parent
        spacing: 0

        // 左：类型列表
        Rectangle {
            Layout.preferredWidth: 280
            Layout.fillHeight: true
            color: root.panelColor
            border.width: 1; border.color: root.borderColor

            ColumnLayout {
                anchors.fill: parent
                spacing: 6
                Item { Layout.fillWidth: true; Layout.preferredHeight: 8 }
                RowLayout {
                    Layout.fillWidth: true; Layout.leftMargin: 10; Layout.rightMargin: 10
                    Text { text: "可复用类型"; color: root.inkColor; font.bold: true; font.family: HyPrototypeTheme.headingFont; font.pixelSize: 14 }
                    Item { Layout.fillWidth: true }
                    Button {
                        text: "新建"
                        font.family: HyPrototypeTheme.bodyFont
                        onClicked: root.newDraft()
                    }
                }
                ListView {
                    Layout.fillWidth: true; Layout.fillHeight: true
                    Layout.leftMargin: 8; Layout.rightMargin: 8
                    model: root.types
                    spacing: 4
                    clip: true
                    delegate: Rectangle {
                        required property var modelData
                        width: ListView.view.width
                        implicitHeight: 46
                        radius: 6
                        color: (modelData.id === root.selectedId) ? HyPrototypeTheme.rowActive : root.panelAltColor
                        border.width: 1; border.color: root.borderColor
                        MouseArea {
                            anchors.fill: parent
                            onClicked: root.selectType(modelData.id)
                        }
                        RowLayout {
                            anchors.fill: parent; anchors.leftMargin: 8; anchors.rightMargin: 6
                            Column {
                                Layout.fillWidth: true
                                Text { text: modelData.name || modelData.id; color: root.inkColor; font.family: HyPrototypeTheme.bodyFont; font.pixelSize: 12 }
                                Text {
                                    text: (modelData.category || "") + " · " + ((modelData.bindingModels || []).length) + " 默认绑定"
                                    color: root.mutedColor; font.family: HyPrototypeTheme.bodyFont; font.pixelSize: 10
                                }
                            }
                            Button {
                                text: "删"
                                font.family: HyPrototypeTheme.bodyFont; font.pixelSize: 10
                                onClicked: root.deleteType(modelData.id)
                            }
                        }
                    }
                }
            }
        }

        // 右：编辑器
        Rectangle {
            Layout.fillWidth: true; Layout.fillHeight: true
            color: root.panelAltColor

            Flickable {
                anchors.fill: parent
                anchors.margins: 14
                contentHeight: editorCol.implicitHeight
                ScrollBar.vertical: ScrollBar { active: true }
                ColumnLayout {
                    id: editorCol
                    width: parent.width
                    spacing: 10

                    Text { text: root.selectedId ? ("编辑类型：" + root.selectedId) : "新建可复用类型"; color: root.inkColor; font.bold: true; font.family: HyPrototypeTheme.headingFont; font.pixelSize: 15 }

                    GridLayout {
                        columns: 2; Layout.fillWidth: true
                        columnSpacing: 10; rowSpacing: 8
                        Label { text: "类型 id"; color: root.mutedColor; font.family: HyPrototypeTheme.bodyFont }
                        TextField {
                            Layout.fillWidth: true
                            text: root.draft.id || ""
                            placeholderText: "如 user.pump.custom"
                            onTextChanged: root.draft = Object.assign({}, root.draft, { id: text })
                        }
                        Label { text: "显示名"; color: root.mutedColor; font.family: HyPrototypeTheme.bodyFont }
                        TextField {
                            Layout.fillWidth: true
                            text: root.draft.name || ""
                            onTextChanged: root.draft = Object.assign({}, root.draft, { name: text })
                        }
                        Label { text: "类别"; color: root.mutedColor; font.family: HyPrototypeTheme.bodyFont }
                        TextField {
                            Layout.fillWidth: true
                            text: root.draft.category || ""
                            onTextChanged: root.draft = Object.assign({}, root.draft, { category: text })
                        }
                        Label { text: "默认尺寸"; color: root.mutedColor; font.family: HyPrototypeTheme.bodyFont }
                        RowLayout {
                            TextField {
                                Layout.preferredWidth: 70
                                text: root.draft.defaultWidth ? String(root.draft.defaultWidth) : "160"
                                onTextChanged: root.draft = Object.assign({}, root.draft, { defaultWidth: text })
                            }
                            Text { text: "×"; color: root.mutedColor }
                            TextField {
                                Layout.preferredWidth: 70
                                text: root.draft.defaultHeight ? String(root.draft.defaultHeight) : "100"
                                onTextChanged: root.draft = Object.assign({}, root.draft, { defaultHeight: text })
                            }
                        }
                    }

                    // editableProperties
                    RowLayout {
                        Layout.fillWidth: true
                        Text { text: "默认可编辑属性（实例继承）"; color: root.inkColor; font.bold: true; font.family: HyPrototypeTheme.bodyFont; font.pixelSize: 12 }
                        Item { Layout.fillWidth: true }
                        Button { text: "添加属性"; font.family: HyPrototypeTheme.bodyFont; onClicked: root.addPropRow() }
                    }
                    Repeater {
                        model: root.draft.editableProperties || []
                        RowLayout {
                            Layout.fillWidth: true
                            TextField {
                                Layout.fillWidth: true
                                text: modelData.id
                                placeholderText: "属性 id，如 title"
                                onTextChanged: { const d = root.draft; d.editableProperties[index].id = text; root.draft = d }
                            }
                            TextField {
                                Layout.fillWidth: true
                                text: modelData.defaultValue
                                placeholderText: "默认值"
                                onTextChanged: { const d = root.draft; d.editableProperties[index].defaultValue = text; root.draft = d }
                            }
                            Button {
                                text: "×"
                                font.family: HyPrototypeTheme.bodyFont
                                onClicked: root.removePropRow(index)
                            }
                        }
                    }

                    // bindingModels
                    RowLayout {
                        Layout.fillWidth: true
                        Text { text: "默认绑定（sourceRef → targetProperty，实例继承）"; color: root.inkColor; font.bold: true; font.family: HyPrototypeTheme.bodyFont; font.pixelSize: 12 }
                        Item { Layout.fillWidth: true }
                        Button { text: "添加绑定"; font.family: HyPrototypeTheme.bodyFont; onClicked: root.addBindingRow() }
                    }
                    Repeater {
                        model: root.draft.bindingModels || []
                        RowLayout {
                            Layout.fillWidth: true
                            TextField {
                                Layout.fillWidth: true
                                text: modelData.sourceRef
                                placeholderText: "sourceRef，如 pump.pressure"
                                onTextChanged: { const d = root.draft; d.bindingModels[index].sourceRef = text; root.draft = d }
                            }
                            Text { text: "→"; color: root.mutedColor }
                            TextField {
                                Layout.fillWidth: true
                                text: modelData.targetProperty
                                placeholderText: "targetProperty"
                                onTextChanged: { const d = root.draft; d.bindingModels[index].targetProperty = text; root.draft = d }
                            }
                            Button {
                                text: "×"
                                font.family: HyPrototypeTheme.bodyFont
                                onClicked: root.removeBindingRow(index)
                            }
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        Button {
                            text: "保存到本工程"
                            font.family: HyPrototypeTheme.bodyFont
                            onClicked: root.saveDraft()
                        }
                        Text { text: root.statusText; color: root.mutedColor; font.family: HyPrototypeTheme.bodyFont; font.pixelSize: 11; wrapMode: Text.Wrap; Layout.fillWidth: true }
                    }
                }
            }
        }
    }
}

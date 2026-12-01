pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Huayan.DesignSystem 1.0

// 首页是工程入口台：顶部三选一决定用户意图，下方统一内容区只显示该意图需要的信息。
// 用户不会在首页看到多个职责混杂的区域；也不需要从首页跳到另一个向导页。
Rectangle {
    id: root

    property var workbench: ({})
    property string currentProjectName: ""
    property bool projectReady: false
    property bool prototypeMode: false
    property var publishBoundary: ({})
    property var recentProjects: []
    property var templates: []
    property string draftName: "未命名工程"
    property string entryMode: "open"
    property int selectedTemplateIndex: 0

    readonly property var templateLabels: {
        const labels = []
        const items = root.templates || []
        for (let i = 0; i < items.length; ++i)
            labels.push(String((items[i] || {}).label || ("工程模板 " + (i + 1))))
        return labels
    }
    readonly property var selectedTemplate: {
        const items = root.templates || []
        const idx = root.selectedTemplateIndex
        return (idx >= 0 && idx < items.length) ? items[idx] : ({})
    }
    readonly property string selectedTemplateKey: String(root.selectedTemplate.key || "")

    signal newProjectRequested()
    signal templateProjectRequested()
    signal openProjectRequested()
    signal openSampleRequested()
    signal openRecentRequested(string filePath)
    signal runProjectRequested()
    signal createBlankProjectRequested(string name)
    signal createFromTemplateRequested(string key, string name)
    signal returnCurrentProjectRequested()
    signal closeCurrentProjectRequested()

    color: HyTokens.surfaceCanvas

    onTemplatesChanged: {
        if (root.selectedTemplateIndex < 0 || root.selectedTemplateIndex >= root.templateLabels.length)
            root.selectedTemplateIndex = 0
    }

    function fileName(raw) {
        const text = String(raw || "").replace(/\\/g, "/")
        const parts = text.split("/")
        return parts.length > 0 ? parts[parts.length - 1] : ""
    }

    function compactPath(raw) {
        const text = String(raw || "").replace(/\\/g, "/")
        const parts = text.split("/").filter(function (p) { return p.length > 0 })
        if (parts.length === 0) return "本地工程"
        if (parts.length === 1) return parts[0]
        return parts[parts.length - 2] + "/" + parts[parts.length - 1]
    }

    function accessText(raw) {
        const n = Number(raw || 0)
        if (n > 0) return "最近访问 " + Qt.formatDateTime(new Date(n), "yyyy-MM-dd hh:mm")
        return "尚未记录访问时间"
    }

    function modeTitle(mode) {
        if (mode === "template") return "从模板创建新项目"
        if (mode === "blank") return "新建空白项目"
        return "打开项目"
    }

    function modeSummary(mode) {
        if (mode === "template") return "从工程模板铸造独立项目"
        if (mode === "blank") return "从零建立空白工程"
        return "继续本地工程"
    }

    function modeGlyph(mode) {
        if (mode === "template") return "◇"
        if (mode === "blank") return "＋"
        return "▤"
    }

    component ModeSegment: Button {
        id: segment
        required property string mode
        property string stableName: ""
        signal modeSelected(string mode)

        Layout.fillWidth: true
        Layout.preferredHeight: 62
        padding: 0
        hoverEnabled: true
        objectName: segment.stableName
        text: root.modeTitle(segment.mode)
        Accessible.role: Accessible.Button
        Accessible.name: root.modeTitle(segment.mode)
        Accessible.description: root.modeSummary(segment.mode)
        Accessible.focusable: true
        onClicked: segment.modeSelected(segment.mode)

        background: Rectangle {
            color: root.entryMode === segment.mode ? HyTokens.brandPrimaryHover
                   : segment.hovered ? Qt.rgba(1, 1, 1, 0.08) : "transparent"
            Rectangle {
                anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom
                height: 2
                color: root.entryMode === segment.mode ? HyTokens.textOnAccent : "transparent"
            }
        }
        contentItem: RowLayout {
            spacing: 8
            Text {
                Layout.preferredWidth: 24
                text: root.modeGlyph(segment.mode)
                color: HyTokens.textOnAccent
                font.pixelSize: 18
                font.family: HyTokens.fontFamily
                horizontalAlignment: Text.AlignHCenter
            }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 1
                Text {
                    text: root.modeTitle(segment.mode)
                    color: HyTokens.textOnAccent
                    font.pixelSize: 14
                    font.weight: HyTokens.fontWeightTitle
                    font.family: HyTokens.fontFamily
                    Layout.fillWidth: true
                    elide: Text.ElideRight
                }
                Text {
                    visible: welcomeFlick.width >= 1000
                    text: root.modeSummary(segment.mode)
                    color: HyTokens.brandSoft
                    font.pixelSize: 10
                    font.family: HyTokens.fontFamily
                    Layout.fillWidth: true
                    elide: Text.ElideRight
                }
            }
        }
    }

    component SectionTitle: Text {
        required property string label
        text: label
        color: HyTokens.textPrimary
        font.pixelSize: 15
        font.weight: HyTokens.fontWeightTitle
        font.family: HyTokens.fontFamily
        Layout.fillWidth: true
    }

    component SmallButton: Button {
        id: smallButton
        required property string label
        property string stableName: ""
        property bool emphasized: false
        signal actionClicked()

        Layout.preferredHeight: 34
        padding: 0
        leftPadding: 12
        rightPadding: 12
        hoverEnabled: true
        objectName: smallButton.stableName
        text: smallButton.label
        Accessible.role: Accessible.Button
        Accessible.name: smallButton.label
        Accessible.focusable: true
        onClicked: smallButton.actionClicked()
        background: Rectangle {
            radius: HyTokens.radiusSm
            color: smallButton.emphasized
                   ? (smallButton.hovered ? HyTokens.brandPrimaryHover : HyTokens.brandPrimary)
                   : (smallButton.hovered ? HyTokens.surfacePanelAlt : HyTokens.surfacePanel)
            border.width: 1
            border.color: smallButton.emphasized ? HyTokens.brandPrimary : HyTokens.borderSubtle
        }
        contentItem: Text {
            text: smallButton.label
            color: smallButton.emphasized ? HyTokens.textOnAccent : HyTokens.textPrimary
            font.pixelSize: HyTokens.fontSizeControl
            font.bold: true
            font.family: HyTokens.fontFamily
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }
    }

    Flickable {
        id: welcomeFlick
        anchors.fill: parent
        contentWidth: welcomeFlick.width
        contentHeight: Math.max(welcomeFlick.height, mainColumn.implicitHeight + 48)
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: ScrollBar {}

        ColumnLayout {
            id: mainColumn
            width: Math.max(360, Math.min(welcomeFlick.width - 64, 1320))
            x: Math.max(32, (welcomeFlick.width - width) / 2)
            y: Math.max(20, (welcomeFlick.height - mainColumn.implicitHeight) / 2)
            spacing: 12

            RowLayout {
                Layout.fillWidth: true
                Item { Layout.fillWidth: true }
                Rectangle {
                    Layout.preferredHeight: 28
                    Layout.preferredWidth: statePillText.implicitWidth + 20
                    radius: 14
                    color: HyTokens.brandSoft
                    border.width: 1
                    border.color: HyTokens.borderSubtle
                    Text {
                        id: statePillText
                        anchors.centerIn: parent
                        text: root.workbench.identity && root.workbench.identity.hasProject
                              ? "当前：" + root.workbench.identity.name : "未打开工程"
                        color: HyTokens.textPrimary
                        font.pixelSize: HyTokens.fontSizeCaption
                        font.family: HyTokens.fontFamily
                    }
                }
                SmallButton {
                    visible: root.workbench.commands && root.workbench.commands.canReturnCurrentProject
                    label: "返回当前工程"
                    stableName: "homeReturnCurrentProject"
                    emphasized: true
                    onActionClicked: root.returnCurrentProjectRequested()
                }
                SmallButton {
                    visible: root.workbench.commands && root.workbench.commands.canCloseCurrentProject
                    label: "关闭当前工程"
                    stableName: "homeCloseCurrentProject"
                    onActionClicked: root.closeCurrentProjectRequested()
                }
            }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 62
                radius: HyTokens.radiusMd
                color: HyTokens.brandPrimary
                border.width: 1
                border.color: HyTokens.brandPrimary
                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 4
                    spacing: 4
                    ModeSegment {
                        mode: "open"
                        stableName: "p01Mode-open"
                        onModeSelected: function(mode) { root.entryMode = mode }
                    }
                    ModeSegment {
                        mode: "template"
                        stableName: "p01Mode-template"
                        onModeSelected: function(mode) { root.entryMode = mode }
                    }
                    ModeSegment {
                        mode: "blank"
                        stableName: "p01Mode-blank"
                        onModeSelected: function(mode) { root.entryMode = mode }
                    }
                }
            }

            Rectangle {
                id: contentPanel
                Layout.fillWidth: true
                implicitHeight: root.entryMode === "blank" ? 176
                                : (root.entryMode === "template" ? Math.max(240, Math.min(320, welcomeFlick.height - 540))
                                   : Math.max(280, Math.min(360, welcomeFlick.height - 540)))
                radius: HyTokens.radiusMd
                color: HyTokens.surfacePanel
                border.width: 1
                border.color: HyTokens.borderSubtle

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 18
                    spacing: 12

                    RowLayout {
                        Layout.fillWidth: true
                        SectionTitle {
                            label: root.entryMode === "template" ? "选择工程模板"
                                   : root.entryMode === "blank" ? "新建空白项目" : "最近工程"
                        }
                        Text {
                            text: root.entryMode === "template"
                                  ? "模板铸造独立工程身份，不运行示例"
                                  : (root.entryMode === "blank" ? "建立一张可编辑画面的独立工程" : "点击继续上次工作")
                            color: HyTokens.textSecondary
                            font.pixelSize: HyTokens.fontSizeCaption
                            font.family: HyTokens.fontFamily
                        }
                        Item { Layout.fillWidth: true }
                        SmallButton {
                            visible: root.entryMode === "open"
                            label: "打开其他工程文件"
                            stableName: "p01Entry-open"
                            emphasized: true
                            onActionClicked: root.openProjectRequested()
                        }
                    }

                    // 打开项目：单一内容区只显示最近工程。
                    GridLayout {
                        visible: root.entryMode === "open"
                        Layout.fillWidth: true
                        Layout.alignment: Qt.AlignTop
                        columns: welcomeFlick.width >= 1100 ? 3 : (welcomeFlick.width >= 760 ? 2 : 1)
                        rowSpacing: 10
                        columnSpacing: 10

                        Repeater {
                            model: root.entryMode === "open" ? root.recentProjects : []
                            delegate: Button {
                                id: recentCard
                                required property var modelData
                                Layout.fillWidth: true
                                Layout.preferredHeight: 76
                                padding: 0
                                leftPadding: 12
                                rightPadding: 12
                                hoverEnabled: true
                                enabled: modelData.available !== false
                                objectName: "homeRecentProject"
                                Accessible.role: Accessible.Button
                                Accessible.name: String(modelData.name || root.fileName(modelData.path) || "工程")
                                Accessible.description: root.accessText(modelData.lastAccess)
                                Accessible.focusable: true
                                onClicked: root.openRecentRequested(String(modelData.path || ""))
                                background: Rectangle {
                                    radius: HyTokens.radiusSm
                                    color: !recentCard.enabled ? HyTokens.fillReadOnly
                                          : recentCard.hovered ? HyTokens.surfacePanelAlt : HyTokens.fillReadOnly
                                    border.width: 1
                                    border.color: recentCard.enabled ? HyTokens.borderSubtle : HyTokens.stateCritical
                                }
                                contentItem: RowLayout {
                                    spacing: 8
                                    Rectangle {
                                        Layout.preferredWidth: 3
                                        Layout.fillHeight: true
                                        radius: 2
                                        color: recentCard.enabled ? HyTokens.brandPrimary : HyTokens.stateCritical
                                    }
                                    ColumnLayout {
                                        Layout.fillWidth: true
                                        spacing: 3
                                        Text {
                                            text: String(modelData.name || root.fileName(modelData.path) || "未命名工程")
                                            color: HyTokens.textPrimary
                                            font.pixelSize: HyTokens.fontSizeControl
                                            font.weight: HyTokens.fontWeightControl
                                            font.family: HyTokens.fontFamily
                                            Layout.fillWidth: true
                                            elide: Text.ElideRight
                                        }
                                        Text {
                                            text: root.compactPath(modelData.path)
                                            color: HyTokens.textSecondary
                                            font.pixelSize: 10
                                            font.family: HyTokens.fontFamily
                                            Layout.fillWidth: true
                                            elide: Text.ElideMiddle
                                        }
                                        Text {
                                            text: root.accessText(modelData.lastAccess)
                                            color: HyTokens.textDisabled
                                            font.pixelSize: 10
                                            font.family: HyTokens.fontFamily
                                            Layout.fillWidth: true
                                        }
                                    }
                                    Text {
                                        visible: recentCard.enabled
                                        text: "→"
                                        color: HyTokens.brandPrimary
                                        font.pixelSize: 18
                                        font.family: HyTokens.fontFamily
                                    }
                                }
                            }
                        }
                        Rectangle {
                            visible: root.recentProjects.length === 0
                            Layout.fillWidth: true
                            Layout.columnSpan: welcomeFlick.width >= 1100 ? 3 : (welcomeFlick.width >= 760 ? 2 : 1)
                            Layout.preferredHeight: 120
                            radius: HyTokens.radiusSm
                            color: HyTokens.fillReadOnly
                            border.width: 1
                            border.color: HyTokens.borderSubtle
                            Text {
                                anchors.centerIn: parent
                                text: "尚无最近工程。打开项目后，会显示在这里。"
                                color: HyTokens.textDisabled
                                font.pixelSize: HyTokens.fontSizeCaption
                                font.family: HyTokens.fontFamily
                            }
                        }
                    }

                    // 模板模式：只显示命名、模板列表和创建动作。
                    ColumnLayout {
                        visible: root.entryMode === "template"
                        Layout.fillWidth: true
                        Layout.alignment: Qt.AlignTop
                        spacing: 10
                        RowLayout {
                            Layout.fillWidth: true
                            Text {
                                text: "新工程名称"
                                color: HyTokens.textSecondary
                                font.pixelSize: HyTokens.fontSizeCaption
                                font.family: HyTokens.fontFamily
                            }
                            TextField {
                                id: templateNameField
                                objectName: "homeTemplateNameField"
                                Layout.fillWidth: true
                                text: root.draftName
                                placeholderText: "输入工程名称"
                                selectByMouse: true
                                onTextChanged: root.draftName = text
                                background: Rectangle {
                                    radius: HyTokens.radiusSm
                                    color: HyTokens.surfacePanel
                                    border.width: 1
                                    border.color: parent.activeFocus ? HyTokens.borderFocus : HyTokens.borderStrong
                                }
                            }
                        }
                        Repeater {
                            model: root.entryMode === "template" ? root.templates : []
                            delegate: Rectangle {
                                required property var modelData
                                Layout.fillWidth: true
                                Layout.preferredHeight: 58
                                radius: HyTokens.radiusSm
                                color: templateRowHover.hovered ? HyTokens.surfacePanelAlt : HyTokens.fillReadOnly
                                border.width: 1
                                border.color: HyTokens.borderSubtle
                                RowLayout {
                                    anchors.fill: parent
                                    anchors.margins: 10
                                    ColumnLayout {
                                        Layout.fillWidth: true
                                        spacing: 2
                                        Text {
                                            text: String(modelData.label || "工程模板")
                                            color: HyTokens.textPrimary
                                            font.pixelSize: HyTokens.fontSizeControl
                                            font.weight: HyTokens.fontWeightControl
                                            font.family: HyTokens.fontFamily
                                            Layout.fillWidth: true
                                            elide: Text.ElideRight
                                        }
                                        Text {
                                            text: String(modelData.description || "铸造独立可编辑工程")
                                            color: HyTokens.textSecondary
                                            font.pixelSize: 10
                                            font.family: HyTokens.fontFamily
                                            Layout.fillWidth: true
                                            elide: Text.ElideRight
                                        }
                                    }
                                    SmallButton {
                                        label: "创建"
                                        stableName: "homeTemplateCreate"
                                        emphasized: true
                                        onActionClicked: root.createFromTemplateRequested(modelData.key,
                                            templateNameField.text.trim() || String(modelData.label || "模板工程"))
                                    }
                                }
                                HoverHandler { id: templateRowHover }
                            }
                        }
                        Text {
                            visible: root.templates.length === 0
                            text: "未找到随程序提供的工程模板。"
                            color: HyTokens.stateWarning
                            font.pixelSize: HyTokens.fontSizeCaption
                            font.family: HyTokens.fontFamily
                        }
                    }

                    // 空白模式：只显示命名和一个直接创建动作。
                    ColumnLayout {
                        visible: root.entryMode === "blank"
                        Layout.fillWidth: true
                        Layout.alignment: Qt.AlignTop
                        spacing: 10
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 10
                            Text {
                                text: "新工程名称"
                                color: HyTokens.textSecondary
                                font.pixelSize: HyTokens.fontSizeCaption
                                font.family: HyTokens.fontFamily
                            }
                            TextField {
                                id: blankNameField
                                objectName: "homeBlankNameField"
                                Layout.fillWidth: true
                                Layout.preferredHeight: 36
                                text: root.draftName
                                placeholderText: "输入工程名称"
                                selectByMouse: true
                                onTextChanged: root.draftName = text
                                background: Rectangle {
                                    radius: HyTokens.radiusSm
                                    color: HyTokens.surfacePanel
                                    border.width: 1
                                    border.color: parent.activeFocus ? HyTokens.borderFocus : HyTokens.borderStrong
                                }
                            }
                            SmallButton {
                                label: "创建空白项目"
                                stableName: "homeCreateBlank"
                                emphasized: true
                                onActionClicked: root.createBlankProjectRequested(blankNameField.text.trim() || "未命名工程")
                            }
                        }
                        Text {
                            Layout.fillWidth: true
                            text: "创建后直接进入项目驾驶舱；模板原件不会被修改。"
                            color: HyTokens.textDisabled
                            font.pixelSize: 10
                            font.family: HyTokens.fontFamily
                        }
                    }
                }
            }
        }
    }
}

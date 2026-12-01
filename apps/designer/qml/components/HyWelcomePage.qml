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

    // 摘要只消费真实工程元数据：描述 > 行业/场景 > 生命周期状态。
    // 不从工程名猜测行业或规模，不伪造缩略图。
    function projectSummary(item) {
        const data = item || {}
        const description = String(data.description || "").trim()
        if (description.length > 0) return description
        const industry = String(data.industry || "").trim()
        const scenario = String(data.scenario || "").trim()
        if (industry.length > 0 && scenario.length > 0) return industry + " · " + scenario
        if (industry.length > 0) return industry + " · 本地工程"
        if (scenario.length > 0) return scenario + " · 本地工程"
        const status = String(data.status || "").toLowerCase()
        if (status === "active") return "活动工程 · 本地可继续"
        if (status === "frozen") return "冻结工程 · 本地可继续"
        if (status === "draft") return "草稿工程 · 本地可继续"
        return "本地工程 · 可继续编辑"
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
        Layout.preferredHeight: 56
        padding: 0
        hoverEnabled: true
        objectName: segment.stableName
        text: root.modeTitle(segment.mode)
        Accessible.role: Accessible.Button
        Accessible.name: root.modeTitle(segment.mode)
        Accessible.description: root.modeSummary(segment.mode)
        Accessible.focusable: true
        onClicked: segment.modeSelected(segment.mode)

        readonly property bool selectedMode: root.entryMode === segment.mode

        background: Rectangle {
            color: segment.selectedMode ? HyTokens.selectionBackground
                   : segment.hovered ? HyTokens.surfacePanelAlt : HyTokens.surfacePanel
            border.width: segment.selectedMode ? 1 : 0
            border.color: segment.selectedMode ? HyTokens.brandPrimary : HyTokens.borderSubtle
            Rectangle {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                height: segment.selectedMode ? 2 : 1
                color: segment.selectedMode ? HyTokens.brandPrimary : HyTokens.borderSubtle
            }
            Rectangle {
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                width: 1
                color: HyTokens.borderSubtle
                visible: segment.mode !== "blank"
            }
        }
        contentItem: RowLayout {
            anchors.leftMargin: HyTokens.spaceMd
            anchors.rightMargin: HyTokens.spaceMd
            spacing: HyTokens.spaceSm
            Text {
                Layout.preferredWidth: 20
                text: root.modeGlyph(segment.mode)
                color: segment.selectedMode ? HyTokens.brandPrimary : HyTokens.textSecondary
                font.pixelSize: HyTokens.fontSizeBody
                font.family: HyTokens.fontFamily
                horizontalAlignment: Text.AlignHCenter
            }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: HyTokens.spaceXs / 2
                Text {
                    text: root.modeTitle(segment.mode)
                    color: segment.selectedMode ? HyTokens.brandPrimary : HyTokens.textPrimary
                    font.pixelSize: HyTokens.fontSizeBody
                    font.weight: segment.selectedMode ? HyTokens.fontWeightTitle : HyTokens.fontWeightControl
                    font.family: HyTokens.fontFamily
                    Layout.fillWidth: true
                    elide: Text.ElideRight
                }
                Text {
                    visible: welcomeFlick.width >= 1000
                    text: root.modeSummary(segment.mode)
                    color: segment.selectedMode ? HyTokens.textSecondary : HyTokens.textDisabled
                    font.pixelSize: HyTokens.fontSizeCaption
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
        font.pixelSize: HyTokens.fontSizePanelTitle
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

        Layout.preferredHeight: HyTokens.controlHeightMd
        padding: 0
        leftPadding: HyTokens.controlPaddingX
        rightPadding: HyTokens.controlPaddingX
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
            // Human 决策：顶部对齐、4/8 栅格、工程 IDE 布局，不居中、不随内容移动。
            // 高度由窗口决定而非模式决定；三模式切换只替换内容，不移动或缩放容器。
            width: Math.max(360, Math.min(welcomeFlick.width - 64, 1320))
            x: Math.max(32, (welcomeFlick.width - width) / 2)
            y: HyTokens.spaceXl
            height: Math.max(420, welcomeFlick.height - HyTokens.spaceXl * 2)
            spacing: HyTokens.spaceLg

            RowLayout {
                Layout.fillWidth: true
                Layout.preferredHeight: 32
                Item { Layout.fillWidth: true }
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
                objectName: "homeModeSwitch"
                Layout.fillWidth: true
                Layout.preferredHeight: 56
                Layout.minimumHeight: 56
                Layout.maximumHeight: 56
                radius: HyTokens.radiusSm
                color: HyTokens.surfacePanel
                border.width: 1
                border.color: HyTokens.borderSubtle
                clip: true
                RowLayout {
                    anchors.fill: parent
                    spacing: 0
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
                objectName: "homeContentPanel"
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.minimumHeight: 352
                radius: HyTokens.radiusMd
                color: HyTokens.surfacePanel
                border.width: 1
                border.color: HyTokens.borderSubtle

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: HyTokens.spaceLg
                    spacing: HyTokens.spaceMd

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
                            label: root.workbench.identity && root.workbench.identity.hasProject
                                   ? "打开其他工程文件" : "打开工程文件"
                            stableName: "p01Entry-open"
                            emphasized: true
                            onActionClicked: root.openProjectRequested()
                        }
                    }

                    // 打开项目：单列任务行。语义是“恢复工程会话”，不是创建，不使用无事实支撑的缩略图。
                    Flickable {
                        id: recentList
                        visible: root.entryMode === "open"
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        boundsBehavior: Flickable.StopAtBounds
                        contentWidth: width
                        contentHeight: Math.max(height, recentListContent.implicitHeight)
                        ScrollBar.vertical: ScrollBar {}

                        Item {
                            id: recentListContent
                            width: recentList.width
                            implicitHeight: recentColumn.implicitHeight + 8

                            ColumnLayout {
                                id: recentColumn
                                anchors.left: parent.left
                                anchors.right: parent.right
                                anchors.top: parent.top
                                anchors.topMargin: 4
                                spacing: 8

                                Repeater {
                                    model: root.entryMode === "open" ? root.recentProjects : []
                                    delegate: Rectangle {
                                        id: recentRow
                                        required property var modelData
                                        property bool pathExpanded: false
                                        Layout.fillWidth: true
                                        Layout.preferredHeight: 64
                                        Layout.minimumHeight: 64
                                        Layout.maximumHeight: 64
                                        radius: HyTokens.radiusSm
                                        color: modelData.available === false ? HyTokens.fillReadOnly : HyTokens.surfacePanel
                                        border.width: 1
                                        border.color: modelData.available === false ? HyTokens.stateCritical : HyTokens.borderSubtle

                                        Button {
                                            id: openRecentButton
                                            anchors.left: parent.left
                                            anchors.top: parent.top
                                            anchors.bottom: parent.bottom
                                            anchors.right: pathToggle.left
                                            anchors.margins: 0
                                            padding: 0
                                            leftPadding: 16
                                            rightPadding: 12
                                            hoverEnabled: true
                                            enabled: modelData.available !== false
                                            objectName: "homeRecentProject"
                                            Accessible.role: Accessible.Button
                                            Accessible.name: String(modelData.name || root.fileName(modelData.path) || "工程")
                                            Accessible.description: root.projectSummary(modelData)
                                            Accessible.focusable: true
                                            onClicked: root.openRecentRequested(String(modelData.path || ""))
                                            background: Rectangle { color: "transparent" }
                                            contentItem: RowLayout {
                                                spacing: 12
                                                ColumnLayout {
                                                    Layout.fillWidth: true
                                                    spacing: 4
                                                    Text {
                                                        text: String(modelData.name || root.fileName(modelData.path) || "未命名工程")
                                                        color: HyTokens.textPrimary
                                                        font.pixelSize: HyTokens.fontSizeBody
                                                        font.weight: HyTokens.fontWeightControl
                                                        font.family: HyTokens.fontFamily
                                                        Layout.fillWidth: true
                                                        elide: Text.ElideRight
                                                    }
                                                    Text {
                                                        text: root.projectSummary(modelData)
                                                        color: HyTokens.textSecondary
                                                        font.pixelSize: HyTokens.fontSizeCaption
                                                        font.family: HyTokens.fontFamily
                                                        Layout.fillWidth: true
                                                        elide: Text.ElideRight
                                                    }
                                                    Text {
                                                        visible: recentRow.pathExpanded
                                                        text: root.compactPath(modelData.path)
                                                        color: HyTokens.textDisabled
                                                        font.pixelSize: HyTokens.fontSizeCaption
                                                        font.family: HyTokens.fontCodeFamily
                                                        Layout.fillWidth: true
                                                        elide: Text.ElideMiddle
                                                    }
                                                }
                                                Text {
                                                    visible: openRecentButton.enabled
                                                    text: "打开"
                                                    color: HyTokens.brandPrimary
                                                    font.pixelSize: HyTokens.fontSizeControl
                                                    font.weight: HyTokens.fontWeightControl
                                                    font.family: HyTokens.fontFamily
                                                }
                                            }
                                        }

                                        Button {
                                            id: pathToggle
                                            anchors.right: parent.right
                                            anchors.top: parent.top
                                            anchors.bottom: parent.bottom
                                            width: 64
                                            padding: 0
                                            objectName: "homeRecentPathToggle"
                                            text: recentRow.pathExpanded ? "收起" : "路径"
                                            enabled: modelData.available !== false
                                            Accessible.role: Accessible.Button
                                            Accessible.name: text
                                            Accessible.focusable: true
                                            onClicked: recentRow.pathExpanded = !recentRow.pathExpanded
                                            background: Rectangle {
                                                color: pathToggle.hovered ? HyTokens.surfacePanelAlt : "transparent"
                                            }
                                            contentItem: Text {
                                                text: parent.text
                                                color: HyTokens.textSecondary
                                                font.pixelSize: HyTokens.fontSizeCaption
                                                font.family: HyTokens.fontFamily
                                                horizontalAlignment: Text.AlignHCenter
                                                verticalAlignment: Text.AlignVCenter
                                            }
                                        }
                                    }
                                }

                                Rectangle {
                                    visible: root.recentProjects.length === 0
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: 120
                                    radius: HyTokens.radiusSm
                                    color: HyTokens.fillReadOnly
                                    border.width: 1
                                    border.color: HyTokens.borderSubtle
                                    Text {
                                        anchors.centerIn: parent
                                        text: "尚无最近工程。打开工程文件后，会显示在这里。"
                                        color: HyTokens.textDisabled
                                        font.pixelSize: HyTokens.fontSizeCaption
                                        font.family: HyTokens.fontFamily
                                    }
                                }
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
                                            font.pixelSize: HyTokens.fontSizeCaption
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
                            text: "创建后直接进入项目驾驶舱；工程文件保存在本地。"
                            color: HyTokens.textDisabled
                            font.pixelSize: HyTokens.fontSizeCaption
                            font.family: HyTokens.fontFamily
                        }
                    }
                }
            }
        }
    }
}

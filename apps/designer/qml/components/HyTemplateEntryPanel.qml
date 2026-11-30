pragma ComponentBehavior: Bound

// 模板中心：浏览随程序提供的工程模板，选择一个模板铸造独立可编辑工程身份。
// 这里不是 Qt Creator 式“样例运行”，也不是新建向导的重复入口。
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Huayan.DesignSystem 1.0

Rectangle {
    id: root
    color: HyTokens.surfaceCanvas

    property string currentProjectName: ""
    property bool projectReady: false
    property var templates: []
    property int initialMode: 1
    property string draftName: "未命名工程"
    property string searchQuery: ""

    property int mode: 1
    property string selectedTemplateKey: ""

    signal createBlankProjectRequested(string name)
    signal createFromTemplateRequested(string key, string name)
    signal importProjectRequested()
    signal backToEntryRequested()

    readonly property int modeBlank: 0
    readonly property int modeTemplate: 1
    readonly property int modeImport: 2

    readonly property var selectedTemplate: {
        const items = root.templates || []
        for (let i = 0; i < items.length; ++i)
            if (items[i] && items[i].key === root.selectedTemplateKey) return items[i]
        return items.length > 0 ? items[0] : ({})
    }
    readonly property int matchingTemplateCount: {
        const query = root.searchQuery.trim()
        const items = root.templates || []
        if (query.length === 0) return items.length
        let count = 0
        for (let i = 0; i < items.length; ++i)
            if (String((items[i] || {}).label || "").indexOf(query) >= 0) ++count
        return count
    }

    onInitialModeChanged: {
        root.mode = root.initialMode === root.modeBlank ? root.modeBlank
                    : root.initialMode === root.modeImport ? root.modeImport
                    : root.modeTemplate
    }

    onTemplatesChanged: {
        if (root.templates.length > 0 && root.selectedTemplateKey.length === 0)
            root.selectedTemplateKey = root.templates[0].key
    }

    Component.onCompleted: {
        root.mode = root.initialMode === root.modeBlank ? root.modeBlank
                    : root.initialMode === root.modeImport ? root.modeImport
                    : root.modeTemplate
        if (root.templates.length > 0 && root.selectedTemplateKey.length === 0)
            root.selectedTemplateKey = root.templates[0].key
    }

    function sourceName(raw) {
        const text = String(raw || "").replace(/\\/g, "/")
        const parts = text.split("/").filter(function (p) { return p.length > 0 })
        return parts.length > 0 ? parts[parts.length - 1] : "随程序提供"
    }

    component HeaderText: Text {
        color: HyTokens.textPrimary
        font.family: HyTokens.fontFamily
        Layout.fillWidth: true
    }

    component MutedText: Text {
        color: HyTokens.textSecondary
        font.family: HyTokens.fontFamily
        Layout.fillWidth: true
    }

    component SecondaryButton: Button {
        id: button
        required property string label
        property string stableName: ""

        Layout.preferredHeight: 34
        padding: 0
        leftPadding: 12
        rightPadding: 12
        hoverEnabled: true
        objectName: button.stableName
        text: button.label
        Accessible.role: Accessible.Button
        Accessible.name: button.label
        Accessible.focusable: true

        background: Rectangle {
            radius: HyTokens.radiusSm
            color: button.hovered ? HyTokens.surfacePanelAlt : HyTokens.surfacePanel
            border.width: 1
            border.color: HyTokens.borderSubtle
        }
        contentItem: Text {
            text: button.label
            color: HyTokens.textPrimary
            font.pixelSize: HyTokens.fontSizeControl
            font.bold: true
            font.family: HyTokens.fontFamily
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }
    }

    Flickable {
        id: templateFlick
        anchors.fill: parent
        contentWidth: templateFlick.width
        contentHeight: Math.max(templateFlick.height, mainColumn.implicitHeight + 40)
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: ScrollBar {}

        ColumnLayout {
            id: mainColumn
            width: Math.max(360, Math.min(templateFlick.width - 56, 1400))
            x: Math.max(28, (templateFlick.width - width) / 2)
            y: Math.max(22, (templateFlick.height - implicitHeight) / 2)
            spacing: 14

            RowLayout {
                Layout.fillWidth: true
                spacing: HyTokens.spaceMd
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 3
                    HeaderText {
                        text: root.mode === root.modeTemplate ? "工程模板中心" : "新建工程"
                        font.pixelSize: 22
                        font.weight: HyTokens.fontWeightTitle
                    }
                    MutedText {
                        text: root.mode === root.modeTemplate
                              ? "选择模板铸造独立可编辑工程；模板原件只读，不会改写。"
                              : "创建带一张可编辑画面的独立用户工程。"
                        font.pixelSize: HyTokens.fontSizeCaption
                        wrapMode: Text.WordWrap
                    }
                }
                SecondaryButton {
                    label: "返回项目入口"
                    stableName: "templateEntryBackButton"
                    onClicked: root.backToEntryRequested()
                }
            }

            Rectangle {
                visible: root.projectReady && root.currentProjectName.length > 0
                Layout.fillWidth: true
                implicitHeight: 34
                radius: HyTokens.radiusSm
                color: HyTokens.brandSoft
                border.width: 1
                border.color: HyTokens.borderSubtle
                MutedText {
                    anchors.left: parent.left
                    anchors.leftMargin: HyTokens.spaceMd
                    anchors.verticalCenter: parent.verticalCenter
                    text: "当前工程：" + root.currentProjectName + "（新建会建立另一个工程身份，不会覆盖当前工程）"
                    font.pixelSize: HyTokens.fontSizeCaption
                }
            }

            // 模板中心：左清单 + 右详情，避免首页与这里重复。
            RowLayout {
                visible: root.mode === root.modeTemplate
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 14

                Rectangle {
                    Layout.preferredWidth: 430
                    Layout.fillHeight: true
                    Layout.minimumHeight: 360
                    radius: HyTokens.radiusMd
                    color: HyTokens.surfacePanel
                    border.width: 1
                    border.color: HyTokens.borderSubtle

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 14
                        spacing: 10

                        RowLayout {
                            Layout.fillWidth: true
                            HeaderText {
                                text: "模板清单"
                                font.pixelSize: 14
                                font.weight: HyTokens.fontWeightTitle
                            }
                            MutedText {
                                text: root.templates.length + " 个"
                                font.pixelSize: HyTokens.fontSizeCaption
                                horizontalAlignment: Text.AlignRight
                            }
                        }

                        TextField {
                            id: templateSearch
                            objectName: "templateSearchField"
                            Layout.fillWidth: true
                            placeholderText: "搜索模板名称"
                            selectByMouse: true
                            onTextChanged: root.searchQuery = text
                            background: Rectangle {
                                radius: HyTokens.radiusSm
                                color: HyTokens.surfacePanel
                                border.width: 1
                                border.color: templateSearch.activeFocus ? HyTokens.borderFocus : HyTokens.borderStrong
                            }
                        }

                        Repeater {
                            id: templateList
                            model: root.templates
                            delegate: Rectangle {
                                id: card
                                required property var modelData
                                readonly property bool selected: root.selectedTemplateKey === modelData.key
                                readonly property bool matches: templateSearch.text.trim().length === 0
                                    || String(modelData.label || "").indexOf(templateSearch.text.trim()) >= 0

                                Layout.fillWidth: true
                                Layout.preferredHeight: 78
                                visible: card.matches
                                radius: HyTokens.radiusSm
                                color: card.selected ? HyTokens.selectionBackground : HyTokens.fillReadOnly
                                border.width: card.selected ? 2 : 1
                                border.color: card.selected ? HyTokens.brandPrimary : HyTokens.borderSubtle
                                objectName: "templateCard-" + String(modelData.key || "")

                                RowLayout {
                                    anchors.fill: parent
                                    anchors.margins: 10
                                    spacing: 10
                                    Rectangle {
                                        Layout.preferredWidth: 34
                                        Layout.preferredHeight: 34
                                        radius: HyTokens.radiusSm
                                        color: card.selected ? HyTokens.brandPrimary : HyTokens.brandSoft
                                        Text {
                                            anchors.centerIn: parent
                                            text: "◇"
                                            color: card.selected ? HyTokens.textOnAccent : HyTokens.brandPrimary
                                            font.pixelSize: 16
                                            font.family: HyTokens.fontFamily
                                        }
                                    }
                                    ColumnLayout {
                                        Layout.fillWidth: true
                                        spacing: 3
                                        Text {
                                            text: String(modelData.label || "工程模板")
                                            color: card.selected ? HyTokens.selectionText : HyTokens.textPrimary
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
                                }
                                HoverHandler { id: cardHover }
                                TapHandler { onTapped: root.selectedTemplateKey = modelData.key }
                            }
                        }

                        Rectangle {
                            visible: root.templates.length === 0 || root.matchingTemplateCount === 0
                            Layout.fillWidth: true
                            Layout.preferredHeight: 80
                            radius: HyTokens.radiusSm
                            color: HyTokens.fillReadOnly
                            border.width: 1
                            border.color: HyTokens.borderSubtle
                            MutedText {
                                anchors.centerIn: parent
                                text: root.templates.length === 0
                                      ? "未找到随程序提供的工程模板。"
                                      : "没有匹配的工程模板。"
                                font.pixelSize: HyTokens.fontSizeCaption
                            }
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.minimumHeight: 360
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
                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 3
                                HeaderText {
                                    text: String(root.selectedTemplate.label || "工程模板")
                                    font.pixelSize: 18
                                    font.weight: HyTokens.fontWeightTitle
                                }
                                MutedText {
                                    text: String(root.selectedTemplate.description || "从模板铸造独立可编辑工程")
                                    font.pixelSize: HyTokens.fontSizeCaption
                                    wrapMode: Text.WordWrap
                                }
                            }
                            Rectangle {
                                Layout.preferredWidth: 74
                                Layout.preferredHeight: 24
                                radius: 12
                                color: HyTokens.brandSoft
                                Text {
                                    anchors.centerIn: parent
                                    text: "只读模板"
                                    color: HyTokens.brandPrimary
                                    font.pixelSize: 10
                                    font.bold: true
                                    font.family: HyTokens.fontFamily
                                }
                            }
                        }

                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 152
                            radius: HyTokens.radiusSm
                            color: HyTokens.fillReadOnly
                            border.width: 1
                            border.color: HyTokens.borderSubtle

                            ColumnLayout {
                                anchors.fill: parent
                                anchors.margins: 14
                                spacing: 8
                                RowLayout {
                                    Layout.fillWidth: true
                                    Text {
                                        text: "创建结果"
                                        color: HyTokens.textPrimary
                                        font.pixelSize: 12
                                        font.bold: true
                                        font.family: HyTokens.fontFamily
                                        Layout.fillWidth: true
                                    }
                                    Text {
                                        text: "独立用户工程 · 模板原件不变"
                                        color: HyTokens.brandPrimary
                                        font.pixelSize: 10
                                        font.family: HyTokens.fontFamily
                                    }
                                }
                                GridLayout {
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true
                                    columns: 4
                                    rowSpacing: 8
                                    columnSpacing: 8
                                    Repeater {
                                        model: [
                                            "新工程身份",
                                            "独立工程文件",
                                            "可编辑画面",
                                            "对象与点位",
                                            "绑定关系",
                                            "连接拓扑",
                                            "校验记录",
                                            "预览配置"
                                        ]
                                        delegate: Rectangle {
                                            required property string modelData
                                            Layout.fillWidth: true
                                            Layout.fillHeight: true
                                            radius: HyTokens.radiusSm
                                            color: HyTokens.surfacePanel
                                            border.width: 1
                                            border.color: HyTokens.borderSubtle
                                            Text {
                                                anchors.centerIn: parent
                                                text: modelData
                                                color: HyTokens.textPrimary
                                                font.pixelSize: 10
                                                font.family: HyTokens.fontFamily
                                                elide: Text.ElideRight
                                            }
                                        }
                                    }
                                }
                            }
                        }

                        GridLayout {
                            Layout.fillWidth: true
                            columns: 2
                            rowSpacing: 6
                            columnSpacing: 10
                            MutedText { text: "来源"; font.pixelSize: 10 }
                            HeaderText { text: "随程序提供 · " + root.sourceName(root.selectedTemplate.source); font.pixelSize: 11 }
                            MutedText { text: "创建方式"; font.pixelSize: 10 }
                            HeaderText { text: "克隆内容并铸造新工程身份"; font.pixelSize: 11 }
                            MutedText { text: "原件保护"; font.pixelSize: 10 }
                            HeaderText { text: "不改写模板原件"; font.pixelSize: 11 }
                        }

                        Item { Layout.fillHeight: true }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 10
                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 4
                                MutedText { text: "新工程名称"; font.pixelSize: HyTokens.fontSizeCaption }
                                TextField {
                                    id: detailNameField
                                    objectName: "templateNameField"
                                    Layout.fillWidth: true
                                    text: root.draftName
                                    placeholderText: "请输入新工程名称"
                                    selectByMouse: true
                                    onTextChanged: root.draftName = text
                                    background: Rectangle {
                                        radius: HyTokens.radiusSm
                                        color: HyTokens.surfacePanel
                                        border.width: 1
                                        border.color: detailNameField.activeFocus ? HyTokens.borderFocus : HyTokens.borderStrong
                                    }
                                }
                            }
                            Button {
                                id: createButton
                                objectName: "templateCreateButton"
                                Layout.preferredWidth: 160
                                Layout.preferredHeight: 36
                                enabled: root.templates.length > 0 && detailNameField.text.trim().length > 0
                                text: "用此模板创建工程"
                                onClicked: root.createFromTemplateRequested(
                                    String(root.selectedTemplate.key || ""),
                                    detailNameField.text.trim())
                                background: Rectangle {
                                    radius: HyTokens.radiusSm
                                    color: createButton.enabled
                                          ? (createButton.hovered ? HyTokens.brandPrimaryHover : HyTokens.brandPrimary)
                                          : HyTokens.fillDisabled
                                }
                                contentItem: Text {
                                    text: createButton.text
                                    color: createButton.enabled ? HyTokens.textOnAccent : HyTokens.textDisabled
                                    font.pixelSize: HyTokens.fontSizeControl
                                    font.bold: true
                                    font.family: HyTokens.fontFamily
                                    horizontalAlignment: Text.AlignHCenter
                                    verticalAlignment: Text.AlignVCenter
                                }
                            }
                        }
                    }
                }
            }

            // 兼容旧入口：空白/导入仍可打开本页，但不再与模板中心混排。
            Rectangle {
                visible: root.mode !== root.modeTemplate
                Layout.fillWidth: true
                implicitHeight: fallbackColumn.implicitHeight + 28
                radius: HyTokens.radiusMd
                color: HyTokens.surfacePanel
                border.width: 1
                border.color: HyTokens.borderSubtle

                ColumnLayout {
                    id: fallbackColumn
                    anchors.fill: parent
                    anchors.margins: 18
                    spacing: 10
                    HeaderText {
                        text: root.mode === root.modeBlank ? "空白工程设置" : "导入工程"
                        font.pixelSize: 15
                        font.weight: HyTokens.fontWeightTitle
                    }
                    TextField {
                        id: fallbackNameField
                        visible: root.mode === root.modeBlank
                        Layout.fillWidth: true
                        text: root.draftName
                        placeholderText: "工程名称"
                        onTextChanged: root.draftName = text
                        background: Rectangle {
                            radius: HyTokens.radiusSm
                            color: HyTokens.surfacePanel
                            border.width: 1
                            border.color: fallbackNameField.activeFocus ? HyTokens.borderFocus : HyTokens.borderStrong
                        }
                    }
                    MutedText {
                        visible: root.mode === root.modeImport
                        text: "选择 .hy 工程文件后将经标准文件对话框显式打开；旧格式转换与迁移当前不可用。"
                        wrapMode: Text.WordWrap
                    }
                    Button {
                        objectName: "fallbackCreateButton"
                        Layout.preferredWidth: 170
                        Layout.preferredHeight: 36
                        enabled: root.mode === root.modeImport || fallbackNameField.text.trim().length > 0
                        text: root.mode === root.modeBlank ? "创建空白工程" : "选择工程文件"
                        onClicked: {
                            if (root.mode === root.modeBlank)
                                root.createBlankProjectRequested(fallbackNameField.text.trim())
                            else
                                root.importProjectRequested()
                        }
                        background: Rectangle {
                            radius: HyTokens.radiusSm
                            color: parent.enabled ? HyTokens.brandPrimary : HyTokens.fillDisabled
                        }
                        contentItem: Text {
                            text: parent.text
                            color: parent.enabled ? HyTokens.textOnAccent : HyTokens.textDisabled
                            font.pixelSize: HyTokens.fontSizeControl
                            font.bold: true
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                    }
                }
            }
        }
    }
}

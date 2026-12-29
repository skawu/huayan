pragma ComponentBehavior: Bound

// 模板中心：只从工程模板铸造独立可编辑工程身份。
// 模板不是运行示例；空白工程与打开工程属于首页/全局命令，不在这里重复。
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
    property string draftName: "未命名工程"
    property string searchQuery: ""
    property string selectedTemplateKey: ""
    property string selectedTemplateLabel: ""
    property string selectedTemplateDescription: ""
    property string selectedTemplateSource: ""

    // 仅保留测试兼容信号，不再作为可见入口。
    signal createBlankProjectRequested(string name)
    signal createFromTemplateRequested(string key, string name)
    signal importProjectRequested()
    signal backToEntryRequested()

    readonly property int matchingTemplateCount: {
        const query = root.searchQuery.trim()
        const items = root.templates || []
        if (query.length === 0) return items.length
        let count = 0
        for (let i = 0; i < items.length; ++i)
            if (String((items[i] || {}).label || "").indexOf(query) >= 0) ++count
        return count
    }
    readonly property bool selectedTemplateMatchesSearch: {
        const query = root.searchQuery.trim()
        if (query.length === 0) return true
        return root.selectedTemplateLabel.indexOf(query) >= 0
    }
    readonly property bool canCreate: root.matchingTemplateCount > 0
        && root.selectedTemplateMatchesSearch
        && root.draftName.trim().length > 0

    function firstMatchingTemplateKey() {
        const query = root.searchQuery.trim()
        const items = root.templates || []
        for (let i = 0; i < items.length; ++i) {
            const item = items[i] || {}
            if (query.length === 0 || String(item.label || "").indexOf(query) >= 0)
                return String(item.key || "")
        }
        return ""
    }

    function templateFor(key) {
        const items = root.templates || []
        for (let i = 0; i < items.length; ++i)
            if (items[i] && items[i].key === key) return items[i]
        return null
    }

    function templateLabel(key) {
        const item = root.templateFor(key)
        return item ? String(item.label || "") : ""
    }

    function templateDescription(key) {
        const item = root.templateFor(key)
        return item ? String(item.description || "") : "从模板铸造独立可编辑工程"
    }

    function templateSource(key) {
        const item = root.templateFor(key)
        return item ? String(item.source || "") : ""
    }

    function syncSelectedTemplate() {
        const item = root.templateFor(root.selectedTemplateKey)
        root.selectedTemplateLabel = item ? String(item.label || "") : ""
        root.selectedTemplateDescription = item ? String(item.description || "") : ""
        root.selectedTemplateSource = item ? String(item.source || "") : ""
    }

    function selectTemplate(key) {
        root.selectedTemplateKey = String(key || "")
        root.syncSelectedTemplate()
    }

    function applySearchSelection() {
        const query = root.searchQuery.trim()
        const items = root.templates || []
        let firstKey = ""
        for (let i = 0; i < items.length; ++i) {
            const item = items[i] || {}
            if (query.length === 0 || String(item.label || "").indexOf(query) >= 0) {
                firstKey = String(item.key || "")
                break
            }
        }
        if (firstKey.length === 0) {
            root.selectTemplate("")
            return
        }
        const current = root.templateFor(root.selectedTemplateKey)
        const currentMatches = current && String(current.label || "").indexOf(query) >= 0
        if (!currentMatches) root.selectTemplate(firstKey)
        else root.syncSelectedTemplate()
    }

    function sourceName(raw) {
        const text = String(raw || "").replace(/\\/g, "/")
        const parts = text.split("/").filter(function (p) { return p.length > 0 })
        return parts.length > 0 ? parts[parts.length - 1] : "随程序提供"
    }

    onTemplatesChanged: root.applySearchSelection()
    onSelectedTemplateKeyChanged: root.syncSelectedTemplate()
    onSearchQueryChanged: root.applySearchSelection()

    Component.onCompleted: root.applySearchSelection()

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
                        text: "工程模板中心"
                        font.pixelSize: 22
                        font.weight: HyTokens.fontWeightTitle
                    }
                    MutedText {
                        text: "选择模板铸造独立可编辑工程；模板原件只读，不会改写。"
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

            RowLayout {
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
                                text: root.matchingTemplateCount + " / " + root.templates.length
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
                            delegate: Button {
                                id: card
                                required property var modelData
                                readonly property bool selected: root.selectedTemplateKey === modelData.key
                                readonly property bool matches: templateSearch.text.trim().length === 0
                                    || String(modelData.label || "").indexOf(templateSearch.text.trim()) >= 0

                                Layout.fillWidth: true
                                Layout.preferredHeight: 78
                                visible: card.matches
                                padding: 0
                                hoverEnabled: true
                                objectName: "templateCard-" + String(modelData.key || "")
                                text: String(modelData.label || "工程模板")
                                Accessible.role: Accessible.Button
                                Accessible.name: String(modelData.label || "工程模板")
                                Accessible.description: String(modelData.description || "从模板铸造独立工程")
                                Accessible.focusable: true
                                onClicked: root.selectTemplate(modelData.key)

                                background: Rectangle {
                                    radius: HyTokens.radiusSm
                                    color: card.selected ? HyTokens.selectionBackground
                                          : (card.hovered ? HyTokens.surfacePanelAlt : HyTokens.fillReadOnly)
                                    border.width: card.selected ? 2 : 1
                                    border.color: card.selected ? HyTokens.brandPrimary : HyTokens.borderSubtle
                                }
                                contentItem: RowLayout {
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
                                            color: card.selected && HyTheme.isHighContrast ? HyTokens.selectionText : HyTokens.textSecondary
                                            font.pixelSize: HyTokens.fontSizeCaption
                                            font.family: HyTokens.fontFamily
                                            Layout.fillWidth: true
                                            elide: Text.ElideRight
                                        }
                                    }
                                }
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
                                    objectName: "templateDetailTitle"
                                    text: String(root.selectedTemplateLabel || "请先选择工程模板")
                                    font.pixelSize: 18
                                    font.weight: HyTokens.fontWeightTitle
                                }
                                MutedText {
                                    text: String(root.selectedTemplateDescription || "从模板铸造独立可编辑工程")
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
                            HeaderText { text: "随程序提供 · " + root.sourceName(root.selectedTemplateSource); font.pixelSize: 11 }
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
                                enabled: root.canCreate
                                text: "用此模板创建工程"
                                onClicked: root.createFromTemplateRequested(
                                    String(root.selectedTemplateKey || ""),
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
        }
    }
}

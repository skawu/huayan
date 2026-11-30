pragma ComponentBehavior: Bound

// 新建工程向导：从空白、真实模板或已有工程得到正确的用户工程身份。
// 所有动作都落到真实工程命令：
//   空白 → requestNewProject（createProject + 空白画面契约）
//   模板 → createFromTemplate（createProjectFromTemplate 铸造新身份/独立路径/克隆 content）
//   打开 → 标准 .hy 文件对话框（loadProject + beginEditing）
// 旧格式转换/迁移当前不可用，不以定时器或固定检查项模拟迁移结果。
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
    property int initialMode: 0

    signal createBlankProjectRequested(string name)
    signal createFromTemplateRequested(string key, string name)
    signal importProjectRequested()
    signal backToEntryRequested()

    readonly property int modeBlank: 0
    readonly property int modeTemplate: 1
    readonly property int modeImport: 2
    property int mode: 0
    property string selectedTemplateKey: ""
    property string draftName: "未命名工程"

    onInitialModeChanged: root.mode = root.initialMode

    onTemplatesChanged: {
        if (root.templates.length > 0 && root.selectedTemplateKey.length === 0)
            root.selectedTemplateKey = root.templates[0].key
    }
    Component.onCompleted: {
        root.mode = root.initialMode
        if (root.templates.length > 0 && root.selectedTemplateKey.length === 0)
            root.selectedTemplateKey = root.templates[0].key
    }

    readonly property bool canSubmit: root.mode === root.modeImport
        ? true
        : root.mode === root.modeBlank
          ? root.draftName.trim().length > 0
          : (root.templates.length > 0 && root.selectedTemplateKey.length > 0)

    component EntryCard: Rectangle {
        id: card
        required property string title
        required property string summary
        property bool chosen: false
        signal cardClicked()

        Layout.fillWidth: true
        implicitHeight: 76
        radius: HyTokens.radiusMd
        color: card.chosen ? HyTokens.selectionBackground : HyTokens.surfacePanel
        border.width: card.chosen ? 2 : 1
        border.color: card.chosen ? HyTokens.brandPrimary : HyTokens.borderSubtle

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: HyTokens.spaceMd
            spacing: 4

            Text {
                text: card.title
                color: card.chosen ? HyTokens.selectionText : HyTokens.textPrimary
                font.pixelSize: HyTokens.fontSizePanelTitle
                font.weight: HyTokens.fontWeightTitle
                font.family: HyTokens.fontFamily
                Layout.fillWidth: true
            }
            Text {
                text: card.summary
                color: HyTokens.textSecondary
                font.pixelSize: HyTokens.fontSizeCaption
                font.family: HyTokens.fontFamily
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
        }

        HoverHandler { id: cardHover }
        Rectangle {
            visible: cardHover.hovered && !card.chosen
            anchors.fill: parent
            radius: card.radius
            color: "transparent"
            border.width: 1
            border.color: HyTokens.borderStrong
        }
        TapHandler { onTapped: card.cardClicked() }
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

    Flickable {
        id: wizardFlick
        anchors.fill: parent
        contentWidth: wizardFlick.width
        contentHeight: content.implicitHeight + 40
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: ScrollBar {}

        ColumnLayout {
            id: content
            width: Math.max(320, Math.min(wizardFlick.width - 48, 1100))
            x: Math.max(24, (wizardFlick.width - width) / 2)
            y: 20
            spacing: HyTokens.spaceMd

            Text {
                text: "新建工程"
                color: HyTokens.textPrimary
                font.pixelSize: HyTokens.fontSizeWorkspaceTitle
                font.weight: HyTokens.fontWeightTitle
                font.family: HyTokens.fontFamily
            }
            Text {
                text: "选择一种方式创建新的用户工程。向导只创建空工程，不创建页面，也不生成演示数据。"
                color: HyTokens.textSecondary
                font.pixelSize: HyTokens.fontSizeBody
                font.family: HyTokens.fontFamily
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }

            Rectangle {
                visible: root.projectReady && root.currentProjectName.length > 0
                Layout.fillWidth: true
                implicitHeight: 34
                radius: HyTokens.radiusSm
                color: HyTokens.brandSoft
                border.width: 1
                border.color: HyTokens.borderSubtle

                Text {
                    anchors.left: parent.left
                    anchors.leftMargin: HyTokens.spaceMd
                    anchors.verticalCenter: parent.verticalCenter
                    text: "当前工程：" + root.currentProjectName + "（新建会建立另一个工程身份，不会覆盖当前工程）"
                    color: HyTokens.textPrimary
                    font.pixelSize: HyTokens.fontSizeCaption
                    font.family: HyTokens.fontFamily
                }
            }

            SectionTitle { label: "选择创建方式" }

            RowLayout {
                Layout.fillWidth: true
                spacing: HyTokens.spaceMd

                EntryCard {
                    title: qsTr("空白工程")
                    summary: qsTr("从零开始：创建带一张可编辑空白画面的新工程，随后在模型/画面/数据中逐步组态。")
                    chosen: root.mode === root.modeBlank
                    onCardClicked: root.mode = root.modeBlank
                }
                EntryCard {
                    title: qsTr("从模板创建")
                    summary: qsTr("以随程序提供的只读样例为起点，复制为可编辑用户工程副本（原件不会被改写）。")
                    chosen: root.mode === root.modeTemplate
                    onCardClicked: root.mode = root.modeTemplate
                }
                EntryCard {
                    title: "打开已有工程"
                    summary: "通过文件选择打开现有 .hy 工程；兼容旧格式的转换与迁移当前不可用。"
                    chosen: root.mode === root.modeImport
                    onCardClicked: root.mode = root.modeImport
                }
            }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: formColumn.implicitHeight + 32
                radius: HyTokens.radiusMd
                color: HyTokens.surfacePanel
                border.width: 1
                border.color: HyTokens.borderSubtle

                ColumnLayout {
                    id: formColumn
                    anchors.fill: parent
                    anchors.margins: HyTokens.spaceLg
                    spacing: HyTokens.spaceSm

                    SectionTitle {
                        label: root.mode === root.modeBlank ? "空白工程设置"
                             : root.mode === root.modeTemplate ? "模板与工程设置" : "导入工程"
                    }

                    // 空白 / 模板共用：工程名称（真实传给 createProject）。
                    Text {
                        visible: root.mode !== root.modeImport
                        text: "工程名称"
                        color: HyTokens.textSecondary
                        font.pixelSize: HyTokens.fontSizeControl
                        font.family: HyTokens.fontFamily
                    }
                    TextField {
                        id: nameField
                        visible: root.mode !== root.modeImport
                        Layout.fillWidth: true
                        text: root.draftName
                        placeholderText: "例如：北翼泵站监控工程"
                        selectByMouse: true
                        font.pixelSize: HyTokens.fontSizeBody
                        onTextChanged: root.draftName = text
                        background: Rectangle {
                            radius: HyTokens.radiusSm
                            color: HyTokens.surfacePanel
                            border.width: 1
                            border.color: nameField.activeFocus ? HyTokens.borderFocus : HyTokens.borderStrong
                        }
                    }

                    // 模板选择：真实随程序安装的样例；列表为空时明确不可用。
                    Text {
                        visible: root.mode === root.modeTemplate
                        text: "选择模板"
                        color: HyTokens.textSecondary
                        font.pixelSize: HyTokens.fontSizeControl
                        font.family: HyTokens.fontFamily
                    }
                    Repeater {
                        model: root.mode === root.modeTemplate ? root.templates : []
                        delegate: Rectangle {
                            id: tplRow
                            required property var modelData
                            readonly property bool isSelected: root.selectedTemplateKey === modelData.key

                            Layout.fillWidth: true
                            implicitHeight: 46
                            radius: HyTokens.radiusSm
                            color: tplRow.isSelected ? HyTokens.selectionBackground : HyTokens.fillReadOnly
                            border.width: 1
                            border.color: tplRow.isSelected ? HyTokens.brandPrimary : HyTokens.borderSubtle

                            ColumnLayout {
                                anchors.fill: parent
                                anchors.leftMargin: HyTokens.spaceMd
                                anchors.rightMargin: HyTokens.spaceMd
                                spacing: 2
                                Text {
                                    text: modelData.label
                                    color: tplRow.isSelected ? HyTokens.selectionText : HyTokens.textPrimary
                                    font.pixelSize: HyTokens.fontSizeControl
                                    font.weight: HyTokens.fontWeightControl
                                    font.family: HyTokens.fontFamily
                                    Layout.fillWidth: true
                                }
                                Text {
                                    text: modelData.description
                                    color: HyTokens.textSecondary
                                    font.pixelSize: HyTokens.fontSizeCaption
                                    font.family: HyTokens.fontFamily
                                    elide: Text.ElideRight
                                    Layout.fillWidth: true
                                }
                            }
                            TapHandler { onTapped: root.selectedTemplateKey = modelData.key }
                        }
                    }
                    Text {
                        visible: root.mode === root.modeTemplate && root.templates.length === 0
                        text: "未找到随程序安装的样例模板：请使用空白工程或导入已有工程。"
                        color: HyTokens.stateWarning
                        font.pixelSize: HyTokens.fontSizeCaption
                        font.family: HyTokens.fontFamily
                        Layout.fillWidth: true
                    }

                    Text {
                        visible: root.mode === root.modeImport
                        text: "选择 .hy 工程文件将经标准文件对话框显式打开。旧格式工程的转换与迁移当前不可用：如打开失败会明确提示，不会生成模拟结果，也不会改动原文件。"
                        color: HyTokens.textSecondary
                        font.pixelSize: HyTokens.fontSizeBody
                        font.family: HyTokens.fontFamily
                        wrapMode: Text.WordWrap
                        Layout.fillWidth: true
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: HyTokens.spaceSm

                Button {
                    id: primaryButton
                    enabled: root.canSubmit
                    Layout.preferredWidth: 180
                    Layout.preferredHeight: 36
                    text: root.mode === root.modeBlank ? "创建空白工程"
                        : root.mode === root.modeTemplate ? "从模板创建工程" : "选择工程文件"
                    font.pixelSize: HyTokens.fontSizeControl
                    onClicked: {
                        if (root.mode === root.modeBlank)
                            root.createBlankProjectRequested(root.draftName.trim())
                        else if (root.mode === root.modeTemplate)
                            root.createFromTemplateRequested(root.selectedTemplateKey, root.draftName.trim())
                        else
                            root.importProjectRequested()
                    }
                    background: Rectangle {
                        radius: HyTokens.radiusSm
                        color: primaryButton.enabled ? HyTokens.brandPrimary : HyTokens.fillDisabled
                        border.width: 0
                    }
                    contentItem: Text {
                        text: primaryButton.text
                        color: primaryButton.enabled ? HyTokens.textOnAccent : HyTokens.textDisabled
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        font.pixelSize: HyTokens.fontSizeControl
                        font.weight: HyTokens.fontWeightControl
                        font.family: HyTokens.fontFamily
                    }
                }

                Button {
                    objectName: "templateEntryBackButton"
                    text: "返回项目入口"
                    implicitHeight: 36
                    onClicked: root.backToEntryRequested()
                    background: Rectangle {
                        radius: 4
                        color: parent.hovered ? HyTokens.surfacePanelAlt : "transparent"
                        border.width: 1; border.color: HyTokens.borderSubtle
                    }
                    contentItem: Text {
                        text: parent.text
                        color: HyTokens.textPrimary
                        font.pixelSize: HyTokens.fontSizeControl
                        horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                    }
                }

                Item { Layout.fillWidth: true }

                Text {
                    text: root.mode === root.modeBlank ? "创建后进入工程概览"
                        : root.mode === root.modeTemplate ? "创建后进入工程概览"
                        : "打开后进入工程概览"
                    color: HyTokens.textSecondary
                    font.pixelSize: HyTokens.fontSizeCaption
                    font.family: HyTokens.fontFamily
                }
            }

            Text {
                text: "当前工程：" + (root.projectReady && root.currentProjectName.length > 0
                      ? root.currentProjectName + "（已就绪）" : "未打开工程")
                color: HyTokens.textSecondary
                font.pixelSize: HyTokens.fontSizeCaption
                font.family: HyTokens.fontFamily
                Layout.fillWidth: true
            }
        }
    }
}

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Huayan.DesignSystem 1.0

// 首页是工程入口台，不是教程页、样例页或向导中转页。
// 用户意图顺序：打开/继续工程 → 最近工程 → 从模板铸造新工程 → 新建空白工程。
// 所有入口在本页闭环；模板不是示例运行，而是独立工程身份的起点。
Rectangle {
    id: root

    property string currentProjectName: ""
    property bool projectReady: false
    property bool prototypeMode: false
    property var publishBoundary: ({})
    property var recentProjects: []
    property var templates: []
    property string draftName: "未命名工程"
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

    component SectionTitle: Text {
        required property string label
        text: label
        color: HyTokens.textPrimary
        font.pixelSize: HyTokens.fontSizePanelTitle
        font.weight: HyTokens.fontWeightTitle
        font.family: HyTokens.fontFamily
        Layout.fillWidth: true
    }

    component PrimaryButton: Button {
        id: primaryButton
        required property string title
        required property string summary
        required property string glyph
        property string stableName: ""
        signal actionClicked()

        Layout.fillWidth: true
        implicitHeight: 88
        padding: 0
        leftPadding: HyTokens.spaceMd
        rightPadding: HyTokens.spaceMd
        hoverEnabled: true
        objectName: primaryButton.stableName
        Accessible.role: Accessible.Button
        Accessible.name: primaryButton.title
        Accessible.description: primaryButton.summary
        Accessible.focusable: true
        onClicked: primaryButton.actionClicked()

        background: Rectangle {
            radius: HyTokens.radiusMd
            color: primaryButton.hovered ? HyTokens.brandPrimaryHover : HyTokens.brandPrimary
            border.width: 1
            border.color: HyTokens.brandPrimary
        }
        contentItem: RowLayout {
            spacing: HyTokens.spaceMd
            Rectangle {
                Layout.preferredWidth: 38
                Layout.preferredHeight: 38
                radius: HyTokens.radiusSm
                color: HyTokens.brandPrimaryHover
                Text {
                    anchors.centerIn: parent
                    text: primaryButton.glyph
                    color: HyTokens.textOnAccent
                    font.pixelSize: 18
                    font.family: HyTokens.fontFamily
                }
            }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 3
                Text {
                    text: primaryButton.title
                    color: HyTokens.textOnAccent
                    font.pixelSize: 18
                    font.weight: HyTokens.fontWeightTitle
                    font.family: HyTokens.fontFamily
                    Layout.fillWidth: true
                }
                Text {
                    text: primaryButton.summary
                    color: HyTokens.brandSoft
                    font.pixelSize: HyTokens.fontSizeCaption
                    font.family: HyTokens.fontFamily
                    Layout.fillWidth: true
                    elide: Text.ElideRight
                }
            }
            Text {
                text: "→"
                color: HyTokens.textOnAccent
                font.pixelSize: 22
                font.family: HyTokens.fontFamily
            }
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
            width: Math.max(360, Math.min(welcomeFlick.width - 64, 1400))
            x: Math.max(32, (welcomeFlick.width - width) / 2)
            y: 28
            spacing: 16

            RowLayout {
                Layout.fillWidth: true
                spacing: HyTokens.spaceMd
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 2
                    Text {
                        text: "Huayan Designer"
                        color: HyTokens.brandPrimary
                        font.pixelSize: 24
                        font.weight: HyTokens.fontWeightTitle
                        font.family: HyTokens.fontFamily
                    }
                    Text {
                        text: "工程入口台 · 打开、继续或铸造工程"
                        color: HyTokens.textSecondary
                        font.pixelSize: HyTokens.fontSizeCaption
                        font.family: HyTokens.fontFamily
                    }
                }
                Rectangle {
                    Layout.preferredHeight: 28
                    Layout.preferredWidth: stateText.implicitWidth + 20
                    radius: 14
                    color: HyTokens.brandSoft
                    border.width: 1
                    border.color: HyTokens.borderSubtle
                    Text {
                        id: stateText
                        anchors.centerIn: parent
                        text: root.currentProjectName.length > 0
                              ? "当前：" + root.currentProjectName
                              : "未打开工程"
                        color: HyTokens.textPrimary
                        font.pixelSize: HyTokens.fontSizeCaption
                        font.family: HyTokens.fontFamily
                    }
                }
            }

            PrimaryButton {
                title: "打开项目"
                summary: "选择本机 Huayan 工程文件，直接进入工程生命周期"
                glyph: "▤"
                stableName: "p01Entry-open"
                onActionClicked: root.openProjectRequested()
            }

            Rectangle {
                id: recentPanel
                Layout.fillWidth: true
                Layout.minimumHeight: 240
                implicitHeight: Math.max(240, Math.min(360, welcomeFlick.height - 620))
                radius: HyTokens.radiusMd
                color: HyTokens.surfacePanel
                border.width: 1
                border.color: HyTokens.borderSubtle

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: HyTokens.spaceMd
                    spacing: 10

                    RowLayout {
                        Layout.fillWidth: true
                        SectionTitle { label: "最近工程" }
                        Text {
                            text: root.recentProjects.length + " 个 · 点击继续"
                            color: HyTokens.textSecondary
                            font.pixelSize: HyTokens.fontSizeCaption
                            font.family: HyTokens.fontFamily
                        }
                    }

                    GridLayout {
                        Layout.fillWidth: true
                        Layout.alignment: Qt.AlignTop
                        columns: welcomeFlick.width >= 1100 ? 3 : (welcomeFlick.width >= 760 ? 2 : 1)
                        rowSpacing: 10
                        columnSpacing: 10

                        Repeater {
                            model: root.recentProjects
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
                                        color: recentCard.enabled ? HyTokens.brandPrimary : HyTokens.stateCritical
                                        radius: 2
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
                                        RowLayout {
                                            Layout.fillWidth: true
                                            Text {
                                                text: root.accessText(modelData.lastAccess)
                                                color: HyTokens.textDisabled
                                                font.pixelSize: 10
                                                font.family: HyTokens.fontFamily
                                                Layout.fillWidth: true
                                                elide: Text.ElideRight
                                            }
                                            Text {
                                                visible: modelData.available === false
                                                text: "文件不可用"
                                                color: HyTokens.stateCritical
                                                font.pixelSize: 10
                                                font.family: HyTokens.fontFamily
                                            }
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
                            Layout.fillHeight: true
                            Layout.columnSpan: welcomeFlick.width >= 1100 ? 3 : (welcomeFlick.width >= 760 ? 2 : 1)
                            Layout.preferredHeight: 120
                            radius: HyTokens.radiusSm
                            color: HyTokens.fillReadOnly
                            border.width: 1
                            border.color: HyTokens.borderSubtle
                            ColumnLayout {
                                anchors.centerIn: parent
                                spacing: 4
                                Text {
                                    text: "尚无最近工程"
                                    color: HyTokens.textPrimary
                                    font.pixelSize: HyTokens.fontSizeControl
                                    font.weight: HyTokens.fontWeightControl
                                    font.family: HyTokens.fontFamily
                                }
                                Text {
                                    text: "打开项目或铸造新工程后，会显示在这里。"
                                    color: HyTokens.textSecondary
                                    font.pixelSize: HyTokens.fontSizeCaption
                                    font.family: HyTokens.fontFamily
                                }
                            }
                        }
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: createColumn.implicitHeight + 28
                radius: HyTokens.radiusMd
                color: HyTokens.surfacePanel
                border.width: 1
                border.color: HyTokens.borderSubtle

                ColumnLayout {
                    id: createColumn
                    anchors.fill: parent
                    anchors.margins: 14
                    spacing: 10

                    RowLayout {
                        Layout.fillWidth: true
                        SectionTitle { label: "新建工程" }
                        Text {
                            text: "模板铸造独立工程身份；不是示例运行"
                            color: HyTokens.textSecondary
                            font.pixelSize: HyTokens.fontSizeCaption
                            font.family: HyTokens.fontFamily
                        }
                        Item { Layout.fillWidth: true }
                    }

                    GridLayout {
                        Layout.fillWidth: true
                        columns: welcomeFlick.width >= 1000 ? 5 : 2
                        rowSpacing: 8
                        columnSpacing: 8

                        Text {
                            text: "工程名称"
                            color: HyTokens.textSecondary
                            font.pixelSize: HyTokens.fontSizeCaption
                            font.family: HyTokens.fontFamily
                        }
                        TextField {
                            id: nameField
                            objectName: "homeProjectNameField"
                            Layout.fillWidth: true
                            text: root.draftName
                            placeholderText: "输入工程名称"
                            selectByMouse: true
                            onTextChanged: root.draftName = text
                            background: Rectangle {
                                radius: HyTokens.radiusSm
                                color: HyTokens.surfacePanel
                                border.width: 1
                                border.color: nameField.activeFocus ? HyTokens.borderFocus : HyTokens.borderStrong
                            }
                        }
                        Text {
                            text: "工程模板"
                            color: HyTokens.textSecondary
                            font.pixelSize: HyTokens.fontSizeCaption
                            font.family: HyTokens.fontFamily
                        }
                        ComboBox {
                            id: templateCombo
                            objectName: "homeTemplateCombo"
                            Layout.fillWidth: true
                            model: root.templateLabels
                            currentIndex: root.selectedTemplateIndex
                            enabled: root.templateLabels.length > 0
                            onActivated: root.selectedTemplateIndex = index
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 8
                            Button {
                                objectName: "homeCreateFromTemplate"
                                text: "从模板新建"
                                implicitHeight: 36
                                enabled: root.selectedTemplateKey.length > 0
                                onClicked: root.createFromTemplateRequested(root.selectedTemplateKey,
                                                                            nameField.text.trim() || root.selectedTemplate.label || "模板工程")
                                background: Rectangle {
                                    radius: HyTokens.radiusSm
                                    color: parent.hovered ? HyTokens.surfacePanelAlt : HyTokens.brandSoft
                                    border.width: 1; border.color: HyTokens.borderSubtle
                                }
                                contentItem: Text {
                                    text: parent.text; color: HyTokens.brandPrimary
                                    font.pixelSize: HyTokens.fontSizeControl; font.bold: true
                                    horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                                }
                            }
                            Button {
                                objectName: "homeCreateBlank"
                                text: "新建空白项目"
                                implicitHeight: 36
                                onClicked: root.createBlankProjectRequested(nameField.text.trim() || "未命名工程")
                                background: Rectangle {
                                    radius: HyTokens.radiusSm
                                    color: parent.hovered ? HyTokens.surfacePanelAlt : HyTokens.surfacePanel
                                    border.width: 1; border.color: HyTokens.borderSubtle
                                }
                                contentItem: Text {
                                    text: parent.text; color: HyTokens.textPrimary
                                    font.pixelSize: HyTokens.fontSizeControl; font.bold: true
                                    horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}

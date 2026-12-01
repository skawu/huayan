pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Huayan.DesignSystem 1.0

// 首页是工程入口台：只回答“打开/继续哪个工程、如何开始新工程”。
// 模板清单不在这里重复；模板创建进入独立模板中心完成。
Rectangle {
    id: root

    property var workbench: ({})
    property string currentProjectName: ""
    property bool projectReady: false
    property bool prototypeMode: false
    property var publishBoundary: ({})
    property var recentProjects: []
    property string draftName: "未命名工程"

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

    function fileName(raw) {
        const text = String(raw || "").replace(/\\/g, "/")
        const parts = text.split("/").filter(function (p) { return p.length > 0 })
        return parts.length > 0 ? parts[parts.length - 1] : "本地工程"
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

    component PanelTitle: Text {
        required property string label
        text: label
        color: HyTokens.textPrimary
        font.pixelSize: 15
        font.weight: HyTokens.fontWeightTitle
        font.family: HyTokens.fontFamily
        Layout.fillWidth: true
    }

    component ActionButton: Button {
        id: action
        required property string title
        required property string summary
        required property string glyph
        property bool primary: false
        property string stableName: ""
        signal actionClicked()

        Layout.fillWidth: true
        implicitHeight: primary ? 72 : 64
        padding: 0
        leftPadding: HyTokens.spaceMd
        rightPadding: HyTokens.spaceMd
        hoverEnabled: true
        objectName: action.stableName
        text: action.title
        Accessible.role: Accessible.Button
        Accessible.name: action.title
        Accessible.description: action.summary
        Accessible.focusable: true
        onClicked: action.actionClicked()

        background: Rectangle {
            radius: HyTokens.radiusMd
            color: action.primary
                   ? (action.hovered ? HyTokens.brandPrimaryHover : HyTokens.brandPrimary)
                   : (action.hovered ? HyTokens.surfacePanelAlt : HyTokens.surfacePanel)
            border.width: 1
            border.color: action.primary ? HyTokens.brandPrimary : HyTokens.borderSubtle
        }
        contentItem: RowLayout {
            spacing: HyTokens.spaceMd
            Rectangle {
                Layout.preferredWidth: 34
                Layout.preferredHeight: 34
                radius: HyTokens.radiusSm
                color: action.primary ? HyTokens.brandPrimaryHover : HyTokens.brandSoft
                Text {
                    anchors.centerIn: parent
                    text: action.glyph
                    color: action.primary ? HyTokens.textOnAccent : HyTokens.brandPrimary
                    font.pixelSize: 16
                    font.family: HyTokens.fontFamily
                }
            }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 3
                Text {
                    text: action.title
                    color: action.primary ? HyTokens.textOnAccent : HyTokens.textPrimary
                    font.pixelSize: 14
                    font.weight: HyTokens.fontWeightTitle
                    font.family: HyTokens.fontFamily
                    Layout.fillWidth: true
                    elide: Text.ElideRight
                }
                Text {
                    text: action.summary
                    color: action.primary ? HyTokens.brandSoft : HyTokens.textSecondary
                    font.pixelSize: HyTokens.fontSizeCaption
                    font.family: HyTokens.fontFamily
                    Layout.fillWidth: true
                    elide: Text.ElideRight
                }
            }
            Text {
                text: action.primary ? "→" : "＋"
                color: action.primary ? HyTokens.textOnAccent : HyTokens.brandPrimary
                font.pixelSize: 17
                font.family: HyTokens.fontFamily
            }
        }
    }

    component SecondaryButton: Button {
        id: secondary
        required property string label
        property string stableName: ""
        signal actionClicked()

        Layout.fillWidth: true
        implicitHeight: 34
        padding: 0
        hoverEnabled: true
        objectName: secondary.stableName
        text: secondary.label
        Accessible.role: Accessible.Button
        Accessible.name: secondary.label
        Accessible.focusable: true
        onClicked: secondary.actionClicked()

        background: Rectangle {
            radius: HyTokens.radiusSm
            color: secondary.hovered ? HyTokens.surfacePanelAlt : HyTokens.surfacePanel
            border.width: 1
            border.color: HyTokens.borderSubtle
        }
        contentItem: Text {
            text: secondary.label
            color: HyTokens.textPrimary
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
            y: Math.max(26, (welcomeFlick.height - implicitHeight) / 2)
            spacing: 14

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
                        text: "工程入口 · 打开、继续或开始新工程"
                        color: HyTokens.textSecondary
                        font.pixelSize: HyTokens.fontSizeCaption
                        font.family: HyTokens.fontFamily
                    }
                }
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
                SecondaryButton {
                    visible: root.workbench.commands && root.workbench.commands.canReturnCurrentProject
                    label: "返回当前工程"
                    stableName: "homeReturnCurrentProject"
                    onActionClicked: root.returnCurrentProjectRequested()
                }
                SecondaryButton {
                    visible: root.workbench.commands && root.workbench.commands.canCloseCurrentProject
                    label: "关闭当前工程"
                    stableName: "homeCloseCurrentProject"
                    onActionClicked: root.closeCurrentProjectRequested()
                }
            }

            ActionButton {
                title: "打开项目"
                summary: "选择本机 .hy 工程文件，直接进入工程生命周期"
                glyph: "▤"
                primary: true
                stableName: "p01Entry-open"
                onActionClicked: root.openProjectRequested()
            }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: recentColumn.implicitHeight + 28
                radius: HyTokens.radiusMd
                color: HyTokens.surfacePanel
                border.width: 1
                border.color: HyTokens.borderSubtle

                ColumnLayout {
                    id: recentColumn
                    anchors.fill: parent
                    anchors.margins: 14
                    spacing: 10

                    RowLayout {
                        Layout.fillWidth: true
                        PanelTitle { label: "最近工程" }
                        Text {
                            text: root.recentProjects.length + " 个 · 点击继续"
                            color: HyTokens.textSecondary
                            font.pixelSize: HyTokens.fontSizeCaption
                            font.family: HyTokens.fontFamily
                        }
                    }

                    GridLayout {
                        Layout.fillWidth: true
                        columns: welcomeFlick.width >= 1000 ? 3 : (welcomeFlick.width >= 680 ? 2 : 1)
                        rowSpacing: 9
                        columnSpacing: 9

                        Repeater {
                            model: root.recentProjects
                            delegate: Button {
                                id: recentCard
                                required property var modelData
                                Layout.fillWidth: true
                                Layout.preferredHeight: 76
                                padding: 0
                                leftPadding: 11
                                rightPadding: 11
                                hoverEnabled: true
                                enabled: modelData.available !== false
                                objectName: "homeRecentProject"
                                text: String(modelData.name || "")
                                Accessible.role: Accessible.Button
                                Accessible.name: String(modelData.name || root.compactPath(modelData.path) || "工程")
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
                                            font.pixelSize: 13
                                            font.weight: HyTokens.fontWeightControl
                                            font.family: HyTokens.fontFamily
                                            Layout.fillWidth: true
                                            elide: Text.ElideRight
                                        }
                                        Text {
                                            text: root.fileName(modelData.path) + " · " + root.compactPath(modelData.path)
                                            color: HyTokens.textSecondary
                                            font.pixelSize: 11
                                            font.family: HyTokens.fontFamily
                                            Layout.fillWidth: true
                                            elide: Text.ElideMiddle
                                        }
                                        Text {
                                            text: (modelData.available === false ? "文件不可用 · " : "可继续 · ") + root.accessText(modelData.lastAccess)
                                            color: modelData.available === false ? HyTokens.stateCritical : HyTokens.textDisabled
                                            font.pixelSize: 11
                                            font.family: HyTokens.fontFamily
                                            Layout.fillWidth: true
                                            elide: Text.ElideRight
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
                            Layout.columnSpan: welcomeFlick.width >= 1000 ? 3 : (welcomeFlick.width >= 680 ? 2 : 1)
                            Layout.preferredHeight: 92
                            radius: HyTokens.radiusSm
                            color: HyTokens.fillReadOnly
                            border.width: 1
                            border.color: HyTokens.borderSubtle
                            ColumnLayout {
                                anchors.centerIn: parent
                                spacing: 3
                                Text {
                                    text: "尚无最近工程"
                                    color: HyTokens.textPrimary
                                    font.pixelSize: HyTokens.fontSizeControl
                                    font.weight: HyTokens.fontWeightControl
                                    font.family: HyTokens.fontFamily
                                }
                                Text {
                                    text: "打开或创建工程后，会显示在这里。"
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

                    PanelTitle { label: "创建新工程" }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10

                        Button {
                            id: templateCard
                            Layout.fillWidth: true
                            Layout.preferredWidth: 0
                            Layout.minimumWidth: 0
                            Layout.preferredHeight: 100
                            padding: 0
                            hoverEnabled: true
                            objectName: "p01Entry-template"
                            text: "从模板创建"
                            Accessible.role: Accessible.Button
                            Accessible.name: "从模板创建"
                            Accessible.description: "浏览工程模板，铸造独立可编辑工程"
                            Accessible.focusable: true
                            onClicked: root.templateProjectRequested()
                            background: Rectangle {
                                radius: HyTokens.radiusSm
                                color: templateCard.hovered ? HyTokens.surfacePanelAlt : HyTokens.fillReadOnly
                                border.width: 1
                                border.color: HyTokens.borderSubtle
                            }
                            contentItem: RowLayout {
                                anchors.margins: 12
                                spacing: 10
                                Rectangle {
                                    Layout.preferredWidth: 38
                                    Layout.preferredHeight: 38
                                    radius: HyTokens.radiusSm
                                    color: HyTokens.brandSoft
                                    Text {
                                        anchors.centerIn: parent
                                        text: "◇"
                                        color: HyTokens.brandPrimary
                                        font.pixelSize: 18
                                        font.family: HyTokens.fontFamily
                                    }
                                }
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 3
                                    Text {
                                        text: "从模板创建"
                                        color: HyTokens.textPrimary
                                        font.pixelSize: 14
                                        font.weight: HyTokens.fontWeightTitle
                                        font.family: HyTokens.fontFamily
                                    }
                                    Text {
                                        text: "浏览工程模板，铸造独立可编辑工程"
                                        color: HyTokens.textSecondary
                                        font.pixelSize: HyTokens.fontSizeCaption
                                        font.family: HyTokens.fontFamily
                                        elide: Text.ElideRight
                                        Layout.fillWidth: true
                                    }
                                }
                                Text {
                                    text: "→"
                                    color: HyTokens.brandPrimary
                                    font.pixelSize: 18
                                    font.family: HyTokens.fontFamily
                                }
                            }
                        }

                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredWidth: 0
                            Layout.minimumWidth: 0
                            Layout.preferredHeight: 92
                            radius: HyTokens.radiusSm
                            color: blankHover.hovered ? HyTokens.surfacePanelAlt : HyTokens.fillReadOnly
                            border.width: 1
                            border.color: HyTokens.borderSubtle
                            RowLayout {
                                anchors.fill: parent
                                anchors.margins: 12
                                spacing: 10
                                Rectangle {
                                    Layout.preferredWidth: 38
                                    Layout.preferredHeight: 38
                                    radius: HyTokens.radiusSm
                                    color: HyTokens.brandSoft
                                    Text {
                                        anchors.centerIn: parent
                                        text: "＋"
                                        color: HyTokens.brandPrimary
                                        font.pixelSize: 18
                                        font.family: HyTokens.fontFamily
                                    }
                                }
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 3
                                    Text {
                                        text: "新建空白项目"
                                        color: HyTokens.textPrimary
                                        font.pixelSize: 14
                                        font.weight: HyTokens.fontWeightTitle
                                        font.family: HyTokens.fontFamily
                                    }
                                    TextField {
                                        id: blankNameField
                                        objectName: "homeBlankNameField"
                                        Layout.fillWidth: true
                                        Layout.preferredHeight: 28
                                        text: root.draftName
                                        placeholderText: "工程名称"
                                        selectByMouse: true
                                        onTextChanged: root.draftName = text
                                        background: Rectangle {
                                            radius: 4
                                            color: HyTokens.surfacePanel
                                            border.width: 1
                                            border.color: blankNameField.activeFocus ? HyTokens.borderFocus : HyTokens.borderStrong
                                        }
                                    }
                                }
                                SecondaryButton {
                                    Layout.preferredWidth: 108
                                    label: "创建"
                                    stableName: "homeCreateBlank"
                                    onActionClicked: root.createBlankProjectRequested(blankNameField.text.trim() || "未命名工程")
                                }
                            }
                            HoverHandler { id: blankHover }
                        }
                    }
                }
            }
        }
    }
}

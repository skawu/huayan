pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Huayan.DesignSystem 1.0

// 首页只承担工程入口：打开项目为首要动作，最近工程为主体内容；
// 新建空白项目与从模板新建直接在本页完成，不跳二级向导页。
Rectangle {
    id: root

    property string currentProjectName: ""
    property bool projectReady: false
    property bool prototypeMode: false
    property var publishBoundary: ({})
    property var recentProjects: []
    property var templates: []
    property string draftName: "未命名工程"

    signal newProjectRequested()
    signal templateProjectRequested()
    signal openProjectRequested()
    signal openSampleRequested()
    signal openRecentRequested(string filePath)
    signal runProjectRequested()
    signal createBlankProjectRequested(string name)
    signal createFromTemplateRequested(string key, string name)

    color: HyTokens.surfaceCanvas

    component ActionButton: Button {
        id: action
        required property string title
        required property string summary
        required property string glyph
        property bool primary: false
        property string stableName: ""
        signal actionClicked()

        Layout.fillWidth: true
        implicitHeight: primary ? 78 : 58
        padding: 0
        leftPadding: HyTokens.spaceMd
        rightPadding: HyTokens.spaceMd
        hoverEnabled: true
        objectName: action.stableName
        Accessible.role: Accessible.Button
        Accessible.name: action.title
        Accessible.description: action.summary
        Accessible.focusable: true
        onClicked: action.actionClicked()

        background: Rectangle {
            radius: HyTokens.radiusMd
            color: !action.enabled ? HyTokens.fillReadOnly
                   : action.primary ? HyTokens.brandPrimary
                   : action.hovered ? HyTokens.surfacePanelAlt : HyTokens.surfacePanel
            border.width: 1
            border.color: action.primary ? HyTokens.brandPrimary : HyTokens.borderSubtle
        }
        contentItem: RowLayout {
            spacing: HyTokens.spaceSm
            Rectangle {
                Layout.preferredWidth: 32
                Layout.preferredHeight: 32
                radius: HyTokens.radiusSm
                color: action.primary ? HyTokens.brandPrimaryHover : HyTokens.brandSoft
                Text {
                    anchors.centerIn: parent
                    text: action.glyph
                    color: action.primary ? HyTokens.textOnAccent : HyTokens.brandPrimary
                    font.pixelSize: 15
                    font.family: HyTokens.fontFamily
                }
            }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2
                Text {
                    text: action.title
                    color: action.primary ? HyTokens.textOnAccent : HyTokens.textPrimary
                    font.pixelSize: action.primary ? HyTokens.fontSizePanelTitle : HyTokens.fontSizeControl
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
                visible: action.primary
                text: "→"
                color: HyTokens.textOnAccent
                font.pixelSize: 20
                font.family: HyTokens.fontFamily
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

    Flickable {
        id: welcomeFlick
        anchors.fill: parent
        contentWidth: welcomeFlick.width
        contentHeight: mainColumn.implicitHeight + 48
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: ScrollBar {}

        ColumnLayout {
            id: mainColumn
            width: Math.max(320, Math.min(welcomeFlick.width - 64, 1320))
            x: Math.max(32, (welcomeFlick.width - width) / 2)
            y: 28
            spacing: 18

            RowLayout {
                Layout.fillWidth: true
                spacing: HyTokens.spaceMd
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 2
                    Text {
                        text: "Huayan Designer"
                        color: HyTokens.brandPrimary
                        font.pixelSize: 26
                        font.weight: HyTokens.fontWeightTitle
                        font.family: HyTokens.fontFamily
                    }
                    Text {
                        text: "构建、配置与运行工业应用"
                        color: HyTokens.textSecondary
                        font.pixelSize: HyTokens.fontSizeBody
                        font.family: HyTokens.fontFamily
                    }
                }
                Rectangle {
                    Layout.preferredHeight: 30
                    Layout.preferredWidth: currentText.implicitWidth + 22
                    radius: 15
                    color: HyTokens.brandSoft
                    border.width: 1
                    border.color: HyTokens.borderSubtle
                    Text {
                        id: currentText
                        anchors.centerIn: parent
                        text: root.currentProjectName.length > 0
                              ? "当前工程：" + root.currentProjectName
                              : "尚未打开工程"
                        color: HyTokens.textPrimary
                        font.pixelSize: HyTokens.fontSizeCaption
                        font.family: HyTokens.fontFamily
                    }
                }
            }

            ActionButton {
                title: "打开项目"
                summary: "选择本机 Huayan 工程文件，直接进入工程生命周期"
                glyph: "▤"
                primary: true
                stableName: "p01Entry-open"
                onActionClicked: root.openProjectRequested()
            }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: recentColumn.implicitHeight + 32
                radius: HyTokens.radiusMd
                color: HyTokens.surfacePanel
                border.width: 1
                border.color: HyTokens.borderSubtle

                ColumnLayout {
                    id: recentColumn
                    anchors.fill: parent
                    anchors.margins: HyTokens.spaceMd
                    spacing: HyTokens.spaceXs

                    RowLayout {
                        Layout.fillWidth: true
                        SectionTitle { label: "最近工程" }
                        Text {
                            text: "点击继续上次工作"
                            color: HyTokens.textSecondary
                            font.pixelSize: HyTokens.fontSizeCaption
                            font.family: HyTokens.fontFamily
                        }
                    }

                    GridLayout {
                        Layout.fillWidth: true
                        columns: welcomeFlick.width >= 1000 ? 3 : 2
                        rowSpacing: HyTokens.spaceSm
                        columnSpacing: HyTokens.spaceSm

                        Repeater {
                            model: root.recentProjects
                            delegate: Rectangle {
                                id: recentCard
                                required property var modelData
                                Layout.fillWidth: true
                                Layout.preferredHeight: 76
                                radius: HyTokens.radiusSm
                                opacity: modelData.available === false ? 0.58 : 1.0
                                color: recentMouse.hovered ? HyTokens.surfacePanelAlt : HyTokens.fillReadOnly
                                border.width: 1
                                border.color: modelData.available === false ? HyTokens.stateCritical : HyTokens.borderSubtle

                                ColumnLayout {
                                    anchors.fill: parent
                                    anchors.margins: 10
                                    spacing: 3
                                    RowLayout {
                                        Layout.fillWidth: true
                                        Text {
                                            text: modelData.name || (modelData.path
                                                  ? String(modelData.path).replace(/\\/g, "/").split("/").pop()
                                                  : "未命名工程")
                                            color: HyTokens.textPrimary
                                            font.pixelSize: HyTokens.fontSizeControl
                                            font.weight: HyTokens.fontWeightControl
                                            font.family: HyTokens.fontFamily
                                            elide: Text.ElideRight
                                            Layout.fillWidth: true
                                        }
                                        Text {
                                            visible: modelData.available === false
                                            text: "文件不可用"
                                            color: HyTokens.stateCritical
                                            font.pixelSize: 10
                                            font.family: HyTokens.fontFamily
                                        }
                                    }
                                    Text {
                                        text: modelData.path
                                              ? String(modelData.path).replace(/\\/g, "/")
                                              : "本地工程"
                                        color: HyTokens.textSecondary
                                        font.pixelSize: 10
                                        font.family: HyTokens.fontFamily
                                        elide: Text.ElideMiddle
                                        Layout.fillWidth: true
                                    }
                                    Text {
                                        text: modelData.lastAccess > 0
                                              ? "最近访问 " + Qt.formatDateTime(new Date(modelData.lastAccess), "yyyy-MM-dd hh:mm")
                                              : "尚未记录访问时间"
                                        color: HyTokens.textDisabled
                                        font.pixelSize: 10
                                        font.family: HyTokens.fontFamily
                                        Layout.fillWidth: true
                                    }
                                }
                                HoverHandler { id: recentMouse }
                                TapHandler {
                                    enabled: modelData.available !== false
                                    onTapped: root.openRecentRequested(modelData.path || "")
                                }
                            }
                        }

                        Rectangle {
                            visible: root.recentProjects.length === 0
                            Layout.fillWidth: true
                            Layout.columnSpan: welcomeFlick.width >= 1000 ? 3 : 2
                            Layout.preferredHeight: 76
                            radius: HyTokens.radiusSm
                            color: HyTokens.fillReadOnly
                            border.width: 1
                            border.color: HyTokens.borderSubtle
                            Text {
                                anchors.centerIn: parent
                                text: "尚无最近工程。打开或创建工程后，会显示在这里。"
                                color: HyTokens.textDisabled
                                font.pixelSize: HyTokens.fontSizeCaption
                                font.family: HyTokens.fontFamily
                            }
                        }
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: createColumn.implicitHeight + 32
                radius: HyTokens.radiusMd
                color: HyTokens.surfacePanel
                border.width: 1
                border.color: HyTokens.borderSubtle

                ColumnLayout {
                    id: createColumn
                    anchors.fill: parent
                    anchors.margins: HyTokens.spaceMd
                    spacing: HyTokens.spaceSm

                    SectionTitle { label: "新建工程" }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: HyTokens.spaceSm
                        TextField {
                            id: nameField
                            Layout.fillWidth: true
                            text: root.draftName
                            placeholderText: "工程名称"
                            selectByMouse: true
                            onTextChanged: root.draftName = text
                            background: Rectangle {
                                radius: HyTokens.radiusSm
                                color: HyTokens.surfacePanel
                                border.width: 1
                                border.color: nameField.activeFocus ? HyTokens.borderFocus : HyTokens.borderStrong
                            }
                        }
                        Button {
                            objectName: "p01Entry-blank"
                            text: "新建空白项目"
                            implicitHeight: 36
                            onClicked: root.createBlankProjectRequested(nameField.text.trim() || "未命名工程")
                            background: Rectangle {
                                radius: HyTokens.radiusSm
                                color: parent.hovered ? HyTokens.surfacePanelAlt : HyTokens.brandSoft
                                border.width: 1; border.color: HyTokens.borderSubtle
                            }
                            contentItem: Text {
                                text: parent.text; color: HyTokens.textPrimary
                                font.pixelSize: HyTokens.fontSizeControl; font.bold: true
                                horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                            }
                        }
                    }

                    SectionTitle { label: "从模板新建" }
                    Repeater {
                        model: root.templates
                        delegate: Rectangle {
                            required property var modelData
                            Layout.fillWidth: true
                            Layout.preferredHeight: 48
                            radius: HyTokens.radiusSm
                            color: templateMouse.hovered ? HyTokens.surfacePanelAlt : HyTokens.fillReadOnly
                            border.width: 1
                            border.color: HyTokens.borderSubtle
                            RowLayout {
                                anchors.fill: parent
                                anchors.margins: 8
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 1
                                    Text {
                                        text: modelData.label || "工程模板"
                                        color: HyTokens.textPrimary
                                        font.pixelSize: HyTokens.fontSizeControl
                                        font.family: HyTokens.fontFamily
                                        elide: Text.ElideRight
                                        Layout.fillWidth: true
                                    }
                                    Text {
                                        text: modelData.description || "从模板铸造独立可编辑工程"
                                        color: HyTokens.textSecondary
                                        font.pixelSize: 10
                                        font.family: HyTokens.fontFamily
                                        elide: Text.ElideRight
                                        Layout.fillWidth: true
                                    }
                                }
                                Button {
                                    text: "创建"
                                    implicitHeight: 28
                                    onClicked: root.createFromTemplateRequested(modelData.key, (nameField.text.trim() || modelData.label || "模板工程"))
                                    background: Rectangle {
                                        radius: 4; color: HyTokens.brandSoft
                                        border.width: 1; border.color: HyTokens.borderSubtle
                                    }
                                    contentItem: Text {
                                        text: parent.text; color: HyTokens.brandPrimary
                                        font.pixelSize: HyTokens.fontSizeCaption; font.bold: true
                                        horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                                    }
                                }
                            }
                            HoverHandler { id: templateMouse }
                        }
                    }
                    Text {
                        visible: root.templates.length === 0
                        text: "未找到随程序提供的工程模板。"
                        color: HyTokens.stateWarning
                        font.pixelSize: HyTokens.fontSizeCaption
                        font.family: HyTokens.fontFamily
                        Layout.fillWidth: true
                    }
                }
            }
        }
    }
}

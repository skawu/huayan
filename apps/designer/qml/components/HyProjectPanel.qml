pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components" as DesignerComponents

Item {
    id: projectPanel
    objectName: "projectSettingsPanel"

    // 生产 Shell 注入 Huayan.DesignSystem tokens；P06 不自建第二套样式系统。
    property var tokens: ({})
    // 只读工程事实：来自唯一 Authority（ProjectDocumentController -> Shell 投影）。
    // 注意：canonical metadata 没有 author 字段，故作者固定显示“未记录”，不伪造可编辑输入。
    property string currentProjectName: ""
    property string currentProjectAuthor: ""
    property string currentProjectVersion: ""
    property string currentProjectDescription: ""
    property string currentProjectCreated: ""
    property string currentProjectModified: ""
    // 与 P14 使用同一份 root.projectTags（canonical content.data.tags 的投影），不得自带示例数据。
    property var projectTags: []

    // P06 仅保留已具备合法写入契约的两项设置：Target 与 Theme。
    property string targetText: "Designer"
    readonly property var targetOptions: ["Designer", "Runtime Preview", "Touch HMI"]
    property int themeIndex: 0
    // 旧工程 theme 为字符串/数组/缺失时只读保留，控件禁用，避免普通保存暗中迁移数据。
    property bool themeEditable: true
    signal themeActivated(int index)
    signal openTagsRequested()

    readonly property color panelColor: tokens.surfacePanel || "#F6F7F9"
    readonly property color panelAltColor: tokens.surfacePanelAlt || "#FFFFFF"
    readonly property color panelSoftColor: tokens.fillReadOnly || "#EEF1F5"
    readonly property color borderColor: tokens.borderSubtle || "#D8DEE8"
    readonly property color highlightColor: tokens.selectionBackground || "#D7E8FF"
    readonly property color inkColor: tokens.textPrimary || "#1B2533"
    readonly property color mutedInkColor: tokens.textSecondary || "#5C6B7F"
    readonly property color accentColor: tokens.brandPrimary || "#2563EB"
    readonly property string headingFontFamily: tokens.fontFamily || "Segoe UI"
    readonly property string bodyFontFamily: tokens.fontFamily || "Segoe UI"

    function formatTimestamp(raw) {
        const s = String(raw || "")
        if (s.length === 0) return "未记录"
        const n = Number(s)
        if (!isNaN(n) && n > 0) {
            const d = new Date(n * 1000)
            if (!isNaN(d.getTime())) return d.toLocaleString()
        }
        return s
    }

    ScrollView {
        id: pageScroll
        objectName: "projectSettingsScroll"
        anchors.fill: parent
        clip: true
        contentWidth: pageScroll.availableWidth
        contentHeight: contentColumn.implicitHeight
        Component.onCompleted: {
            if (contentItem) contentItem.objectName = "projectSettingsFlickable"
        }

        ColumnLayout {
            id: contentColumn
            width: pageScroll.availableWidth
            spacing: tokens.spaceMd || 12

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 322
                radius: tokens.radiusMd || 8
                color: panelAltColor
                border.width: 1
                border.color: borderColor

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: tokens.spaceMd || 12
                    spacing: tokens.spaceSm || 8

                    Label {
                        text: "工程设置"
                        color: inkColor
                        font.pixelSize: tokens.fontSizePanelTitle || 16
                        font.bold: true
                        font.family: headingFontFamily
                    }
                    Label {
                        Layout.fillWidth: true
                        text: "工程资料来自当前 .hy 工程文档，为只读信息；点位请到「数据 / 点位」页面维护。"
                        color: mutedInkColor
                        font.pixelSize: tokens.fontSizeCaption || 11
                        font.family: bodyFontFamily
                        wrapMode: Text.WordWrap
                    }

                    Label { text: "工程名称"; color: mutedInkColor; font.pixelSize: tokens.fontSizeCaption || 11; font.family: bodyFontFamily }
                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 36
                        radius: tokens.radiusSm || 6
                        color: panelSoftColor
                        border.width: 1
                        border.color: borderColor
                        Text {
                            anchors.fill: parent
                            anchors.margins: 8
                            verticalAlignment: Text.AlignVCenter
                            text: projectPanel.currentProjectName || "未打开工程"
                            color: inkColor
                            font.pixelSize: tokens.fontSizeBody || 13
                            font.family: bodyFontFamily
                            elide: Text.ElideRight
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: tokens.spaceMd || 12
                        ColumnLayout {
                            Layout.fillWidth: true
                            Label { text: "版本"; color: mutedInkColor; font.pixelSize: tokens.fontSizeCaption || 11; font.family: bodyFontFamily }
                            Label { text: projectPanel.currentProjectVersion || "未记录"; color: inkColor; font.pixelSize: tokens.fontSizeBody || 13; font.family: bodyFontFamily }
                        }
                        ColumnLayout {
                            Layout.fillWidth: true
                            Label { text: "作者"; color: mutedInkColor; font.pixelSize: tokens.fontSizeCaption || 11; font.family: bodyFontFamily }
                            Label { text: "未记录（工程文档无此字段）"; color: mutedInkColor; font.pixelSize: tokens.fontSizeBody || 13; font.family: bodyFontFamily }
                        }
                    }

                    Label { text: "工程描述"; color: mutedInkColor; font.pixelSize: tokens.fontSizeCaption || 11; font.family: bodyFontFamily }
                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 52
                        radius: tokens.radiusSm || 6
                        color: panelSoftColor
                        border.width: 1
                        border.color: borderColor
                        Text {
                            anchors.fill: parent
                            anchors.margins: 8
                            text: projectPanel.currentProjectDescription || "未记录"
                            color: inkColor
                            font.pixelSize: tokens.fontSizeBody || 13
                            font.family: bodyFontFamily
                            wrapMode: Text.WordWrap
                            elide: Text.ElideRight
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: tokens.spaceMd || 12
                        ColumnLayout {
                            Layout.fillWidth: true
                            Label { text: "创建时间"; color: mutedInkColor; font.pixelSize: tokens.fontSizeCaption || 11; font.family: bodyFontFamily }
                            Label { text: projectPanel.formatTimestamp(projectPanel.currentProjectCreated); color: inkColor; font.pixelSize: tokens.fontSizeBody || 13; font.family: bodyFontFamily }
                        }
                        ColumnLayout {
                            Layout.fillWidth: true
                            Label { text: "最后修改"; color: mutedInkColor; font.pixelSize: tokens.fontSizeCaption || 11; font.family: bodyFontFamily }
                            Label { text: projectPanel.formatTimestamp(projectPanel.currentProjectModified); color: inkColor; font.pixelSize: tokens.fontSizeBody || 13; font.family: bodyFontFamily }
                        }
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 208
                radius: tokens.radiusMd || 8
                color: panelAltColor
                border.width: 1
                border.color: borderColor

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: tokens.spaceMd || 12
                    spacing: tokens.spaceSm || 8

                    Label {
                        text: "运行设置"
                        color: inkColor
                        font.pixelSize: tokens.fontSizePanelTitle || 16
                        font.bold: true
                        font.family: headingFontFamily
                    }

                    Label { text: "部署目标"; color: mutedInkColor; font.pixelSize: tokens.fontSizeCaption || 11; font.family: bodyFontFamily }
                    DesignerComponents.HyStyledComboBox {
                        Layout.fillWidth: true
                        objectName: "projectTargetComboBox"
                        model: projectPanel.targetOptions
                        currentIndex: {
                            const idx = projectPanel.targetOptions.indexOf(projectPanel.targetText)
                            return idx >= 0 ? idx : 0
                        }
                        inkColor: projectPanel.inkColor
                        panelColor: projectPanel.panelColor
                        panelSoftColor: projectPanel.panelSoftColor
                        highlightColor: projectPanel.highlightColor
                        borderColor: projectPanel.borderColor
                        panelAltColor: projectPanel.panelAltColor
                        bodyFontFamily: projectPanel.bodyFontFamily
                        onActivated: projectPanel.targetText = projectPanel.targetOptions[currentIndex]
                    }

                    Label { text: "主题"; color: mutedInkColor; font.pixelSize: tokens.fontSizeCaption || 11; font.family: bodyFontFamily }
                    DesignerComponents.HyStyledComboBox {
                        Layout.fillWidth: true
                        objectName: "projectThemeComboBox"
                        enabled: projectPanel.themeEditable
                        model: ["Ocean", "Control Room", "Slate"]
                        currentIndex: projectPanel.themeIndex
                        inkColor: projectPanel.inkColor
                        panelColor: projectPanel.panelColor
                        panelSoftColor: projectPanel.panelSoftColor
                        highlightColor: projectPanel.highlightColor
                        borderColor: projectPanel.borderColor
                        panelAltColor: projectPanel.panelAltColor
                        bodyFontFamily: projectPanel.bodyFontFamily
                        onActivated: {
                            projectPanel.themeIndex = currentIndex
                            projectPanel.themeActivated(currentIndex)
                        }
                    }
                    Label {
                        Layout.fillWidth: true
                        text: projectPanel.themeEditable
                            ? "主题设置会随工程保存；主题名称当前不改变画布样式（预览能力未接入）。"
                            : "当前工程的主题是历史数据格式，已原样保留；为避免破坏旧工程，界面不提供改写。"
                        color: mutedInkColor
                        font.pixelSize: tokens.fontSizeCaption || 11
                        wrapMode: Text.WordWrap
                        font.family: bodyFontFamily
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 272
                radius: tokens.radiusMd || 8
                color: panelAltColor
                border.width: 1
                border.color: borderColor

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: tokens.spaceMd || 12
                    spacing: tokens.spaceSm || 8

                    RowLayout {
                        Layout.fillWidth: true
                        Label {
                            text: "工程点位（只读）"
                            color: inkColor
                            font.pixelSize: tokens.fontSizePanelTitle || 16
                            font.bold: true
                            font.family: headingFontFamily
                        }
                        Item { Layout.fillWidth: true }
                        Button {
                            text: "前往点位页面"
                            objectName: "projectOpenTagsButton"
                            onClicked: projectPanel.openTagsRequested()
                        }
                    }

                    Label {
                        Layout.fillWidth: true
                        text: "点位与 P14 使用同一份工程数据；新增、修改或删除请在点位页面完成。"
                        color: mutedInkColor
                        font.pixelSize: tokens.fontSizeCaption || 11
                        font.family: bodyFontFamily
                        wrapMode: Text.WordWrap
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 168
                        radius: tokens.radiusSm || 6
                        color: panelSoftColor
                        border.width: 1
                        border.color: borderColor

                        ListView {
                            anchors.fill: parent
                            anchors.margins: 8
                            clip: true
                            spacing: 8
                            model: projectPanel.projectTags || []

                            delegate: Rectangle {
                                required property int index
                                required property var modelData

                                width: ListView.view.width
                                height: 46
                                radius: tokens.radiusSm || 6
                                color: panelAltColor
                                border.width: 1
                                border.color: borderColor

                                Column {
                                    anchors.fill: parent
                                    anchors.margins: 7
                                    spacing: 2
                                    Text {
                                        text: String(modelData.name || "") + "  [" + String(modelData.dataType || "未指定") + "]"
                                        color: inkColor
                                        font.pixelSize: tokens.fontSizeBody || 13
                                        font.bold: true
                                        font.family: headingFontFamily
                                        elide: Text.ElideRight
                                        width: parent.width
                                    }
                                    Text {
                                        text: String(modelData.description || "无描述")
                                        color: mutedInkColor
                                        font.pixelSize: tokens.fontSizeCaption || 11
                                        font.family: bodyFontFamily
                                        elide: Text.ElideRight
                                        width: parent.width
                                    }
                                }
                            }
                        }
                    }

                    Label {
                        visible: !(projectPanel.projectTags && projectPanel.projectTags.length)
                        text: "当前工程尚未定义点位。"
                        color: mutedInkColor
                        font.pixelSize: tokens.fontSizeCaption || 11
                        font.family: bodyFontFamily
                    }
                }
            }
        }
    }
}

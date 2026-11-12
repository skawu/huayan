pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Huayan.DesignSystem 1.0

// P01 启动与项目选择（#1177）。IA 任务：由用户明确选择新建 / 打开 / 继续 / 样例 / 运行，
// 不自动打开最近工程。B 组整改：恢复 G2 浅色设计系统工作台入口，消除历史原型卡片的
// 文字叠压、深色混搭和大面积无效空白；所有数据来自壳注入的真实工程会话。
// 布局为单栏 + 2 列网格：1280×720（主区约 690px）与 1920×1080 均不挤压。
Rectangle {
    id: root

    property string currentProjectName: ""
    property bool prototypeMode: false
    property var publishBoundary: ({})
    property var recentProjects: []

    signal newProjectRequested()
    signal openProjectRequested()
    signal openSampleRequested()
    signal openRecentRequested(string filePath)
    signal runProjectRequested()

    color: HyTokens.surfaceCanvas

    component EntryButton: Rectangle {
        id: entry
        required property string title
        required property string summary
        required property string glyph
        property bool primary: false
        signal entryClicked()

        Layout.fillWidth: true
        implicitHeight: 64
        radius: HyTokens.radiusMd
        color: entry.primary ? HyTokens.brandPrimary
               : entryHover.hovered ? HyTokens.surfacePanelAlt : HyTokens.surfacePanel
        border.width: 1
        border.color: entry.primary ? HyTokens.brandPrimary : HyTokens.borderSubtle

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: HyTokens.spaceMd
            anchors.rightMargin: HyTokens.spaceMd
            spacing: HyTokens.spaceSm

            Rectangle {
                Layout.preferredWidth: 30
                Layout.preferredHeight: 30
                radius: HyTokens.radiusSm
                color: entry.primary ? HyTokens.brandPrimaryHover : HyTokens.brandSoft
                Text {
                    anchors.centerIn: parent
                    text: entry.glyph
                    color: entry.primary ? HyTokens.textOnAccent : HyTokens.brandPrimary
                    font.pixelSize: 14
                    font.family: HyTokens.fontFamily
                }
            }

            ColumnLayout {
                spacing: 2
                Layout.fillWidth: true
                Text {
                    text: entry.title
                    color: entry.primary ? HyTokens.textOnAccent : HyTokens.textPrimary
                    font.pixelSize: HyTokens.fontSizePanelTitle
                    font.weight: HyTokens.fontWeightTitle
                    font.family: HyTokens.fontFamily
                    Layout.fillWidth: true
                }
                Text {
                    text: entry.summary
                    color: entry.primary ? HyTokens.brandSoft : HyTokens.textSecondary
                    font.pixelSize: HyTokens.fontSizeCaption
                    font.family: HyTokens.fontFamily
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                }
            }
        }

        HoverHandler { id: entryHover }
        TapHandler { onTapped: entry.entryClicked() }
    }

    component PanelTitle: Text {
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
            // 显式绑定视口宽度：Flickable 的 contentItem 宽度由内容推导，
            // 用 parent.width 会在 1920 下把内容压在左侧留下大片空白。
            width: Math.max(320, welcomeFlick.width - 48)
            x: 24
            y: 24
            spacing: HyTokens.spaceMd

            // 品牌与说明
            ColumnLayout {
                spacing: HyTokens.spaceXs
                Layout.fillWidth: true
                Text {
                    text: "Huayan Designer"
                    color: HyTokens.brandPrimary
                    font.pixelSize: 26
                    font.weight: HyTokens.fontWeightTitle
                    font.family: HyTokens.fontFamily
                }
                Text {
                    text: "模型驱动工业应用工程 IDE"
                    color: HyTokens.textSecondary
                    font.pixelSize: HyTokens.fontSizeBody
                    font.family: HyTokens.fontFamily
                }
                Text {
                    text: "选择一种方式开始。工程由 ProjectDocument 权威管理，启动时不自动打开最近工程，也不自动创建演示工程。"
                    color: HyTokens.textSecondary
                    font.pixelSize: HyTokens.fontSizeControl
                    font.family: HyTokens.fontFamily
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }
            }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 34
                radius: HyTokens.radiusSm
                color: HyTokens.brandSoft
                border.width: 1
                border.color: HyTokens.borderSubtle
                Text {
                    anchors.left: parent.left
                    anchors.leftMargin: HyTokens.spaceMd
                    anchors.right: parent.right
                    anchors.rightMargin: HyTokens.spaceMd
                    anchors.verticalCenter: parent.verticalCenter
                    text: root.currentProjectName.length > 0
                          ? "当前工程：" + root.currentProjectName + " · 打开工程后默认进入画面编辑器（P11）"
                          : "未打开工程 · 请从下列入口显式选择"
                    color: HyTokens.textPrimary
                    font.pixelSize: HyTokens.fontSizeCaption
                    font.family: HyTokens.fontFamily
                    elide: Text.ElideRight
                }
            }

            GridLayout {
                Layout.fillWidth: true
                columns: 2
                rowSpacing: HyTokens.spaceSm
                columnSpacing: HyTokens.spaceSm

                EntryButton {
                    title: "新建工程"
                    summary: "从空白、模板或导入创建新的用户工程身份"
                    glyph: "＋"
                    primary: true
                    onEntryClicked: root.newProjectRequested()
                }
                EntryButton {
                    title: "打开工程"
                    summary: "经标准文件对话框显式选择 .hy 工程文件"
                    glyph: "▤"
                    onEntryClicked: root.openProjectRequested()
                }
                EntryButton {
                    title: "打开样例工程"
                    summary: "复制随程序提供的只读样例为可编辑用户副本"
                    glyph: "◇"
                    onEntryClicked: root.openSampleRequested()
                }
                EntryButton {
                    title: "运行当前工程"
                    summary: "进入预览与仿真（P20），明确标注模拟/离线边界"
                    glyph: "▶"
                    onEntryClicked: root.runProjectRequested()
                }
            }

            GridLayout {
                Layout.fillWidth: true
                columns: 2
                rowSpacing: HyTokens.spaceSm
                columnSpacing: HyTokens.spaceSm

                // 真实最近工程：来自工程控制器 listProjects，点击才打开。
                Rectangle {
                    Layout.fillWidth: true
                    Layout.minimumHeight: 190
                    radius: HyTokens.radiusMd
                    color: HyTokens.surfacePanel
                    border.width: 1
                    border.color: HyTokens.borderSubtle

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: HyTokens.spaceMd
                        spacing: HyTokens.spaceXs

                        PanelTitle { label: "继续开发 · 最近工程" }
                        Text {
                            text: "列表来自工程控制器 listProjects 的真实工程文件；点击才打开。"
                            color: HyTokens.textSecondary
                            font.pixelSize: HyTokens.fontSizeCaption
                            font.family: HyTokens.fontFamily
                            wrapMode: Text.WordWrap
                            Layout.fillWidth: true
                        }

                        Repeater {
                            model: root.recentProjects
                            delegate: Rectangle {
                                id: recentRow
                                required property var modelData
                                Layout.fillWidth: true
                                implicitHeight: 42
                                radius: HyTokens.radiusSm
                                color: recentHover.hovered ? HyTokens.surfacePanelAlt : HyTokens.fillReadOnly
                                border.width: 1
                                border.color: HyTokens.borderSubtle

                                ColumnLayout {
                                    anchors.fill: parent
                                    anchors.leftMargin: HyTokens.spaceSm
                                    anchors.rightMargin: HyTokens.spaceSm
                                    spacing: 1
                                    Text {
                                        text: modelData.name || modelData.path || "未命名工程"
                                        color: HyTokens.textPrimary
                                        font.pixelSize: HyTokens.fontSizeCaption
                                        font.weight: HyTokens.fontWeightControl
                                        font.family: HyTokens.fontFamily
                                        elide: Text.ElideRight
                                        Layout.fillWidth: true
                                    }
                                    Text {
                                        text: modelData.path || ""
                                        color: HyTokens.textSecondary
                                        font.pixelSize: 10
                                        font.family: HyTokens.fontFamily
                                        elide: Text.ElideMiddle
                                        Layout.fillWidth: true
                                    }
                                }
                                HoverHandler { id: recentHover }
                                TapHandler {
                                    onTapped: root.openRecentRequested(modelData.path || "")
                                }
                            }
                        }

                        Text {
                            visible: root.recentProjects.length === 0
                            text: "暂无最近工程。使用「新建工程」或「打开工程」创建第一条记录。"
                            color: HyTokens.textDisabled
                            font.pixelSize: HyTokens.fontSizeCaption
                            font.family: HyTokens.fontFamily
                            wrapMode: Text.WordWrap
                            Layout.fillWidth: true
                        }
                    }
                }

                // 能力边界：真实/模拟清单由壳注入，不写死演示结论。
                Rectangle {
                    Layout.fillWidth: true
                    Layout.minimumHeight: 190
                    radius: HyTokens.radiusMd
                    color: HyTokens.surfacePanel
                    border.width: 1
                    border.color: HyTokens.borderSubtle

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: HyTokens.spaceMd
                        spacing: HyTokens.spaceXs

                        PanelTitle { label: "能力边界 · 真实 / 模拟" }
                        Text {
                            text: "✓ 已接真实工程"
                            color: HyTokens.stateGood
                            font.pixelSize: HyTokens.fontSizeControl
                            font.family: HyTokens.fontFamily
                            Layout.fillWidth: true
                        }
                        Repeater {
                            model: (root.publishBoundary && root.publishBoundary.real) ? root.publishBoundary.real : []
                            delegate: Text {
                                required property var modelData
                                text: "· " + modelData
                                color: HyTokens.textSecondary
                                font.pixelSize: HyTokens.fontSizeCaption
                                font.family: HyTokens.fontFamily
                                wrapMode: Text.WordWrap
                                Layout.fillWidth: true
                            }
                        }
                        Text {
                            text: "◐ 演示 / 未验证"
                            color: HyTokens.stateWarning
                            font.pixelSize: HyTokens.fontSizeControl
                            font.family: HyTokens.fontFamily
                            Layout.fillWidth: true
                        }
                        Repeater {
                            model: (root.publishBoundary && root.publishBoundary.mock) ? root.publishBoundary.mock : []
                            delegate: Text {
                                required property var modelData
                                text: "· " + modelData
                                color: HyTokens.textSecondary
                                font.pixelSize: HyTokens.fontSizeCaption
                                font.family: HyTokens.fontFamily
                                wrapMode: Text.WordWrap
                                Layout.fillWidth: true
                            }
                        }
                    }
                }
            }
        }
    }
}

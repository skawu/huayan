pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Huayan.DesignSystem 1.0

// welcome 启动与项目选择（#1177）。IA 任务：由用户明确选择新建 / 打开 / 继续 / 样例 / 运行，
// 不自动打开最近工程。B 组整改：恢复 G2 浅色设计系统工作台入口，消除历史原型卡片的
// 文字叠压、深色混搭和大面积无效空白；所有数据来自壳注入的真实工程会话。
// 布局为单栏 + 2 列网格：1280×720（主区约 690px）与 1920×1080 均不挤压。
Rectangle {
    id: root

    property string currentProjectName: ""
    property bool projectReady: false
    property bool prototypeMode: false
    property var publishBoundary: ({})
    property var recentProjects: []

    signal newProjectRequested()
    signal openProjectRequested()
    signal openSampleRequested()
    signal openRecentRequested(string filePath)
    signal runProjectRequested()

    color: HyTokens.surfaceCanvas

    // Use a genuine Qt Quick Controls Button. A Rectangle + TapHandler may be
    // visually clickable but was not enumerated by Windows UI Automation on
    // the welcome landing page (only the ScrollBar appeared). Keep the same UX
    // styling while exposing the native Button/Invoke accessibility provider.
    component EntryButton: Button {
        id: entry
        required property string title
        required property string summary
        required property string glyph
        property bool primary: false
        property bool available: true
        signal entryClicked()

        Layout.fillWidth: true
        implicitHeight: 64
        padding: 0
        leftPadding: HyTokens.spaceMd
        rightPadding: HyTokens.spaceMd
        hoverEnabled: true
        enabled: entry.available
        Accessible.role: Accessible.Button
        Accessible.name: entry.title
        Accessible.description: entry.summary
        Accessible.id: "p01-" + entry.title
        Accessible.focusable: entry.enabled
        // Stable Qt-side anchor for real synthetic mouse input (same Button
        // provider UIA invokes); maps a title to a predictable objectName.
        objectName: "p01Entry-" + ({ "新建工程": "new", "打开工程": "open",
                                      "打开样例工程": "sample", "预览当前工程": "run" })[entry.title] || title

        // Both mouse clicks and UIA Invoke use the same actual Button command.
        onClicked: {
            if (entry.enabled) entry.entryClicked()
        }
        background: Rectangle {
            radius: HyTokens.radiusMd
            color: !entry.enabled ? HyTokens.fillReadOnly
                   : entry.primary ? HyTokens.brandPrimary
                   : entry.hovered ? HyTokens.surfacePanelAlt : HyTokens.surfacePanel
            border.width: 1
            border.color: entry.primary ? HyTokens.brandPrimary : HyTokens.borderSubtle
        }
        contentItem: RowLayout {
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
                    color: !entry.enabled ? HyTokens.textDisabled
                           : entry.primary ? HyTokens.textOnAccent : HyTokens.textPrimary
                    font.pixelSize: HyTokens.fontSizePanelTitle
                    font.weight: HyTokens.fontWeightTitle
                    font.family: HyTokens.fontFamily
                    Layout.fillWidth: true
                }
                Text {
                    text: entry.summary
                    color: !entry.enabled ? HyTokens.textDisabled
                           : entry.primary ? HyTokens.brandSoft : HyTokens.textSecondary
                    font.pixelSize: HyTokens.fontSizeCaption
                    font.family: HyTokens.fontFamily
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                }
            }
        }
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
                    text: "构建、配置与运行工业应用"
                    color: HyTokens.textSecondary
                    font.pixelSize: HyTokens.fontSizeBody
                    font.family: HyTokens.fontFamily
                }
                Text {
                    text: "创建新工程、打开已有工程，或从工业示例开始。"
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
                          ? "当前工程：" + root.currentProjectName
                          : "尚未打开工程"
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
                    summary: "从空白工程或模板开始设计"
                    glyph: "＋"
                    primary: true
                    onEntryClicked: root.newProjectRequested()
                }
                EntryButton {
                    title: "打开工程"
                    summary: "选择已有 Huayan 工程文件"
                    glyph: "▤"
                    onEntryClicked: root.openProjectRequested()
                }
                EntryButton {
                    title: "打开样例工程"
                    summary: "从工业示例创建自己的工程"
                    glyph: "◇"
                    onEntryClicked: root.openSampleRequested()
                }
                EntryButton {
                    title: "预览当前工程"
                    summary: root.projectReady && root.currentProjectName.trim().length > 0
                             ? "隔离模拟预览，不连接现场设备"
                             : "请先创建或打开工程"
                    glyph: "▶"
                    available: root.projectReady && root.currentProjectName.trim().length > 0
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

                        PanelTitle { label: "最近工程" }
                        Text {
                            text: "选择最近编辑的工程，继续上次工作。"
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
                                opacity: modelData.available === false ? 0.55 : 1.0
                                color: recentHover.hovered ? HyTokens.surfacePanelAlt : HyTokens.fillReadOnly
                                border.width: 1
                                border.color: HyTokens.borderSubtle

                                ColumnLayout {
                                    anchors.fill: parent
                                    anchors.leftMargin: HyTokens.spaceSm
                                    anchors.rightMargin: HyTokens.spaceSm
                                    spacing: 1
                                    Text {
                                        text: modelData.name || (modelData.path
                                              ? String(modelData.path).replace(/\\/g, "/").split("/").pop()
                                              : "未命名工程")
                                        color: HyTokens.textPrimary
                                        font.pixelSize: HyTokens.fontSizeCaption
                                        font.weight: HyTokens.fontWeightControl
                                        font.family: HyTokens.fontFamily
                                        elide: Text.ElideRight
                                        Layout.fillWidth: true
                                    }
                                    Text {
                                        // 真实最后访问时间 + 失效状态；完整路径仍传给打开请求。
                                        text: (modelData.available === false ? "文件不可用 · " : "")
                                              + (modelData.lastAccess > 0
                                                 ? "最近访问 " + Qt.formatDateTime(new Date(modelData.lastAccess), "yyyy-MM-dd hh:mm")
                                                 : (modelData.path ? String(modelData.path).replace(/\\/g, "/").split("/").pop() : "本地工程"))
                                        color: modelData.available === false ? HyTokens.stateCritical : HyTokens.textSecondary
                                        font.pixelSize: 10
                                        font.family: HyTokens.fontFamily
                                        elide: Text.ElideMiddle
                                        Layout.fillWidth: true
                                    }
                                }
                                HoverHandler { id: recentHover }
                                TapHandler {
                                    enabled: modelData.available !== false
                                    onTapped: root.openRecentRequested(modelData.path || "")
                                }
                            }
                        }

                        Text {
                            visible: root.recentProjects.length === 0
                            text: "尚无最近工程。创建或打开工程后，会显示在这里。"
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

                        PanelTitle { label: "工程与运行说明" }
                        Text {
                            text: "目前可以使用"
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
                            text: "模拟及需验证的功能"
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

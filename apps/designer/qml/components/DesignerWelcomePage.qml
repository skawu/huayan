pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Huayan.DesignSystem 1.0

import "../../../common/qml/theme" as SharedTokens

// P01 启动与项目选择（#1177/#2991：首次创建与继续开发明确区分）
// IA 任务：选择新建、继续、导入或示例入口；不自动打开最近工程。
// 双路径分区：A「开始新工程」（首次）与 B「继续开发」（返回用户），
// 四个入口动作均以信号暴露，由应用壳接线到对应页面（无死链接）。
Rectangle {
    property var tokens: SharedTokens.HySharedDesignTokens
    id: root

    property color panelColor: tokens.colorBgBase
    property color panelAltColor: tokens.shadowColorBase
    property color accentColor: tokens.pageAccentPrimary
    property color titleColor: tokens.pageSuccess
    property color borderColor: tokens.pageSurfacePanelRaised
    property color inkColor: tokens.pageTextPrimary
    property color mutedInkColor: tokens.pageTextMuted
    property string headingFontFamily: "Segoe UI"
    property string bodyFontFamily: "Segoe UI"

    signal newProjectRequested()
    signal openProjectRequested()
    signal openSampleRequested()
    signal openRecentRequested(string filePath)
    signal runProjectRequested()

    // #1177 U1：真实工程会话（来自 Shell 接入的 projectDocumentController）。
    property string currentProjectName: ""
    property bool prototypeMode: false
    // #1177 U5：发布真实/模拟边界（来自 Shell 的 publishBoundary 清单），作为可交付演示的边界证据。
    property var publishBoundary: ({})

    color: Qt.darker(panelColor, 1.08)

    // #1177 闭环：最近工程由 Shell 经 projectDocumentController.listProjects 注入（真实 canonical 工程），
    // 不再硬编码 mock；顶部"当前工程"为真实 canonical 工程，不自动打开——仅在有意图时进入。
    property var recentProjects: []

    // 真实当前工程置顶展示，样例工程随后，明确区分"真实/示例"。
    readonly property var displayProjects: {
        const cur = root.currentProjectName
            ? [{ name: root.currentProjectName, path: root.currentProjectFilePath, tag: "当前·Prototype" }]
            : []
        return cur.concat(root.recentProjects)
    }

    ScrollView {
        anchors.fill: parent
        anchors.margins: 40
        clip: true

        ColumnLayout {
            width: parent.width
            spacing: 28

            ColumnLayout {
                Layout.alignment: Qt.AlignHCenter
                spacing: 8
                Text {
                    text: "Huayan Designer"
                    color: titleColor
                    font.pixelSize: 40
                    font.bold: true
                    font.family: headingFontFamily
                    font.letterSpacing: 2
                }
                Text {
                    // #2727：版本来自唯一构建期权威，禁止硬编码。
                    text: "V" + huayanProductVersion
                    color: mutedInkColor
                    font.pixelSize: 15
                    font.family: bodyFontFamily
                }
            }

            // 当前 canonical 工程 + Prototype 标识（#1177 U1/#2908：状态明确标 Prototype/Mock）
            RowLayout {
                Layout.alignment: Qt.AlignHCenter
                visible: root.currentProjectName !== ""
                spacing: 10
                Rectangle {
                    implicitWidth: 84
                    implicitHeight: 22
                    radius: 11
                    color: accentColor
                    Text {
                        anchors.centerIn: parent
                        text: "演示版"
                        color: tokens.onAccentText
                        font.family: bodyFontFamily
                        font.pixelSize: 11
                        font.bold: true
                    }
                }
                Text {
                    text: "当前工程：" + root.currentProjectName
                    color: inkColor
                    font.pixelSize: 13
                    font.family: bodyFontFamily
                }
            }

            RowLayout {
                Layout.alignment: Qt.AlignHCenter
                Layout.maximumWidth: 760
                spacing: 20

                // ── A. 开始新工程（首次创建路径）────────────────────────
                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 240
                    radius: 14
                    color: Qt.lighter(panelAltColor, 1.04)
                    border.color: borderColor
                    border.width: 1

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 20
                        spacing: 12

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 8
                            Rectangle {
                                width: 8; height: 8; radius: 4
                                color: titleColor
                            }
                            Text {
                                Layout.fillWidth: true
                                text: "开始新工程"
                                color: inkColor
                                font.pixelSize: 16
                                font.bold: true
                                font.family: headingFontFamily
                            }
                            Text {
                                text: "首次使用"
                                color: mutedInkColor
                                font.family: bodyFontFamily
                                font.pixelSize: 11
                            }
                        }
                        Text {
                            Layout.fillWidth: true
                            text: "从空白、模板或批准输入创建新的用户工程身份。"
                            color: mutedInkColor
                            font.family: bodyFontFamily
                            font.pixelSize: 12
                            wrapMode: Text.WordWrap
                        }
                        Item { Layout.fillHeight: true }
                        WelcomeAction {
                            label: "新建工程"
                            hint: "空白 / 模板 / 批准输入"
                            primaryAction: true
                            onClicked: root.newProjectRequested()
                        }
                        WelcomeAction {
                            label: "打开样例"
                            hint: "参考泵样例工程"
                            onClicked: root.openSampleRequested()
                        }
                    }
                }

                // ── B. 继续开发（返回用户路径）──────────────────────────
                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 240
                    radius: 14
                    color: Qt.lighter(panelAltColor, 1.04)
                    border.color: borderColor
                    border.width: 1

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 20
                        spacing: 12

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 8
                            Rectangle {
                                width: 8; height: 8; radius: 4
                                color: accentColor
                            }
                            Text {
                                Layout.fillWidth: true
                                text: "继续开发"
                                color: inkColor
                                font.pixelSize: 16
                                font.bold: true
                                font.family: headingFontFamily
                            }
                            Text {
                                text: "返回用户"
                                color: mutedInkColor
                                font.family: bodyFontFamily
                                font.pixelSize: 11
                            }
                        }
                        Text {
                            Layout.fillWidth: true
                            text: "恢复上次有效上下文；最近工程不自动打开。"
                            color: mutedInkColor
                            font.family: bodyFontFamily
                            font.pixelSize: 12
                            wrapMode: Text.WordWrap
                        }

                        ListView {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            clip: true
                            spacing: 4
                            model: root.displayProjects
                            delegate: Rectangle {
                                required property var modelData
                                width: ListView.view.width
                                implicitHeight: 38
                                radius: 8
                                color: recHover.hovered ? Qt.lighter(panelAltColor, 1.15) : panelAltColor
                                border.color: borderColor
                                border.width: 1
                                HoverHandler { id: recHover }
                                RowLayout {
                                    anchors.fill: parent
                                    anchors.margins: 10
                                    spacing: 8
                                    Rectangle {
                                        Layout.alignment: Qt.AlignVCenter
                                        implicitWidth: tagText.implicitWidth + 12
                                        implicitHeight: 18
                                        radius: 9
                                        color: accentColor
                                        Text {
                                            id: tagText
                                            anchors.centerIn: parent
                                            text: modelData.tag
                                            color: tokens.onAccentText
                                            font.family: bodyFontFamily
                                            font.pixelSize: 10
                                        }
                                    }
                                    ColumnLayout {
                                        Layout.fillWidth: true
                                        spacing: 1
                                        Text {
                                            text: modelData.name
                                            color: inkColor
                                            font.family: bodyFontFamily
                                            font.pixelSize: 12
                                            elide: Text.ElideRight
                                            Layout.fillWidth: true
                                        }
                                        Text {
                                            text: modelData.path
                                            color: mutedInkColor
                                            font.family: bodyFontFamily
                                            font.pixelSize: 10
                                            elide: Text.ElideRight
                                            Layout.fillWidth: true
                                        }
                                    }
                                    Text {
                                        text: "→"
                                        color: accentColor
                                        font.pixelSize: 14
                                    }
                                }
                                MouseArea {
                                    anchors.fill: parent
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: root.openRecentRequested(modelData.path)
                                }
                            }
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 10
                            WelcomeAction {
                                Layout.fillWidth: true
                                label: "打开工程"
                                hint: "本地工程文件"
                                compact: true
                                onClicked: root.openProjectRequested()
                            }
                            WelcomeAction {
                                Layout.fillWidth: true
                                label: "导入工程"
                                hint: "兼容性检查 / 迁移"
                                compact: true
                                onClicked: root.openProjectRequested()
                            }
                        }
                    }
                }
            }

            RowLayout {
                Layout.alignment: Qt.AlignHCenter
                spacing: 16
                WelcomeAction {
                    label: "运行当前工程"
                    hint: "预览 / 仿真（隔离投影）"
                    compact: true
                    onClicked: root.runProjectRequested()
                }
            }

            // #1177 U5：发布真实/模拟边界（#2908 U 序列收尾）——可交付演示的边界证据，
            // 明确哪些能力已接真实子系统、哪些是原型 mock，避免把模拟预览误当真实运行。
            Rectangle {
                Layout.alignment: Qt.AlignHCenter
                Layout.maximumWidth: 760
                Layout.fillWidth: true
                radius: 14
                color: Qt.lighter(panelAltColor, 1.02)
                border.color: borderColor
                border.width: 1
                Layout.preferredHeight: boundaryCol.implicitHeight + 32

                ColumnLayout {
                    id: boundaryCol
                    anchors { fill: parent; margins: 16 }
                    spacing: 10

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8
                        Rectangle { width: 8; height: 8; radius: 4; color: HyTokens.stateWarning }
                        Text {
                            text: "能力边界"
                            color: inkColor
                            font.pixelSize: 15
                            font.bold: true
                            font.family: headingFontFamily
                        }
                        Text {
                            Layout.alignment: Qt.AlignRight
                            text: root.prototypeMode ? "演示数据" : "未连接实时数据"
                            color: HyTokens.stateWarning
                            font.family: bodyFontFamily
                            font.pixelSize: 11
                        }
                    }

                    Text {
                        Layout.fillWidth: true
                        // 诚实边界：复用接口或关闭模拟都不等于现场接入，无需暴露内部函数名。
                        text: "当前为设计态演示。工程编辑与保存可真实使用；画面数值为示例，未连接实时数据源，也不代表已发布或已接入现场设备。"
                        color: mutedInkColor
                        font.family: bodyFontFamily
                        font.pixelSize: 11
                        wrapMode: Text.WordWrap
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 16
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 4
                            Text { text: "✓ 已可用"; color: HyTokens.stateGood; font.bold: true; font.family: bodyFontFamily; font.pixelSize: 12 }
                            Repeater {
                                model: root.publishBoundary.real || []
                                delegate: Text {
                                    required property var modelData
                                    Layout.fillWidth: true
                                    text: "• " + modelData
                                    color: inkColor
                                    font.family: bodyFontFamily
                                    font.pixelSize: 11
                                    wrapMode: Text.WordWrap
                                }
                            }
                        }
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 4
                            Text { text: "◐ 演示 / 未验证"; color: HyTokens.stateWarning; font.bold: true; font.family: bodyFontFamily; font.pixelSize: 12 }
                            Repeater {
                                model: root.publishBoundary.mock || []
                                delegate: Text {
                                    required property var modelData
                                    Layout.fillWidth: true
                                    text: "• " + modelData
                                    color: inkColor
                                    font.family: bodyFontFamily
                                    font.pixelSize: 11
                                    wrapMode: Text.WordWrap
                                }
                            }
                        }
                    }
                }
            }

            Item { Layout.fillHeight: true }

            Text {
                Layout.alignment: Qt.AlignHCenter
                text: "开源透明 · 本地优先 · 跨平台"
                color: mutedInkColor
                font.family: bodyFontFamily
                font.pixelSize: 11
            }
        }
    }

    component WelcomeAction: Rectangle {
        id: actionBtn
        required property string label
        property string hint: ""
        property bool primaryAction: false
        property bool compact: false
        signal clicked()

        implicitHeight: compact ? 40 : 52
        radius: 10
        color: actionHover.hovered
            ? Qt.lighter(primaryAction ? accentColor : panelColor, primaryAction ? 1.12 : 1.1)
            : (primaryAction ? accentColor : panelColor)
        border.color: primaryAction ? accentColor : borderColor
        border.width: 1
        HoverHandler { id: actionHover }

        RowLayout {
            anchors.fill: parent
            anchors.margins: compact ? 10 : 14
            spacing: 10
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 1
                Text {
                    text: actionBtn.label
                    color: primaryAction ? tokens.onAccentText : inkColor
                    font.pixelSize: compact ? 12 : 14
                    font.bold: true
                    font.family: bodyFontFamily
                }
                Text {
                    visible: actionBtn.hint !== ""
                    text: actionBtn.hint
                    color: primaryAction ? Qt.rgba(1, 1, 1, 0.75) : mutedInkColor
                    font.family: bodyFontFamily
                    font.pixelSize: 10
                }
            }
            Text {
                text: "→"
                color: primaryAction ? tokens.onAccentText : (actionHover.hovered ? accentColor : mutedInkColor)
                font.pixelSize: 15
            }
        }
        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onClicked: actionBtn.clicked()
        }
    }
}

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// P04 工程总览（真实工程驾驶舱）。恢复已批准 G2/G3：显示"当前真实工程"的身份 / 健康度 /
// 校验问题 / 下一步，而非固定的 PLC/HMI 演示画布。数据由壳层按当前工程注入。
import "../../../common/qml/theme" as SharedTokens

Rectangle {
    id: root
    property var tokens: SharedTokens.HySharedDesignTokens
    anchors.fill: parent
    clip: true

    // 真实工程上下文（由 HyDesignerShell 注入）
    property string projectName: ""
    property string projectFilePath: ""
    property bool projectReady: false
    property bool projectDirty: false
    property bool validationRan: false
    // 壳层以数组权威提供校验结果（每项含位置/描述）；此处用长度计数，避免把数组误赋给 int。
    property var validationErrors: []
    property var validationWarnings: []
    property int pageCount: -1
    property int elementCount: -1

    readonly property int errorCount: Array.isArray(root.validationErrors) ? root.validationErrors.length : 0
    readonly property int warningCount: Array.isArray(root.validationWarnings) ? root.validationWarnings.length : 0
    readonly property color panel: tokens.colorBgBase
    readonly property color border: tokens.pageSurfacePanelRaised
    readonly property color accent: tokens.pageAccentPrimary
    readonly property color muted: tokens.pageTextSecondary
    readonly property color ink: "#1F2328"
    readonly property color okColor: "#1E7B34"
    readonly property color warnColor: "#B26A00"
    readonly property color badColor: "#D93025"
    readonly property bool hasProject: projectName.length > 0
    readonly property string stateText: !hasProject ? "未打开工程"
        : (projectDirty ? "有未保存修改" : (projectReady ? "已就绪" : "已打开"))
    readonly property color stateColor: !hasProject ? muted
        : (projectDirty ? warnColor : (projectReady ? okColor : ink))

    signal backToWelcomeRequested()
    signal openCanvasRequested()
    signal openLibraryRequested()
    signal runValidationRequested()

    color: Qt.darker(panel, 1.06)

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // ---- top bar ----
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 44
            color: panel
            border.width: 1
            border.color: root.border
            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 14
                anchors.rightMargin: 14
                spacing: 10
                Text { text: "工程总览"; color: root.ink; font.pixelSize: 14; font.bold: true }
                Text { text: root.hasProject ? ("· " + root.projectName) : "· 未打开工程"; color: root.muted; font.pixelSize: 12 }
                Item { Layout.fillWidth: true }
                Button {
                    text: "进入画面编辑"
                    implicitHeight: 28
                    onClicked: root.openCanvasRequested()
                    contentItem: Text {
                        text: "进入画面编辑"
                        color: root.accent
                        font.pixelSize: 12
                        font.bold: true
                    }
                    background: Rectangle {
                        radius: 4
                        color: parent.hovered ? tokens.pageSurfacePanelRaised : "transparent"
                    }
                }
                Button {
                    text: "组件库"
                    implicitHeight: 28
                    onClicked: root.openLibraryRequested()
                    contentItem: Text {
                        text: "组件库"
                        color: root.accent
                        font.pixelSize: 12
                    }
                    background: Rectangle {
                        radius: 4
                        color: parent.hovered ? tokens.pageSurfacePanelRaised : "transparent"
                    }
                }
                Button {
                    text: "运行校验"
                    implicitHeight: 28
                    onClicked: root.runValidationRequested()
                    contentItem: Text {
                        text: "运行校验"
                        color: root.accent
                        font.pixelSize: 12
                    }
                    background: Rectangle {
                        radius: 4
                        color: parent.hovered ? tokens.pageSurfacePanelRaised : "transparent"
                    }
                }
                Button {
                    text: "← 欢迎页"
                    implicitHeight: 28
                    onClicked: root.backToWelcomeRequested()
                    contentItem: Text {
                        text: "← 欢迎页"
                        color: root.accent
                        font.pixelSize: 12
                    }
                    background: Rectangle {
                        radius: 4
                        color: parent.hovered ? tokens.pageSurfacePanelRaised : "transparent"
                    }
                }
            }
        }

        // ---- body（不滚动：沿用已批准 G2/G3 的定高驾驶舱布局，避免 ScrollView 在 offscreen 下
        //        触发滚动条 OpenThemeData 反复重绘导致 CPU 占满）----
        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 16
            anchors.leftMargin: 22
            anchors.rightMargin: 22
            anchors.topMargin: 16
            anchors.bottomMargin: 16

            // identity card
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: identityCol.implicitHeight + 28
                radius: 8
                color: root.panel
                border.width: 1
                border.color: root.border
                ColumnLayout {
                    id: identityCol
                    anchors.fill: parent
                    anchors.margins: 14
                    spacing: 6
                    Text { text: "当前工程"; color: root.muted; font.pixelSize: 11 }
                    Text { text: root.hasProject ? root.projectName : "（未打开工程）"; color: root.ink; font.pixelSize: 18; font.bold: true }
                    Text {
                        Layout.fillWidth: true
                        text: root.hasProject ? ("路径：" + root.projectFilePath) : "从欢迎页新建 / 打开工程后，此处显示当前工程上下文"
                        color: root.muted; font.pixelSize: 11; elide: Text.ElideMiddle
                    }
                    RowLayout {
                        spacing: 8
                        Rectangle {
                            radius: 3
                            color: Qt.rgba(root.stateColor.r, root.stateColor.g, root.stateColor.b, 0.12)
                            Layout.preferredWidth: stateTxt.implicitWidth + 12
                            Layout.preferredHeight: stateTxt.implicitHeight + 8
                            Text { id: stateTxt; anchors.centerIn: parent; text: "● " + root.stateText; color: root.stateColor; font.pixelSize: 11; font.bold: true }
                        }
                    }
                }
            }

            // metrics
            RowLayout {
                Layout.fillWidth: true
                spacing: 12
                Repeater {
                    model: [
                        { label: "画面页", value: root.pageCount >= 0 ? String(root.pageCount) : "—", hint: "工程画面" },
                        { label: "图元", value: root.elementCount >= 0 ? String(root.elementCount) : "—", hint: "画布图元" },
                        { label: "校验错误", value: root.validationRan ? String(root.errorCount) : "未校验", hint: "阻断项", bad: root.validationRan && root.errorCount > 0 },
                        { label: "校验警告", value: root.validationRan ? String(root.warningCount) : "未校验", hint: "建议项", warn: root.validationRan && root.warningCount > 0 }
                    ]
                    delegate: Rectangle {
                        required property var modelData
                        Layout.fillWidth: true
                        implicitHeight: 78
                        radius: 8
                        color: root.panel
                        border.width: 1
                        border.color: root.border
                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 12
                            spacing: 2
                            Text { text: modelData.value; color: modelData.bad ? root.badColor : (modelData.warn ? root.warnColor : root.ink); font.pixelSize: 20; font.bold: true }
                            Text { text: modelData.label; color: root.ink; font.pixelSize: 12 }
                            Text { text: modelData.hint; color: root.muted; font.pixelSize: 10 }
                        }
                    }
                }
            }

            // next steps
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: nextCol.implicitHeight + 28
                radius: 8
                color: root.panel
                border.width: 1
                border.color: root.border
                ColumnLayout {
                    id: nextCol
                    anchors.fill: parent
                    anchors.margins: 14
                    spacing: 6
                    Text { text: "下一步"; color: root.muted; font.pixelSize: 11 }
                    Text {
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                        color: root.ink; font.pixelSize: 12
                        text: {
                            if (!root.hasProject) return "尚未打开工程。请先在欢迎页（P01）新建 / 打开工程。"
                            if (!root.validationRan) return "尚未校验。建议先『运行校验』确认绑定与点位引用无误，再进入运行预览。"
                            if (root.errorCount > 0) return "存在 " + root.errorCount + " 项阻断校验错误，请先修复（数据 / 绑定）再发布运行。"
                            if (root.warningCount > 0) return "校验通过（含 " + root.warningCount + " 项警告）。可进入画面编辑（P11）完善画面，或运行时预览（P20）。"
                            return "校验通过。可进入画面编辑（P11）完善画面，或运行时预览（P20）。"
                        }
                    }
                }
            }

            Item { Layout.fillHeight: true; Layout.minimumHeight: 0 }
        }
    }
}

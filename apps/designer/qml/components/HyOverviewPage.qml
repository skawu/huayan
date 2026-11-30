pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// projectOverview 工程总览（真实工程驾驶舱）。恢复已批准 G2/G3：显示"当前真实工程"的身份 / 健康度 /
// 校验问题 / 下一步，而非固定的 PLC/HMI 演示画布。数据由壳层按当前工程注入。
import Huayan.DesignSystem 1.0
import "../app/ProjectLifecycle.js" as Lifecycle

Rectangle {
    id: root
    anchors.fill: parent
    clip: true

    // 真实工程上下文（由 HyDesignerShell 注入）
    property string projectName: ""
    property string projectFilePath: ""
    // Show just the filename in the default workbench: absolute user / customer
    // directories should not be projected on a shared-screen review capture.
    // File operations still use the unchanged full projectFilePath authority.
    readonly property string projectFileName: {
        const normalized = String(root.projectFilePath || "").replace(/\\/g, "/")
        return normalized.split("/").pop() || "未保存"
    }
    property bool projectReady: false
    property bool projectDirty: false
    property bool validationRan: false
    // 用户主动展开才显示完整磁盘路径；默认仅显示文件名，避免在共享画面投影绝对目录。
    property bool showFullProjectPath: false
    // 壳层以数组权威提供校验结果（每项含位置/描述）；此处用长度计数，避免把数组误赋给 int。
    property var validationErrors: []
    property var validationWarnings: []
    property int pageCount: -1
    property int elementCount: -1
    // 任务 B/C：壳层把验证时效与工程统计聚合为单一 var 事实投影；本页只读派生，
    // 避免逐属性注入对 qmllint（无类型信息）产生 missing-property 伪报。
    property var overviewFacts: ({})
    readonly property bool validationStale: !!(root.overviewFacts && root.overviewFacts.validationStale)
    readonly property string validationTime: (root.overviewFacts && root.overviewFacts.validationTime) || ""
    readonly property int tagCount: (root.overviewFacts && root.overviewFacts.tagCount) >= 0
        ? root.overviewFacts.tagCount : -1
    readonly property string entryPageId: (root.overviewFacts && root.overviewFacts.entryPageId) || ""
    readonly property string entryPageTitle: (root.overviewFacts && root.overviewFacts.entryPageTitle) || ""
    readonly property string savedAt: (root.overviewFacts && root.overviewFacts.savedAt) || ""

    readonly property int errorCount: Array.isArray(root.validationErrors) ? root.validationErrors.length : 0
    readonly property int warningCount: Array.isArray(root.validationWarnings) ? root.validationWarnings.length : 0

    // 生命周期从真实工程事实派生：有没有工程、在哪一步、当前唯一主操作是什么。
    readonly property var lifecycle: Lifecycle.derive({
        projectName: root.projectName,
        projectReady: root.projectReady,
        projectDirty: root.projectDirty,
        validationRan: root.validationRan,
        validationStale: root.validationStale,
        errorCount: root.errorCount,
        warningCount: root.warningCount
    })
    readonly property var lifecycleSteps: Lifecycle.steps()
    // #1177 B｜统一浅色设计系统（冻结 HyTokens），消除驾驶舱深色与应用壳浅色混搭。
    readonly property color panel: HyTokens.surfacePanel
    readonly property color border: HyTokens.borderSubtle
    readonly property color accent: HyTokens.brandPrimary
    readonly property color muted: HyTokens.textSecondary
    readonly property color ink: HyTokens.textPrimary
    readonly property color okColor: HyTokens.stateGood
    readonly property color warnColor: HyTokens.stateWarning
    readonly property color badColor: HyTokens.stateCritical
    readonly property bool hasProject: projectName.length > 0
    readonly property string stateText: !hasProject ? "未打开工程"
        : (projectDirty ? "有未保存修改" : (projectReady ? "已就绪" : "已打开"))
    readonly property color stateColor: !hasProject ? muted
        : (projectDirty ? warnColor : (projectReady ? okColor : ink))

    function lifecycleColor(tone) {
        if (tone === "bad") return root.badColor
        if (tone === "warn") return root.warnColor
        if (tone === "ok") return root.okColor
        return root.muted
    }

    signal backToWelcomeRequested()
    signal openCanvasRequested()
    signal openLibraryRequested()
    signal runValidationRequested()
    signal saveAsRequested()
    signal lifecycleActionRequested(string action)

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
                        color: parent.hovered ? HyTokens.surfacePanelAlt : "transparent"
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
                        color: parent.hovered ? HyTokens.surfacePanelAlt : "transparent"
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
                        color: parent.hovered ? HyTokens.surfacePanelAlt : "transparent"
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
                        color: parent.hovered ? HyTokens.surfacePanelAlt : "transparent"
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

            // 工程生命周期卡：先回答有没有工程、处于哪一步、现在唯一该做什么。
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: lifecycleCol.implicitHeight + 28
                radius: 8
                color: root.panel
                border.width: 1
                border.color: root.border
                ColumnLayout {
                    id: lifecycleCol
                    anchors.fill: parent
                    anchors.margins: 14
                    spacing: 8

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2
                            Text { text: "工程生命周期"; color: root.muted; font.pixelSize: 11 }
                            Text {
                                Layout.fillWidth: true
                                text: root.lifecycle.stage
                                color: root.lifecycleColor(root.lifecycle.tone)
                                font.pixelSize: 18; font.bold: true
                                elide: Text.ElideRight
                            }
                            Text {
                                Layout.fillWidth: true
                                text: root.hasProject
                                    ? (root.projectName + "  ·  " + (root.projectFileName || "尚未保存到文件"))
                                    : "当前没有工程"
                                color: root.muted; font.pixelSize: 11; elide: Text.ElideMiddle
                            }
                        }
                        Button {
                            text: root.lifecycle.primaryLabel
                            enabled: root.hasProject || root.lifecycle.primaryAction === "welcome"
                            onClicked: root.lifecycleActionRequested(String(root.lifecycle.primaryAction))
                        }
                    }

                    Text {
                        Layout.fillWidth: true
                        text: root.lifecycle.summary
                        color: root.ink
                        font.pixelSize: 12
                        wrapMode: Text.WordWrap
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 6
                        Repeater {
                            model: root.lifecycleSteps
                            delegate: Rectangle {
                                Layout.fillWidth: true
                                implicitHeight: 26
                                radius: 4
                                color: index <= root.lifecycle.step
                                    ? Qt.rgba(root.accent.r, root.accent.g, root.accent.b, 0.10)
                                    : root.surfacePanelAlt
                                border.width: index === root.lifecycle.step ? 2 : 1
                                border.color: index === root.lifecycle.step ? root.accent : root.border
                                Text {
                                    anchors.centerIn: parent
                                    text: (index + 1) + "  " + modelData.label
                                    color: index <= root.lifecycle.step ? root.accent : root.muted
                                    font.pixelSize: 11; font.bold: index === root.lifecycle.step
                                }
                            }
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
                        { label: "画面页", value: root.pageCount >= 0 ? String(root.pageCount) : "—", hint: "工程画面总数" },
                        { label: "图元", value: root.elementCount >= 0 ? String(root.elementCount) : "—", hint: "全工程图元总数" },
                        { label: "点位", value: root.tagCount >= 0 ? String(root.tagCount) : "—", hint: "工程点位定义" },
                        { label: "默认画面", value: root.entryPageTitle || "—", hint: "工程启动时首先打开的画面" },
                        // 校验结论只呈现一次：未校验/过期/错误+警告合并为一张卡，避免重复"未校验"卡。
                        { label: "校验状态",
                          value: !root.validationRan ? "未校验"
                                 : (root.validationStale ? "已过期"
                                    : (root.errorCount + root.warningCount === 0 ? "通过"
                                       : (root.errorCount + " 错误 / " + root.warningCount + " 警告"))),
                          hint: !root.validationRan ? "尚未运行工程校验"
                                : (root.validationStale ? "工程已修改，请重新校验" : "阻断项 / 建议项"),
                          bad: root.validationRan && !root.validationStale && root.errorCount > 0,
                          warn: root.validationRan && !root.validationStale && root.errorCount === 0 && root.warningCount > 0 }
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
                            if (!root.hasProject) return "尚未打开工程。请先在欢迎页新建 / 打开工程。"
                            if (!root.validationRan) return "尚未校验。建议先『运行校验』确认绑定与点位引用无误，再进入运行预览。"
                            if (root.validationStale) return "工程自上次校验后已修改，原结果已过期，请重新『运行校验』后再发布运行。"
                            if (root.errorCount > 0) return "存在 " + root.errorCount + " 项阻断校验错误，请先修复（数据 / 绑定）再发布运行。"
                            if (root.warningCount > 0) return "校验通过（含 " + root.warningCount + " 项警告）。可进入画面编辑完善画面，或运行时预览。"
                            return "校验通过。可进入画面编辑完善画面，或运行时预览。"
                        }
                    }
                }
            }

            // #1177 B：以真实工程上下文与快捷入口填满主区，消除历史大片无效空白。
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.minimumHeight: 156
                radius: 8
                color: root.panel
                border.width: 1
                border.color: root.border

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 14
                    spacing: HyTokens.spaceSm

                    Text {
                        text: "工程上下文"
                        color: root.muted
                        font.pixelSize: 11
                        font.family: HyTokens.fontFamily
                        Layout.fillWidth: true
                    }

                    GridLayout {
                        Layout.fillWidth: true
                        columns: 2
                        rowSpacing: 6
                        columnSpacing: 16

                        Text { text: "工程名称"; color: root.muted; font.pixelSize: 11; font.family: HyTokens.fontFamily }
                        Text {
                            text: root.hasProject ? (root.projectName || "未命名工程") : "（未打开工程）"
                            color: root.ink; font.pixelSize: 11; font.family: HyTokens.fontFamily
                            elide: Text.ElideMiddle; Layout.fillWidth: true
                        }
                        Text { text: "默认画面"; color: root.muted; font.pixelSize: 11; font.family: HyTokens.fontFamily }
                        Text {
                            text: root.entryPageTitle || "未设置"
                            color: root.ink; font.pixelSize: 11; font.family: HyTokens.fontFamily
                            Layout.fillWidth: true; elide: Text.ElideMiddle
                        }
                        Text { text: "会话状态"; color: root.muted; font.pixelSize: 11; font.family: HyTokens.fontFamily }
                        Text { text: root.stateText; color: root.stateColor; font.pixelSize: 11; font.family: HyTokens.fontFamily; Layout.fillWidth: true }
                        Text { text: "未保存修改"; color: root.muted; font.pixelSize: 11; font.family: HyTokens.fontFamily }
                        Text {
                            text: root.projectDirty ? "是 · 请先保存工程" : "否"
                            color: root.projectDirty ? root.warnColor : root.ink
                            font.pixelSize: 11; font.family: HyTokens.fontFamily; Layout.fillWidth: true
                        }
                        Text { text: "最近保存"; color: root.muted; font.pixelSize: 11; font.family: HyTokens.fontFamily }
                        Text {
                            text: root.savedAt || "未记录"
                            color: root.savedAt ? root.ink : root.muted
                            font.pixelSize: 11; font.family: HyTokens.fontFamily; Layout.fillWidth: true
                            elide: Text.ElideMiddle
                        }
                        Text { text: "最近校验"; color: root.muted; font.pixelSize: 11; font.family: HyTokens.fontFamily }
                        Text {
                            text: !root.validationRan ? "未校验"
                                : (root.validationStale ? ("已过期 · " + root.validationTime) : root.validationTime)
                            color: (!root.validationRan || root.validationStale) ? root.muted : root.okColor
                            font.pixelSize: 11; font.family: HyTokens.fontFamily; Layout.fillWidth: true
                            elide: Text.ElideMiddle
                        }
                        Text { text: "工程文件"; color: root.muted; font.pixelSize: 11; font.family: HyTokens.fontFamily }
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 6
                            Text {
                                // 默认只显示文件名；用户主动展开后才展示完整磁盘路径（不投影绝对目录到共享画面）。
                                text: root.showFullProjectPath
                                    ? (root.projectFilePath || "尚未保存到文件")
                                    : (root.projectFileName || "尚未保存到文件")
                                color: root.ink; font.pixelSize: 11; font.family: HyTokens.fontFamily
                                Layout.fillWidth: true; elide: Text.ElideMiddle
                            }
                            Button {
                                id: pathToggle
                                text: root.showFullProjectPath ? "隐藏路径" : "查看路径"
                                implicitHeight: 22
                                enabled: root.hasProject
                                onClicked: root.showFullProjectPath = !root.showFullProjectPath
                                contentItem: Text {
                                    text: pathToggle.text
                                    color: root.accent; font.pixelSize: 10
                                    horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                                }
                                background: Rectangle {
                                    radius: 3; color: "transparent"
                                    border.width: 1; border.color: root.border
                                }
                            }
                            Button {
                                id: saveAsBtn
                                objectName: "overviewSaveAsButton"
                                text: "另存为…"
                                implicitHeight: 22
                                enabled: root.hasProject
                                onClicked: root.saveAsRequested()
                                contentItem: Text {
                                    text: saveAsBtn.text
                                    color: root.accent; font.pixelSize: 10; font.bold: true
                                    horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                                }
                                background: Rectangle {
                                    radius: 3; color: saveAsBtn.hovered ? HyTokens.surfacePanelAlt : "transparent"
                                    border.width: 1; border.color: root.accent
                                }
                            }
                        }
                    }

                    Item { Layout.fillHeight: true }

                    Text {
                        text: "快捷入口"
                        color: root.muted
                        font.pixelSize: 11
                        font.family: HyTokens.fontFamily
                        Layout.fillWidth: true
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: HyTokens.spaceSm

                        Repeater {
                            model: [
                                { label: "画面编辑器", hint: "编辑画面与图元", action: "canvas" },
                                { label: "组件库", hint: "复用工业构件", action: "library" },
                                { label: "运行校验", hint: "检查工程问题", action: "validate" },
                                { label: "回到入口", hint: "新建或打开工程", action: "welcome" }
                            ]
                            delegate: Rectangle {
                                id: shortcut
                                required property var modelData
                                Layout.fillWidth: true
                                implicitHeight: 46
                                radius: HyTokens.radiusSm
                                color: shortcutHover.hovered ? HyTokens.selectionBackground : HyTokens.fillReadOnly
                                border.width: 1
                                border.color: HyTokens.borderSubtle

                                ColumnLayout {
                                    anchors.fill: parent
                                    anchors.margins: 6
                                    spacing: 2
                                    Text {
                                        text: modelData.label
                                        color: root.ink
                                        font.pixelSize: 11
                                        font.family: HyTokens.fontFamily
                                        Layout.fillWidth: true
                                    }
                                    Text {
                                        text: modelData.hint
                                        color: root.muted
                                        font.pixelSize: 10
                                        font.family: HyTokens.fontFamily
                                        Layout.fillWidth: true
                                    }
                                }
                                HoverHandler { id: shortcutHover }
                                TapHandler {
                                    onTapped: {
                                        switch (modelData.action) {
                                        case "canvas": root.openCanvasRequested(); break
                                        case "library": root.openLibraryRequested(); break
                                        case "validate": root.runValidationRequested(); break
                                        default: root.backToWelcomeRequested(); break
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}

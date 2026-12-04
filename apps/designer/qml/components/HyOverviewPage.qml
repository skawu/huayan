pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// projectOverview 工程总览（真实工程驾驶舱）。恢复已批准 G2/G3：显示"当前真实工程"的身份 / 健康度 /
// 校验问题 / 下一步，而非固定的 PLC/HMI 演示画布。数据由壳层按当前工程注入。
import Huayan.DesignSystem 1.0

Rectangle {
    id: root
    anchors.fill: parent
    clip: true

    // 唯一工作台 ViewModel（由 HyDesignerShell 注入）；本页不再自行派生生命周期或命令。
    property var workbench: ({})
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
    property var projectPages: []
    property var projectTags: []
    property var dataSources: []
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

    // 生命周期、命令、状态文案全部来自统一工作台 ViewModel。
    readonly property var lifecycle: (root.workbench && root.workbench.lifecycle)
        ? root.workbench.lifecycle : ({ stage: "未打开工程", summary: "", primaryLabel: "", primaryAction: "welcome", tone: "muted", step: 0 })
    readonly property var lifecycleSteps: (root.workbench && root.workbench.steps) ? root.workbench.steps : []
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
    readonly property string stateText: root.lifecycle.stage || "未打开工程"
    readonly property color stateColor: root.lifecycleColor(root.lifecycle.tone)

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

    color: HyTokens.surfaceCanvas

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
                anchors.leftMargin: HyTokens.spaceLg
                anchors.rightMargin: HyTokens.spaceLg
                spacing: HyTokens.spaceMd
                Text { text: "项目驾驶舱"; color: root.ink; font.pixelSize: HyTokens.fontSizePanelTitle; font.bold: true }
                Text { text: root.hasProject ? ("· " + root.projectName) : "· 未打开工程"; color: root.muted; font.pixelSize: HyTokens.fontSizeControl }
                Item { Layout.fillWidth: true }
                Button {
                    objectName: "overviewBackToEntryButton"
                    text: "项目入口"
                    implicitHeight: 32
                    onClicked: root.backToWelcomeRequested()
                    background: Rectangle { radius: 4; color: parent.hovered ? HyTokens.surfacePanelAlt : "transparent" }
                    contentItem: Text {
                        text: parent.text; color: root.accent; font.pixelSize: 12
                        horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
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
                implicitHeight: lifecycleCol.implicitHeight + HyTokens.spaceXl * 2
                radius: HyTokens.radiusMd
                color: root.panel
                border.width: HyTokens.borderWidthDefault
                border.color: root.border
                ColumnLayout {
                    id: lifecycleCol
                    anchors.fill: parent
                    anchors.margins: HyTokens.spaceLg
                    spacing: HyTokens.spaceSm

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2
                            Text { text: "工程生命周期"; color: root.muted; font.pixelSize: HyTokens.fontSizeCaption }
                            Text {
                                Layout.fillWidth: true
                                text: root.lifecycle.stage
                                color: root.lifecycleColor(root.lifecycle.tone)
                                font.pixelSize: HyTokens.fontSizeWorkspaceTitle; font.bold: true
                                elide: Text.ElideRight
                            }
                            Text {
                                Layout.fillWidth: true
                                text: root.hasProject
                                    ? (root.projectName + "  ·  " + (root.projectFileName || "尚未保存到文件"))
                                    : "当前没有工程"
                                color: root.muted; font.pixelSize: HyTokens.fontSizeCaption; elide: Text.ElideMiddle
                            }
                        }
                        Button {
                            id: lifecyclePrimaryButton
                            objectName: "overviewLifecyclePrimary"
                            Layout.preferredWidth: 200
                            Layout.preferredHeight: HyTokens.controlHeightLg
                            enabled: (root.workbench && root.workbench.commands.canPrimary !== undefined)
                                ? root.workbench.commands.canPrimary
                                : (root.hasProject || root.lifecycle.primaryAction === "welcome")
                            text: root.lifecycle.primaryLabel
                            onClicked: root.lifecycleActionRequested(String(root.lifecycle.primaryAction))
                            background: Rectangle {
                                radius: HyTokens.radiusSm
                                color: lifecyclePrimaryButton.enabled
                                       ? (lifecyclePrimaryButton.hovered ? HyTokens.brandPrimaryHover : HyTokens.brandPrimary)
                                       : HyTokens.fillDisabled
                                border.width: HyTokens.borderWidthDefault
                                border.color: lifecyclePrimaryButton.enabled ? HyTokens.brandPrimary : HyTokens.borderSubtle
                            }
                            contentItem: Text {
                                text: lifecyclePrimaryButton.text
                                color: lifecyclePrimaryButton.enabled ? HyTokens.textOnAccent : HyTokens.textDisabled
                                font.pixelSize: HyTokens.fontSizeControl
                                font.bold: true
                                font.family: HyTokens.fontFamily
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                                elide: Text.ElideRight
                            }
                        }
                    }

                    Text {
                        Layout.fillWidth: true
                        text: root.lifecycle.summary
                        color: root.ink
                        font.pixelSize: HyTokens.fontSizeBody
                        wrapMode: Text.WordWrap
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: HyTokens.spaceSm
                        Repeater {
                            model: root.lifecycleSteps
                            delegate: Rectangle {
                                required property int index
                                required property var modelData
                                Layout.fillWidth: true
                                implicitHeight: HyTokens.controlHeightSm
                                radius: HyTokens.radiusXs
                                // 只高亮当前检查点；不把 index < step 染成"已完成"，
                                // 因为那会声称尚未发生的校验/预览事实（审计报告 P0-2）。
                                color: index === root.lifecycle.step
                                    ? Qt.rgba(root.accent.r, root.accent.g, root.accent.b, 0.10)
                                    : HyTokens.surfacePanelAlt
                                border.width: index === root.lifecycle.step ? HyTokens.borderWidthStrong : HyTokens.borderWidthDefault
                                border.color: index === root.lifecycle.step ? root.accent : root.border
                                Text {
                                    anchors.centerIn: parent
                                    text: (index + 1) + "  " + modelData.label
                                    color: index === root.lifecycle.step ? root.accent : root.muted
                                    font.pixelSize: HyTokens.fontSizeCaption; font.bold: index === root.lifecycle.step
                                    font.family: HyTokens.fontFamily
                                }
                            }
                        }
                    }
                }
            }

            // 工程事实行表：编辑器式属性表，不用大卡片拼装驾驶舱。
            // 保留全部权威事实与校验结论语义，只改变信息的组织方式。
            Column {
                Layout.fillWidth: true
                spacing: 0
                Repeater {
                    model: [
                        { label: "画面页", value: root.pageCount >= 0 ? String(root.pageCount) : "—", hint: "工程画面总数" },
                        { label: "图元", value: root.elementCount >= 0 ? String(root.elementCount) : "—", hint: "全工程图元总数" },
                        { label: "点位", value: root.tagCount >= 0 ? String(root.tagCount) : "—", hint: "工程点位定义" },
                        { label: "默认画面", value: root.entryPageTitle || "—", hint: "工程启动时首先打开的画面" },
                        { label: "数据源", value: String(root.dataSources.length), hint: "外部连接定义数量" },
                        // 校验结论只呈现一次：未校验/过期/错误+警告合并为一行，避免重复"未校验"事实。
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
                    delegate: Column {
                        required property var modelData
                        required property int index
                        width: parent ? parent.width : 0
                        RowLayout {
                            width: parent.width
                            height: 30
                            spacing: HyTokens.spaceMd
                            Text {
                                text: modelData.label
                                color: root.muted
                                font.pixelSize: HyTokens.fontSizeCaption
                                font.family: HyTokens.fontFamily
                                elide: Text.ElideRight
                                Layout.preferredWidth: 96
                            }
                            Text {
                                text: modelData.value
                                color: modelData.bad ? root.badColor : (modelData.warn ? root.warnColor : root.ink)
                                font.pixelSize: HyTokens.fontSizeBody
                                font.bold: true
                                font.family: HyTokens.fontFamily
                                elide: Text.ElideRight
                                Layout.preferredWidth: 150
                            }
                            Text {
                                text: modelData.hint
                                color: root.muted
                                font.pixelSize: HyTokens.fontSizeCaption
                                font.family: HyTokens.fontFamily
                                elide: Text.ElideRight
                                Layout.fillWidth: true
                            }
                        }
                        Rectangle {
                            width: parent.width
                            height: 1
                            color: root.border
                            visible: index < 5
                        }
                    }
                }
            }

            // 工程上下文：真实事实与文件操作。摘要已在生命周期卡表达，不再重复“下一步”。
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.minimumHeight: 220
                radius: HyTokens.radiusMd
                color: root.panel
                border.width: 1
                border.color: root.border

                ColumnLayout {
                    id: contextCol
                    anchors.fill: parent
                    anchors.margins: HyTokens.spaceLg
                    spacing: HyTokens.spaceSm

                    Text {
                        text: "工程上下文"
                        color: root.muted
                        font.pixelSize: 11
                        font.family: HyTokens.fontFamily
                        Layout.fillWidth: true
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        spacing: HyTokens.spaceLg

                        GridLayout {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            columns: 2
                            rowSpacing: HyTokens.spaceSm
                            columnSpacing: HyTokens.spaceLg

                            Text { text: "工程名称"; color: root.muted; font.pixelSize: HyTokens.fontSizeCaption; font.family: HyTokens.fontFamily }
                            Text {
                                text: root.hasProject ? (root.projectName || "未命名工程") : "（未打开工程）"
                                color: root.ink; font.pixelSize: HyTokens.fontSizeBody; font.family: HyTokens.fontFamily
                                elide: Text.ElideMiddle; Layout.fillWidth: true
                            }
                            Text { text: "默认画面"; color: root.muted; font.pixelSize: HyTokens.fontSizeCaption; font.family: HyTokens.fontFamily }
                            Text {
                                text: root.entryPageTitle || "未设置"
                                color: root.ink; font.pixelSize: HyTokens.fontSizeBody; font.family: HyTokens.fontFamily
                                Layout.fillWidth: true; elide: Text.ElideMiddle
                            }
                            Text { text: "会话状态"; color: root.muted; font.pixelSize: HyTokens.fontSizeCaption; font.family: HyTokens.fontFamily }
                            Text { text: root.stateText; color: root.stateColor; font.pixelSize: HyTokens.fontSizeBody; font.family: HyTokens.fontFamily; Layout.fillWidth: true }
                            Text { text: "未保存修改"; color: root.muted; font.pixelSize: HyTokens.fontSizeCaption; font.family: HyTokens.fontFamily }
                            Text {
                                text: root.projectDirty ? "是 · 请先保存工程" : "否"
                                color: root.projectDirty ? root.warnColor : root.ink
                                font.pixelSize: HyTokens.fontSizeBody; font.family: HyTokens.fontFamily; Layout.fillWidth: true
                            }
                            Text { text: "最近保存"; color: root.muted; font.pixelSize: HyTokens.fontSizeCaption; font.family: HyTokens.fontFamily }
                            Text {
                                text: root.savedAt || "未记录"
                                color: root.savedAt ? root.ink : root.muted
                                font.pixelSize: HyTokens.fontSizeBody; font.family: HyTokens.fontFamily; Layout.fillWidth: true
                                elide: Text.ElideMiddle
                            }
                            Text { text: "最近校验"; color: root.muted; font.pixelSize: HyTokens.fontSizeCaption; font.family: HyTokens.fontFamily }
                            Text {
                                text: !root.validationRan ? "未校验"
                                    : (root.validationStale ? ("已过期 · " + root.validationTime) : root.validationTime)
                                color: (!root.validationRan || root.validationStale) ? root.muted : root.okColor
                                font.pixelSize: HyTokens.fontSizeBody; font.family: HyTokens.fontFamily; Layout.fillWidth: true
                                elide: Text.ElideMiddle
                            }
                            Text { text: "工程文件"; color: root.muted; font.pixelSize: HyTokens.fontSizeCaption; font.family: HyTokens.fontFamily }
                            RowLayout {
                                Layout.fillWidth: true
                                spacing: HyTokens.spaceSm
                                Text {
                                    // 默认只显示文件名；用户主动展开后才展示完整磁盘路径（不投影绝对目录到共享画面）。
                                    text: root.showFullProjectPath
                                        ? (root.projectFilePath || "尚未保存到文件")
                                        : (root.projectFileName || "尚未保存到文件")
                                    color: root.ink; font.pixelSize: HyTokens.fontSizeBody; font.family: HyTokens.fontFamily
                                    Layout.fillWidth: true; elide: Text.ElideMiddle
                                }
                                Button {
                                    id: pathToggle
                                    text: root.showFullProjectPath ? "隐藏路径" : "查看路径"
                                    implicitHeight: HyTokens.controlHeightXs
                                    enabled: root.hasProject
                                    onClicked: root.showFullProjectPath = !root.showFullProjectPath
                                    contentItem: Text {
                                        text: pathToggle.text
                                        color: root.accent; font.pixelSize: HyTokens.fontSizeCaption
                                        horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                                    }
                                    background: Rectangle {
                                        radius: HyTokens.radiusXs; color: "transparent"
                                        border.width: HyTokens.borderWidthDefault; border.color: root.border
                                    }
                                }
                                Button {
                                    id: saveAsBtn
                                    objectName: "overviewSaveAsButton"
                                    text: "另存为…"
                                    implicitHeight: HyTokens.controlHeightXs
                                    enabled: root.hasProject
                                    onClicked: root.saveAsRequested()
                                    contentItem: Text {
                                        text: saveAsBtn.text
                                        color: root.accent; font.pixelSize: HyTokens.fontSizeCaption; font.bold: true
                                        horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                                    }
                                    background: Rectangle {
                                        radius: HyTokens.radiusXs; color: saveAsBtn.hovered ? HyTokens.surfacePanelAlt : "transparent"
                                        border.width: HyTokens.borderWidthDefault; border.color: root.accent
                                    }
                                }
                            }
                        }

                        // 工程结构：来自同一份真实工程投影，不是第二份事实源。
                        Rectangle {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            Layout.minimumWidth: 360
                            radius: HyTokens.radiusMd
                            color: HyTokens.fillReadOnly
                            border.width: 1
                            border.color: HyTokens.borderSubtle

                            ColumnLayout {
                                anchors.fill: parent
                                anchors.margins: HyTokens.spaceLg
                                spacing: HyTokens.spaceSm

                                Text {
                                    text: "工程结构"
                                    color: root.muted
                                    font.pixelSize: HyTokens.fontSizeCaption
                                    font.family: HyTokens.fontFamily
                                    Layout.fillWidth: true
                                }

                                Text {
                                    text: "画面页"
                                    color: HyTokens.textPrimary
                                    font.pixelSize: HyTokens.fontSizeControl
                                    font.weight: HyTokens.fontWeightControl
                                    font.family: HyTokens.fontFamily
                                    Layout.fillWidth: true
                                }
                                Repeater {
                                    model: root.projectPages
                                    delegate: Item {
                                        required property var modelData
                                        Layout.fillWidth: true
                                        Layout.preferredHeight: 28
                                        Rectangle {
                                            anchors.fill: parent
                                            radius: HyTokens.radiusSm
                                            color: HyTokens.surfacePanel
                                            border.width: 1
                                            border.color: HyTokens.borderSubtle
                                            Text {
                                                anchors.fill: parent
                                                anchors.leftMargin: HyTokens.spaceSm
                                                anchors.rightMargin: HyTokens.spaceSm
                                                text: String(modelData.label || modelData.title || modelData.name || "未命名画面")
                                                color: HyTokens.textPrimary
                                                font.family: HyTokens.fontFamily
                                                font.pixelSize: HyTokens.fontSizeCaption
                                                elide: Text.ElideRight
                                                verticalAlignment: Text.AlignVCenter
                                            }
                                        }
                                    }
                                }
                                Text {
                                    visible: root.projectPages.length === 0
                                    text: "尚未建立画面页"
                                    color: HyTokens.textDisabled
                                    font.pixelSize: HyTokens.fontSizeCaption
                                    font.family: HyTokens.fontFamily
                                    Layout.fillWidth: true
                                }

                                Text {
                                    text: "点位"
                                    color: HyTokens.textPrimary
                                    font.pixelSize: HyTokens.fontSizeControl
                                    font.weight: HyTokens.fontWeightControl
                                    font.family: HyTokens.fontFamily
                                    Layout.fillWidth: true
                                    Layout.topMargin: HyTokens.spaceSm
                                }
                                Repeater {
                                    model: root.projectTags
                                    delegate: Item {
                                        required property var modelData
                                        Layout.fillWidth: true
                                        Layout.preferredHeight: 28
                                        Rectangle {
                                            anchors.fill: parent
                                            radius: HyTokens.radiusSm
                                            color: HyTokens.surfacePanel
                                            border.width: 1
                                            border.color: HyTokens.borderSubtle
                                            Text {
                                                anchors.fill: parent
                                                anchors.leftMargin: HyTokens.spaceSm
                                                anchors.rightMargin: HyTokens.spaceSm
                                                text: String(modelData.name || modelData.id || "未命名点位")
                                                      + (modelData.unit ? (" · " + String(modelData.unit)) : "")
                                                color: HyTokens.textPrimary
                                                font.family: HyTokens.fontFamily
                                                font.pixelSize: HyTokens.fontSizeCaption
                                                elide: Text.ElideRight
                                                verticalAlignment: Text.AlignVCenter
                                            }
                                        }
                                    }
                                }
                                Text {
                                    visible: root.projectTags.length === 0
                                    text: "尚未建立点位"
                                    color: HyTokens.textDisabled
                                    font.pixelSize: HyTokens.fontSizeCaption
                                    font.family: HyTokens.fontFamily
                                    Layout.fillWidth: true
                                }
                                Item { Layout.fillHeight: true }
                            }
                        }
                    }
                }
            }
        }
    }
}

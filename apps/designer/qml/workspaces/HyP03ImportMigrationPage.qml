pragma ComponentBehavior: Bound

// P03 工程导入与迁移（#1177 第一阶段：目的建设页面）
// 职责：检查兼容性、迁移问题与恢复策略后导入工程（IA 基线任务）。
// 交互：选择来源 → 兼容性检查（模拟）→ 问题清单按严重级呈现 → 选择恢复策略 → 导入。
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../prototype"

Rectangle {
    id: root
    color: HyPrototypeTheme.bgLight

    // 检查状态机："" 未检查 | "checking" | "done" | "importing" | "imported" | "failed"
    property string checkState: ""
    property string sourcePath: "D:/exports/beiyang-pump-v0.hyproj"
    property var issues: []
    property string strategy: "backup-migrate"   // backup-migrate | backup-only | abort
    property string importResult: ""

    readonly property var strategyMeta: [
        { key: "backup-migrate", label: "备份后迁移（推荐）", hint: "先导出兼容快照，再执行模型迁移" },
        { key: "backup-only", label: "仅备份不迁移", hint: "保留原样，仅生成可回退快照" },
        { key: "abort", label: "中止导入", hint: "任何阻塞问题出现时放弃导入" }
    ]

    function severityColor(s) {
        if (s === "blocking") return HyPrototypeTheme.dangerRed
        if (s === "warning") return HyPrototypeTheme.warning
        return HyPrototypeTheme.primaryBlue
    }
    function severityLabel(s) {
        if (s === "blocking") return "阻塞"
        if (s === "warning") return "警告"
        return "提示"
    }
    function hasBlocking() {
        for (let i = 0; i < issues.length; ++i) {
            if (issues[i].severity === "blocking") return true
        }
        return false
    }

    Timer {
        id: checkTimer
        interval: 50
        repeat: true
        triggeredOnStart: true
        onTriggered: {
            if (++tick >= 10) {
                checkTimer.running = false
                root.issues = [
                    { id: "i1", severity: "warning", title: "legacy schema v0 检测",
                      detail: "来源为 legacy bare 工程（schema v0），需经 #960 converter 投影为 ProjectDocument。" },
                    { id: "i2", severity: "info", title: "deploymentProfile 非默认",
                      detail: "部署配置将由 converter 归一化至 content.provenance（structural-default 事实）。" },
                    { id: "i3", severity: "blocking", title: "引用缺失: widget/pump-gauge/v2",
                      detail: "工程引用的组件资产不在本机资产库；导入前需补齐或改引用。" }
                ]
                root.checkState = "done"
            }
        }
        property int tick: 0
    }

    Timer {
        id: importTimer
        interval: 50
        repeat: true
        triggeredOnStart: true
        onTriggered: {
            if (++tick >= 10) {
                importTimer.running = false
                if (root.strategy === "abort" && root.hasBlocking()) {
                    root.checkState = "failed"
                    root.importResult = "已按恢复策略中止：存在阻塞问题（引用缺失）。"
                } else {
                    root.checkState = "imported"
                    root.importResult = "导入完成（模拟）：已生成兼容快照；阻塞问题需在工程内修复后重试发布。"
                }
            }
        }
        property int tick: 0
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: HyPrototypeTheme.marginPage + 6
        spacing: HyPrototypeTheme.spacingMd

        RowLayout {
            Layout.fillWidth: true
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2
                Text {
                    text: "P03 · 工程导入与迁移"
                    color: HyPrototypeTheme.textPrimary
                    font.family: HyPrototypeTheme.headingFont
                    font.pixelSize: 18
                    font.bold: true
                }
                Text {
                    text: "检查兼容性、迁移问题与恢复策略后导入工程；导入不建立第二工程事实源。"
                    color: HyPrototypeTheme.textSecondary
                    font.family: HyPrototypeTheme.bodyFont
                    font.pixelSize: 12
                }
            }
            Rectangle {
                implicitWidth: stateText.implicitWidth + 20
                implicitHeight: 24
                radius: HyPrototypeTheme.radiusMd
                color: HyPrototypeTheme.bgLight
                border.color: root.checkState === "failed" ? HyPrototypeTheme.dangerRed : HyPrototypeTheme.borderLight
                border.width: 1
                Text {
                    id: stateText
                    anchors.centerIn: parent
                    text: root.checkState === "" ? "未检查"
                        : (root.checkState === "checking" ? "检查中"
                        : (root.checkState === "done" ? "已检查"
                        : (root.checkState === "importing" ? "导入中"
                        : (root.checkState === "imported" ? "已导入" : "失败"))))
                    color: root.checkState === "failed" ? HyPrototypeTheme.dangerRed : HyPrototypeTheme.textSecondary
                    font.family: HyPrototypeTheme.bodyFont
                    font.pixelSize: 12
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: HyPrototypeTheme.spacingMd

            // ── 左：导入来源 ────────────────────────────────────────────
            Rectangle {
                Layout.preferredWidth: 360
                Layout.fillHeight: true
                radius: HyPrototypeTheme.radiusLg
                color: HyPrototypeTheme.panelLight
                border.color: HyPrototypeTheme.borderLight
                border.width: 1
                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: HyPrototypeTheme.spacingMd
                    spacing: HyPrototypeTheme.spacingSm

                    Text {
                        text: "导入来源"
                        color: HyPrototypeTheme.textPrimary
                        font.family: HyPrototypeTheme.bodyFont
                        font.pixelSize: 13
                        font.bold: true
                    }
                    Text {
                        text: "来源文件"
                        color: HyPrototypeTheme.textSecondary
                        font.family: HyPrototypeTheme.bodyFont
                        font.pixelSize: 11
                    }
                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 32
                        radius: HyPrototypeTheme.radiusSm
                        color: HyPrototypeTheme.bgLight
                        border.color: HyPrototypeTheme.borderLight
                        border.width: 1
                        TextInput {
                            anchors.fill: parent
                            anchors.margins: 8
                            text: root.sourcePath
                            color: HyPrototypeTheme.textPrimary
                            font.family: HyPrototypeTheme.monoFont
                            font.pixelSize: 12
                            selectByMouse: true
                            onTextEdited: { root.sourcePath = text; root.checkState = ""; root.issues = [] }
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 32
                        radius: HyPrototypeTheme.radiusSm
                        color: root.checkState === "checking" ? HyPrototypeTheme.borderLight : HyPrototypeTheme.primaryBlue
                        Text {
                            anchors.centerIn: parent
                            text: root.checkState === "checking" ? "检查中…" : "开始兼容性检查"
                            color: HyPrototypeTheme.onAccentText
                            font.family: HyPrototypeTheme.bodyFont
                            font.pixelSize: 12
                        }
                        MouseArea {
                            anchors.fill: parent
                            enabled: root.checkState !== "checking" && root.sourcePath.length > 0
                            cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                            onClicked: {
                                root.issues = []
                                root.checkState = "checking"
                                checkTimer.tick = 0
                                checkTimer.running = true
                            }
                        }
                    }

                    Text {
                        Layout.topMargin: HyPrototypeTheme.spacingSm
                        text: "最近导入"
                        color: HyPrototypeTheme.textSecondary
                        font.family: HyPrototypeTheme.bodyFont
                        font.pixelSize: 11
                    }
                    Repeater {
                        model: [
                            { name: "beiyang-pump-v0.hyproj", state: "阻塞" },
                            { name: "chiller-line-legacy.json", state: "已迁移" },
                            { name: "tank-farm-v0.hyproj", state: "已迁移" }
                        ]
                        delegate: Rectangle {
                            required property var modelData
                            Layout.fillWidth: true
                            implicitHeight: 34
                            radius: HyPrototypeTheme.radiusSm
                            color: modelData.name === root.sourcePath.split("/").pop()
                                ? HyPrototypeTheme.tableRowHover : HyPrototypeTheme.bgLight
                            border.color: HyPrototypeTheme.borderLight
                            border.width: 1
                            RowLayout {
                                anchors.fill: parent
                                anchors.margins: 8
                                spacing: 8
                                Text {
                                    Layout.fillWidth: true
                                    text: modelData.name
                                    color: HyPrototypeTheme.textPrimary
                                    font.family: HyPrototypeTheme.monoFont
                                    font.pixelSize: 11
                                    elide: Text.ElideRight
                                }
                                Text {
                                    text: modelData.state
                                    color: modelData.state === "阻塞" ? HyPrototypeTheme.dangerRed : HyPrototypeTheme.success
                                    font.family: HyPrototypeTheme.bodyFont
                                    font.pixelSize: 11
                                }
                            }
                            MouseArea {
                                anchors.fill: parent
                                cursorShape: Qt.PointingHandCursor
                                onClicked: {
                                    root.sourcePath = "D:/exports/" + modelData.name
                                    root.checkState = ""
                                    root.issues = []
                                }
                            }
                        }
                    }
                    Item { Layout.fillHeight: true }
                }
            }

            // ── 右：检查结果 / 恢复策略 ─────────────────────────────────
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                radius: HyPrototypeTheme.radiusLg
                color: HyPrototypeTheme.panelLight
                border.color: HyPrototypeTheme.borderLight
                border.width: 1
                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: HyPrototypeTheme.spacingMd
                    spacing: HyPrototypeTheme.spacingSm

                    Text {
                        text: "兼容性检查结果"
                        color: HyPrototypeTheme.textPrimary
                        font.family: HyPrototypeTheme.bodyFont
                        font.pixelSize: 13
                        font.bold: true
                    }

                    // 空状态
                    Text {
                        Layout.fillWidth: true
                        Layout.topMargin: 24
                        visible: root.checkState === ""
                        text: "尚未检查。选择来源文件后点击「开始兼容性检查」。"
                        color: HyPrototypeTheme.textSecondary
                        font.family: HyPrototypeTheme.bodyFont
                        font.pixelSize: 12
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.WordWrap
                    }

                    // 加载状态
                    RowLayout {
                        visible: root.checkState === "checking"
                        spacing: 8
                        Rectangle {
                            width: 16; height: 16; radius: 8
                            color: HyPrototypeTheme.primaryBlue
                            SequentialAnimation on opacity {
                                loops: Animation.Infinite
                                NumberAnimation { to: 0.3; duration: 400 }
                                NumberAnimation { to: 1.0; duration: 400 }
                            }
                        }
                        Text {
                            text: "正在解析 schema、引用与资产依赖…"
                            color: HyPrototypeTheme.textSecondary
                            font.family: HyPrototypeTheme.bodyFont
                            font.pixelSize: 12
                        }
                    }

                    // 问题清单
                    ListView {
                        visible: root.checkState === "done" || root.checkState === "importing"
                               || root.checkState === "imported" || root.checkState === "failed"
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        spacing: 6
                        model: root.issues
                        delegate: Rectangle {
                            required property var modelData
                            width: ListView.view.width
                            implicitHeight: 58
                            radius: HyPrototypeTheme.radiusMd
                            color: HyPrototypeTheme.bgLight
                            border.color: root.severityColor(modelData.severity)
                            border.width: 1
                            RowLayout {
                                anchors.fill: parent
                                anchors.margins: 8
                                spacing: 8
                                Rectangle {
                                    Layout.alignment: Qt.AlignTop
                                    implicitWidth: sevText.implicitWidth + 12
                                    implicitHeight: 20
                                    radius: 10
                                    color: root.severityColor(modelData.severity)
                                    Text {
                                        id: sevText
                                        anchors.centerIn: parent
                                        text: root.severityLabel(modelData.severity)
                                        color: HyPrototypeTheme.onAccentText
                                        font.family: HyPrototypeTheme.bodyFont
                                        font.pixelSize: 11
                                    }
                                }
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 2
                                    Text {
                                        text: modelData.title
                                        color: HyPrototypeTheme.textPrimary
                                        font.family: HyPrototypeTheme.bodyFont
                                        font.pixelSize: 12
                                        font.bold: true
                                    }
                                    Text {
                                        Layout.fillWidth: true
                                        text: modelData.detail
                                        color: HyPrototypeTheme.textSecondary
                                        font.family: HyPrototypeTheme.bodyFont
                                        font.pixelSize: 11
                                        wrapMode: Text.WordWrap
                                    }
                                }
                            }
                        }
                    }

                    // 恢复策略
                    Text {
                        visible: root.checkState === "done" || root.checkState === "importing"
                        text: "恢复策略"
                        color: HyPrototypeTheme.textPrimary
                        font.family: HyPrototypeTheme.bodyFont
                        font.pixelSize: 12
                        font.bold: true
                    }
                    Repeater {
                        visible: root.checkState === "done" || root.checkState === "importing"
                        model: root.strategyMeta
                        delegate: Rectangle {
                            required property var modelData
                            Layout.fillWidth: true
                            implicitHeight: 44
                            radius: HyPrototypeTheme.radiusSm
                            color: root.strategy === modelData.key ? HyPrototypeTheme.tableRowHover : HyPrototypeTheme.bgLight
                            border.color: root.strategy === modelData.key ? HyPrototypeTheme.primaryBlue : HyPrototypeTheme.borderLight
                            border.width: 1
                            RowLayout {
                                anchors.fill: parent
                                anchors.margins: 8
                                spacing: 8
                                Rectangle {
                                    Layout.alignment: Qt.AlignVCenter
                                    width: 14; height: 14; radius: 7
                                    border.color: root.strategy === modelData.key ? HyPrototypeTheme.primaryBlue : HyPrototypeTheme.textSecondary
                                    border.width: 1.5
                                    color: root.strategy === modelData.key ? HyPrototypeTheme.primaryBlue : "transparent"
                                }
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 1
                                    Text {
                                        text: modelData.label
                                        color: HyPrototypeTheme.textPrimary
                                        font.family: HyPrototypeTheme.bodyFont
                                        font.pixelSize: 12
                                    }
                                    Text {
                                        text: modelData.hint
                                        color: HyPrototypeTheme.textSecondary
                                        font.family: HyPrototypeTheme.bodyFont
                                        font.pixelSize: 10
                                    }
                                }
                            }
                            MouseArea {
                                anchors.fill: parent
                                cursorShape: Qt.PointingHandCursor
                                onClicked: root.strategy = modelData.key
                            }
                        }
                    }

                    // 导入操作与结果
                    RowLayout {
                        Layout.fillWidth: true
                        visible: root.checkState === "done" || root.checkState === "importing"
                        spacing: 8
                        Rectangle {
                            implicitWidth: importBtnText.implicitWidth + 24
                            implicitHeight: 30
                            radius: HyPrototypeTheme.radiusSm
                            color: root.checkState === "importing" ? HyPrototypeTheme.borderLight : HyPrototypeTheme.primaryBlue
                            Text {
                                id: importBtnText
                                anchors.centerIn: parent
                                text: root.checkState === "importing" ? "导入中…" : "执行导入"
                                color: HyPrototypeTheme.onAccentText
                                font.family: HyPrototypeTheme.bodyFont
                                font.pixelSize: 12
                            }
                            MouseArea {
                                anchors.fill: parent
                                enabled: root.checkState !== "importing"
                                cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                                onClicked: {
                                    root.checkState = "importing"
                                    importTimer.tick = 0
                                    importTimer.running = true
                                }
                            }
                        }
                        Text {
                            visible: root.hasBlocking()
                            text: "存在阻塞问题；若策略为「中止」将放弃导入。"
                            color: HyPrototypeTheme.dangerRed
                            font.family: HyPrototypeTheme.bodyFont
                            font.pixelSize: 11
                        }
                    }
                    Text {
                        Layout.fillWidth: true
                        visible: root.checkState === "imported" || root.checkState === "failed"
                        text: root.importResult
                        color: root.checkState === "imported" ? HyPrototypeTheme.success : HyPrototypeTheme.dangerRed
                        font.family: HyPrototypeTheme.bodyFont
                        font.pixelSize: 12
                        wrapMode: Text.WordWrap
                    }
                }
            }
        }
    }
}

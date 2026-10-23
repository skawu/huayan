pragma ComponentBehavior: Bound

// P23 构建、发布与证据（#1177 第一阶段：目的建设页面）
// 职责：发起 Release Baseline → RuntimeSnapshot → RuntimePackage 构建任务并呈现
//       校验、制品、失败、部署准备和审计证据（IA 基线任务）。
// 交互：发起构建（模拟三阶段进度）→ 阶段状态 → 制品清单（名称/大小/SHA-256）→ 证据面板。
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../prototype"

Rectangle {
    id: root
    color: HyPrototypeTheme.bgLight

    // 阶段状态机：pending | running | done | failed
    property var stages: [
        { id: "baseline", name: "Release Baseline", detail: "锁定工程修订 + 依赖锁 + 校验", state: "pending" },
        { id: "snapshot", name: "RuntimeSnapshot", detail: "投影为运行时快照（只读事实）", state: "pending" },
        { id: "package", name: "RuntimePackage", detail: "打包为可安装制品 + 生成证据", state: "pending" }
    ]
    property string buildState: "idle"   // idle | running | done | failed
    property var artifacts: []

    readonly property var artifactsFor: [
        { name: "huayan-runtime-0.1.0-win-x64.zip", size: "48.2 MB", sha: "9f2c1a7b4e8d3f60a1b2c3d4e5f60718" },
        { name: "huayan-runtime-0.1.0-linux-x64.tar.gz", size: "44.7 MB", sha: "3a5b7c9d1e2f4061829384756a7b8c9d" },
        { name: "runtime-package-0.1.0.hypkg", size: "1.2 MB", sha: "c4d5e6f708192a3b4c5d6e7f8091a2b3" }
    ]

    function stageMeta(s) {
        if (s === "done") return { label: "完成", color: HyPrototypeTheme.success }
        if (s === "running") return { label: "进行中", color: HyPrototypeTheme.primaryBlue }
        if (s === "failed") return { label: "失败", color: HyPrototypeTheme.dangerRed }
        return { label: "等待", color: HyPrototypeTheme.textSecondary }
    }

    Timer {
        id: buildTimer
        interval: 220
        repeat: true
        onTriggered: {
            const next = root.stages.slice()
            let idx = -1
            for (let i = 0; i < next.length; ++i) {
                if (next[i].state === "running") { idx = i; break }
            }
            if (idx < 0) {
                for (let i = 0; i < next.length; ++i) {
                    if (next[i].state === "pending") { idx = i; break }
                }
            }
            if (idx < 0) {
                buildTimer.stop()
                if (root.buildState === "running") {
                    root.buildState = "done"
                    root.artifacts = root.artifactsFor
                }
                return
            }
            // 首次构建演示一次失败：第一阶段第 6 个 tick 失败（重试时 failGuard=100 不再失败）
            if (idx === 0 && next[0].state !== "done" && ++failGuard >= 6) {
                next[0] = Object.assign({}, next[0], { state: "failed" })
                root.stages = next
                root.buildState = "failed"
                buildTimer.stop()
                return
            }
            if (next[idx].state === "running") {
                next[idx] = Object.assign({}, next[idx], { state: "done" })
                root.stages = next
                let allDone = true
                for (let i = 0; i < next.length; ++i)
                    if (next[i].state !== "done") allDone = false
                if (allDone) {
                    buildTimer.stop()
                    root.buildState = "done"
                    root.artifacts = root.artifactsFor
                }
            } else {
                next[idx] = Object.assign({}, next[idx], { state: "running" })
                root.stages = next
            }
        }
        property int failGuard: 0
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
                    text: "P23 · 构建、发布与证据"
                    color: HyPrototypeTheme.textPrimary
                    font.family: HyPrototypeTheme.headingFont
                    font.pixelSize: 18
                    font.bold: true
                }
                Text {
                    text: "演示 Release Baseline / RuntimeSnapshot / RuntimePackage 构建流程；呈现的校验、制品与证据为界面示例，不代表真实产物（真实构建 / 发布由 CI / CD 流水线执行）。"
                    color: HyPrototypeTheme.textSecondary
                    font.family: HyPrototypeTheme.bodyFont
                    font.pixelSize: 12
                    wrapMode: Text.WordWrap
                }
            }
            Rectangle {
                implicitWidth: buildStateText.implicitWidth + 20
                implicitHeight: 24
                radius: HyPrototypeTheme.radiusMd
                color: HyPrototypeTheme.bgLight
                border.color: root.buildState === "failed" ? HyPrototypeTheme.dangerRed
                    : (root.buildState === "done" ? HyPrototypeTheme.success : HyPrototypeTheme.borderLight)
                border.width: 1
                Text {
                    id: buildStateText
                    anchors.centerIn: parent
                    text: root.buildState === "idle" ? "未发起" : (root.buildState === "running" ? "构建演示中"
                        : (root.buildState === "done" ? "演示完成" : "演示失败"))
                    color: HyPrototypeTheme.textSecondary
                    font.family: HyPrototypeTheme.bodyFont
                    font.pixelSize: 12
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: p23Banner.implicitHeight + 16
            radius: HyPrototypeTheme.radiusMd
            color: HyPrototypeTheme.bgLight
            border.color: HyPrototypeTheme.warning
            border.width: 1
            Text {
                id: p23Banner
                anchors.fill: parent
                anchors.margins: 8
                text: "原型演示边界：本页不生成正式 RuntimePackage / 真实制品。下方构建流程与制品清单为界面演示（含占位 SHA-256）；真实构建、签名与发布由持续集成 / 交付流水线执行，本原型不触发真实发布。"
                color: HyPrototypeTheme.textPrimary
                font.family: HyPrototypeTheme.bodyFont
                font.pixelSize: 11
                wrapMode: Text.WordWrap
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: HyPrototypeTheme.spacingSm

            Rectangle {
                implicitWidth: buildBtnText.implicitWidth + 24
                implicitHeight: 32
                radius: HyPrototypeTheme.radiusSm
                color: root.buildState === "running" ? HyPrototypeTheme.borderLight : HyPrototypeTheme.primaryBlue
                Text {
                    id: buildBtnText
                    anchors.centerIn: parent
                    text: root.buildState === "running" ? "构建演示中…" : "发起构建演示（0.1.0 / internal）"
                    color: HyPrototypeTheme.onAccentText
                    font.family: HyPrototypeTheme.bodyFont
                    font.pixelSize: 12
                }
                MouseArea {
                    anchors.fill: parent
                    enabled: root.buildState !== "running"
                    cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                    onClicked: {
                        // 重置并重新开始（首次构建演示一次失败 → 重试成功）
                        const next = root.stages.slice()
                        for (let i = 0; i < next.length; ++i)
                            next[i] = Object.assign({}, next[i], { state: "pending" })
                        root.stages = next
                        root.artifacts = []
                        root.buildState = "running"
                        buildTimer.failGuard = 0
                        buildTimer.start()
                    }
                }
            }
            Rectangle {
                implicitWidth: retryText.implicitWidth + 24
                implicitHeight: 32
                radius: HyPrototypeTheme.radiusSm
                color: HyPrototypeTheme.bgLight
                border.color: root.buildState === "failed" ? HyPrototypeTheme.primaryBlue : HyPrototypeTheme.borderLight
                border.width: 1
                Text {
                    id: retryText
                    anchors.centerIn: parent
                    text: "重试构建"
                    color: root.buildState === "failed" ? HyPrototypeTheme.primaryBlue : HyPrototypeTheme.textSecondary
                    font.family: HyPrototypeTheme.bodyFont
                    font.pixelSize: 12
                }
                MouseArea {
                    anchors.fill: parent
                    enabled: root.buildState === "failed"
                    cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                    onClicked: {
                        const next = root.stages.slice()
                        for (let i = 0; i < next.length; ++i)
                            next[i] = Object.assign({}, next[i], { state: "pending" })
                        root.stages = next
                        root.buildState = "running"
                        buildTimer.failGuard = 100   // 重试不再失败
                        buildTimer.start()
                    }
                }
            }
            Item { Layout.fillWidth: true }
            Text {
                visible: root.buildState === "failed"
                text: "基线阶段失败（模拟）：依赖锁校验未过。修复后重试；失败不静默跳过。"
                color: HyPrototypeTheme.dangerRed
                font.family: HyPrototypeTheme.bodyFont
                font.pixelSize: 11
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: HyPrototypeTheme.spacingMd

            // ── 左：阶段 ────────────────────────────────────────────────
            Rectangle {
                Layout.preferredWidth: 420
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
                        text: "构建阶段"
                        color: HyPrototypeTheme.textPrimary
                        font.family: HyPrototypeTheme.bodyFont
                        font.pixelSize: 13
                        font.bold: true
                    }
                    Repeater {
                        model: root.stages
                        delegate: Rectangle {
                            required property var modelData
                            Layout.fillWidth: true
                            implicitHeight: 56
                            radius: HyPrototypeTheme.radiusSm
                            color: HyPrototypeTheme.bgLight
                            border.color: root.stageMeta(modelData.state).color
                            border.width: 1
                            RowLayout {
                                anchors.fill: parent
                                anchors.margins: 8
                                spacing: 10
                                Rectangle {
                                    Layout.alignment: Qt.AlignVCenter
                                    width: 10; height: 10; radius: 5
                                    color: root.stageMeta(modelData.state).color
                                }
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 2
                                    Text {
                                        text: (index + 1) + ". " + modelData.name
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
                                        font.pixelSize: 10
                                        wrapMode: Text.WordWrap
                                    }
                                }
                                Text {
                                    text: root.stageMeta(modelData.state).label
                                    color: root.stageMeta(modelData.state).color
                                    font.family: HyPrototypeTheme.bodyFont
                                    font.pixelSize: 11
                                }
                            }
                        }
                    }

                    Text {
                        Layout.topMargin: HyPrototypeTheme.spacingSm
                        text: "校验与问题（示例项 · 演示）"
                        color: HyPrototypeTheme.textPrimary
                        font.family: HyPrototypeTheme.bodyFont
                        font.pixelSize: 12
                        font.bold: true
                    }
                    Repeater {
                        model: [
                            { k: "Schema 校验", v: "通过", ok: true },
                            { k: "引用完整性", v: "通过", ok: true },
                            { k: "资产版本", v: "通过", ok: true },
                            { k: "部署准备", v: "目标未就绪时不阻塞构建", ok: true }
                        ]
                        delegate: RowLayout {
                            required property var modelData
                            Layout.fillWidth: true
                            spacing: 8
                            Text {
                                Layout.preferredWidth: 90
                                text: modelData.k
                                color: HyPrototypeTheme.textSecondary
                                font.family: HyPrototypeTheme.bodyFont
                                font.pixelSize: 11
                            }
                            Text {
                                Layout.fillWidth: true
                                text: modelData.v
                                color: modelData.ok ? HyPrototypeTheme.success : HyPrototypeTheme.dangerRed
                                font.family: HyPrototypeTheme.bodyFont
                                font.pixelSize: 11
                            }
                        }
                    }
                    Item { Layout.fillHeight: true }
                }
            }

            // ── 右：制品与证据 ──────────────────────────────────────────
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
                        text: "制品（模拟示例 · " + root.artifacts.length + " 条占位）"
                        color: HyPrototypeTheme.textPrimary
                        font.family: HyPrototypeTheme.bodyFont
                        font.pixelSize: 13
                        font.bold: true
                    }
                    Text {
                        Layout.fillWidth: true
                        text: "以下为构建流程演示占位条目；SHA-256 为示例值，不代表真实文件摘要，亦不可用于真实部署校验。"
                        color: HyPrototypeTheme.warning
                        font.family: HyPrototypeTheme.bodyFont
                        font.pixelSize: 10
                        wrapMode: Text.WordWrap
                    }
                    Text {
                        visible: root.artifacts.length === 0
                        Layout.fillWidth: true
                        text: root.buildState === "done" ? "演示流程完成但无占位制品（异常）。" : "尚未产生占位制品。发起构建演示并完成后在此列示。"
                        color: HyPrototypeTheme.textSecondary
                        font.family: HyPrototypeTheme.bodyFont
                        font.pixelSize: 12
                        wrapMode: Text.WordWrap
                    }
                    ListView {
                        visible: root.artifacts.length > 0
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        spacing: 4
                        model: root.artifacts
                        delegate: Rectangle {
                            required property var modelData
                            width: ListView.view.width
                            implicitHeight: 52
                            radius: HyPrototypeTheme.radiusSm
                            color: HyPrototypeTheme.bgLight
                            border.color: HyPrototypeTheme.borderLight
                            border.width: 1
                            ColumnLayout {
                                anchors.fill: parent
                                anchors.margins: 8
                                spacing: 2
                                RowLayout {
                                    Layout.fillWidth: true
                                    Text {
                                        Layout.fillWidth: true
                                        text: modelData.name
                                        color: HyPrototypeTheme.textPrimary
                                        font.family: HyPrototypeTheme.monoFont
                                        font.pixelSize: 11
                                        elide: Text.ElideRight
                                    }
                                    Text {
                                        text: modelData.size
                                        color: HyPrototypeTheme.textSecondary
                                        font.family: HyPrototypeTheme.monoFont
                                        font.pixelSize: 11
                                    }
                                }
                                Text {
                                    Layout.fillWidth: true
                                    text: "SHA-256 " + modelData.sha
                                    color: HyPrototypeTheme.textSecondary
                                    font.family: HyPrototypeTheme.monoFont
                                    font.pixelSize: 10
                                    elide: Text.ElideRight
                                }
                            }
                        }
                    }

                    Text {
                        Layout.topMargin: HyPrototypeTheme.spacingSm
                        text: "证据（界面演示 · 模拟）"
                        color: HyPrototypeTheme.textPrimary
                        font.family: HyPrototypeTheme.bodyFont
                        font.pixelSize: 12
                        font.bold: true
                    }
                    Text {
                        Layout.fillWidth: true
                        text: "以下证据为界面演示（模拟），非真实审计 / 校验记录；真实发布需由流水线产出可核验证据。"
                        color: HyPrototypeTheme.warning
                        font.family: HyPrototypeTheme.bodyFont
                        font.pixelSize: 10
                        wrapMode: Text.WordWrap
                    }
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        radius: HyPrototypeTheme.radiusSm
                        color: HyPrototypeTheme.bgLight
                        border.color: HyPrototypeTheme.borderLight
                        border.width: 1
                        ListView {
                            anchors.fill: parent
                            anchors.margins: 8
                            clip: true
                            model: [
                                { t: "校验报告：validation-report.json（0 错误 2 提示）" },
                                { t: "依赖锁：dependencies.lock（Qt 6.8.3 / paho 1.2.0 / open62541 1.3.x）" },
                                { t: "审计：build-0007 by dev@huayan.local at 14:35:02（模拟）" },
                                { t: "历史版本冲突提示：v0.1.0.0 已存在；本切片不复用旧号宣布新成果" }
                            ]
                            delegate: Text {
                                required property string modelData
                                width: ListView.view.width
                                text: "· " + modelData
                                color: HyPrototypeTheme.textSecondary
                                font.family: HyPrototypeTheme.bodyFont
                                font.pixelSize: 10
                                wrapMode: Text.WordWrap
                            }
                        }
                    }
                }
            }
        }
    }
}

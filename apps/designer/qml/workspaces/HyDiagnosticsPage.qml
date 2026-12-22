pragma ComponentBehavior: Bound

// diagnostics 在线诊断（#1177 第一阶段：目的建设页面）
// 职责：通过 Runtime Backend 执行只读诊断、差异查看和受控操作（IA 基线任务）。
// 交互：Backend 连接状态 → 只读实时表（刷新）→ 选中 Tag 三轴详情 + 差异视图 →
//       受控操作区（只读禁用，附说明）。
import QtQuick
import QtQuick.Layouts
import QtQuick.Controls
import Huayan.DesignSystem 1.0
import "../components"

Rectangle {
    id: root
    color: HyTokens.surfacePanel

    // #1177 U4 边界：本页为只读诊断原型，示例数据不代表实时质量信号；
    // 真实连接态须由 Runtime Backend 驱动，未连接时绝不显示绿/红等质量着色。
    // Read-only projection of the active ProjectDocumentController authority.
    property var projectDocument: ({})
    property var projectTagDefinitions: []
    property var validationHandler: null
    property int editingRevision: -1
    // Internal provider seam only. No network transport or write capability is granted here.
    property var analysisProvider: null
    property var analysisResult: null
    property string analysisStatus: ""
    property int analysisGeneration: 0
    onDiagnosticEvidenceChanged: {
        analysisGeneration += 1
        analysisResult = null
        analysisStatus = ""
    }
    function acceptAnalysis(generation, response) {
        if (generation !== analysisGeneration || !diagnosticEvidence || !response
                || !Array.isArray(response.suggestions) || response.suggestions.length > 32)
            return false
        const known = diagnosticEvidence.evidence.map(function(e) { return e.evidenceId })
        const suggestions = []
        for (const suggestion of response.suggestions) {
            if (!suggestion || typeof suggestion.text !== "string"
                    || suggestion.text.length === 0 || suggestion.text.length > 2000
                    || !Array.isArray(suggestion.evidenceIds) || !suggestion.evidenceIds.length
                    || suggestion.evidenceIds.length > 32
                    || !suggestion.evidenceIds.every(function(id) { return known.indexOf(id) >= 0 }))
                return false
            suggestions.push({ text: suggestion.text, evidenceIds: suggestion.evidenceIds.slice() })
        }
        analysisResult = { suggestions: suggestions, advisoryOnly: true }
        return true
    }
    function requestAnalysis() {
        analysisGeneration += 1
        analysisResult = null
        if (!diagnosticEvidence || !diagnosticEvidence.complete
                || typeof analysisProvider !== "function") return false
        const generation = analysisGeneration
        analysisStatus = "正在分析…"
        analysisProvider(JSON.parse(JSON.stringify(diagnosticEvidence)), function(response) {
            if (generation !== root.analysisGeneration) return
            root.analysisStatus = root.acceptAnalysis(generation, response) ? "分析完成，仅供参考" : "分析失败或响应不符合证据约束"
        })
        return true
    }
    property var diagnosticResult: null
    onEditingRevisionChanged: diagnosticResult = null
    readonly property string diagnosticProjectId: String(((projectDocument || {}).project || {}).projectId || "")
    onDiagnosticProjectIdChanged: diagnosticResult = null
    // Explicit allowlist: no document, tag values, endpoint, credentials,
    // free-text messages or sourceRef are exported to an AI consumer.
    readonly property var diagnosticEvidence: {
        if (!diagnosticResult || !diagnosticProjectId || editingRevision < 0) return null
        const rows = []
        const append = function (items, level) {
            for (let i = 0; i < items.length; ++i) {
                const item = items[i] || {}
                const code = String(item.code || "")
                if (!/^[A-Z][A-Z0-9_]{0,95}$/.test(code)) continue
                rows.push({ evidenceId: "E" + (rows.length + 1), code: code, level: level })
            }
        }
        append(diagnosticResult.errors || [], "error")
        append(diagnosticResult.warnings || [], "warning")
        return { schemaVersion: "huayan-engineering-diagnostic-evidence/1",
                 editingRevision: editingRevision, scope: "design-time",
                 evidence: rows, errorCount: (diagnosticResult.errors || []).length,
                 warningCount: (diagnosticResult.warnings || []).length,
                 complete: rows.length === (diagnosticResult.errors || []).length
                     + (diagnosticResult.warnings || []).length,
                 releaseAdmission: "not-evaluated" }
    }
    function runEngineeringDiagnosis() {
        diagnosticResult = null
        if (!projectAvailable || typeof validationHandler !== "function") return
        const revision = editingRevision
        const projectId = diagnosticProjectId
        if (!projectId || revision < 0) return
        const result = validationHandler(projectDocument)
        if (revision === editingRevision && projectId === diagnosticProjectId && result && typeof result.ok === "boolean")
            diagnosticResult = result
    }
    property string selectedTag: ""
    property var baselineValues: ({})
    readonly property var projectTags: {
        const doc = root.projectDocument || {}
        const rows = root.projectTagDefinitions || []
        return rows.map(function (row) {
            return { tag: String(row.name || row.id || ""), value: "—",
                     quality: String(row.dataType || "类型未定义"), freshness: "未观测",
                     source: "工程定义", ts: "—" }
        })
    }
    readonly property bool projectAvailable: !!(root.projectDocument && root.projectDocument.project)
    readonly property bool canRefresh: projectAvailable && typeof validationHandler === "function"
    onProjectDocumentChanged: {
        diagnosticResult = null
        const rows = root.projectTags
        if (!rows.some(function (row) { return row.tag === root.selectedTag }))
            root.selectedTag = rows.length ? rows[0].tag : ""
    }
    onProjectTagDefinitionsChanged: refreshProjectDiagnostics()
    function refreshProjectDiagnostics() {
        const rows = root.projectTags
        if (!rows.some(function (row) { return row.tag === root.selectedTag }))
            root.selectedTag = rows.length ? rows[0].tag : ""
    }

    readonly property var qualityColor: ({
        "good": HyTokens.stateGood,
        "uncertain": HyTokens.stateWarning,
        "bad": HyTokens.stateCriticalRed,
        "unknown": HyTokens.textSecondary
    })

    function selectedRow() {
        if (!projectAvailable) return null
        for (let i = 0; i < projectTags.length; ++i) if (projectTags[i].tag === selectedTag) return projectTags[i]
        return null
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: HyTokens.spaceMd + 6
        spacing: HyTokens.spaceMd

        RowLayout {
            Layout.fillWidth: true
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2
                Text {
                    text: "diagnostics · 工程诊断"
                    color: HyTokens.textPrimary
                    font.family: HyTokens.fontFamily
                    font.pixelSize: 18
                    font.bold: true
                }
                Text {
                    text: "基于当前工程文档进行只读检查；工程定义与现场观测数据严格区分。"
                    color: HyTokens.textSecondary
                    font.family: HyTokens.fontFamily
                    font.pixelSize: 12
                }
            }
            Rectangle {
                implicitWidth: connText.implicitWidth + 20
                implicitHeight: 24
                radius: HyTokens.radiusMd
                color: HyTokens.surfacePanel
                border.color: root.projectAvailable ? HyTokens.stateGood : HyTokens.stateCriticalRed
                border.width: 1
                RowLayout {
                    anchors.centerIn: parent
                    spacing: 6
                    Rectangle {
                        width: 8; height: 8; radius: 4
                        color: root.projectAvailable ? HyTokens.stateGood : HyTokens.stateCriticalRed
                    }
                    Text {
                        id: connText
                        text: root.projectAvailable ? "工程已加载" : "无可诊断工程"
                        color: HyTokens.textPrimary
                        font.family: HyTokens.fontFamily
                        font.pixelSize: 12
                    }
                }
            }
        }

        Text {
            Layout.fillWidth: true
            text: !root.diagnosticResult ? "尚未执行工程检查" :
                "当前修订 " + root.editingRevision + " · 错误 " + (root.diagnosticResult.errors || []).length
                + " · 警告 " + (root.diagnosticResult.warnings || []).length
            color: HyTokens.textPrimary
            wrapMode: Text.WordWrap
        }
        RowLayout {
            Layout.fillWidth: true
            Button {
                text: "AI 分析"
                enabled: typeof root.analysisProvider === "function" && !!root.diagnosticEvidence
                    && root.diagnosticEvidence.complete && root.diagnosticEvidence.evidence.length > 0
                    && root.analysisStatus !== "正在分析…"
                onClicked: root.requestAnalysis()
            }
            Text {
                Layout.fillWidth: true
                text: typeof root.analysisProvider !== "function" ? "本机模型未配置" : root.analysisStatus
                color: HyTokens.textSecondary
                wrapMode: Text.WordWrap
            }
        }
        ListView {
            Layout.fillWidth: true
            Layout.preferredHeight: Math.min(contentHeight, 120)
            clip: true
            model: root.analysisResult ? root.analysisResult.suggestions : []
            delegate: Text {
                required property var modelData
                width: ListView.view.width
                textFormat: Text.PlainText
                text: modelData.text + "（证据：" + modelData.evidenceIds.join(", ") + "）"
                color: HyTokens.textPrimary
                wrapMode: Text.WordWrap
            }
        }
        ListView {
            Layout.fillWidth: true
            Layout.preferredHeight: Math.min(contentHeight, 160)
            clip: true
            model: root.diagnosticResult ? [].concat(root.diagnosticResult.errors || [], root.diagnosticResult.warnings || []) : []
            delegate: Text {
                required property var modelData
                width: ListView.view.width
                text: String(modelData.code || "") + " · " + String(modelData.message || "")
                color: HyTokens.textPrimary
                wrapMode: Text.WordWrap
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: HyTokens.spaceMd

            // ── 左：实时只读表 ──────────────────────────────────────────
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                radius: HyTokens.radiusLg
                color: HyTokens.surfacePanelLight
                border.color: HyTokens.borderSubtleLight
                border.width: 1
                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: HyTokens.spaceMd
                    spacing: HyTokens.spaceSm

                    RowLayout {
                        Layout.fillWidth: true
                        Text {
                            Layout.fillWidth: true
                            text: "工程数据点（只读）"
                            color: HyTokens.textPrimary
                            font.family: HyTokens.fontFamily
                            font.pixelSize: 13
                            font.bold: true
                        }
                        Rectangle {
                            implicitWidth: refreshText.implicitWidth + 20
                            implicitHeight: 26
                            radius: HyTokens.radiusSm
                            color: root.canRefresh ? HyTokens.brandPrimary : HyTokens.borderSubtleLight
                            Text {
                                id: refreshText
                                anchors.centerIn: parent
                                text: "检查工程"
                                color: HyTokens.textOnAccent
                                font.family: HyTokens.fontFamily
                                font.pixelSize: 12
                            }
                            MouseArea {
                                anchors.fill: parent
                                enabled: root.canRefresh
                                cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                                onClicked: {
                                    if (root.canRefresh) root.runEngineeringDiagnosis()
                                }
                            }
                        }
                    }

                    // 表头
                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 28
                        color: HyTokens.fillReadOnlyBg
                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 8
                            anchors.rightMargin: 8
                            spacing: 8
                            Text { Layout.preferredWidth: 110; text: "Tag"; color: HyTokens.textSecondary; font.family: HyTokens.fontFamily; font.pixelSize: 10 }
                            Text { Layout.preferredWidth: 80; text: "值"; color: HyTokens.textSecondary; font.family: HyTokens.fontFamily; font.pixelSize: 10 }
                            Text { Layout.preferredWidth: 80; text: "数据类型"; color: HyTokens.textSecondary; font.family: HyTokens.fontFamily; font.pixelSize: 10 }
                            Text { Layout.preferredWidth: 110; text: "现场状态"; color: HyTokens.textSecondary; font.family: HyTokens.fontFamily; font.pixelSize: 10 }
                            Text { Layout.fillWidth: true; text: "定义来源"; color: HyTokens.textSecondary; font.family: HyTokens.fontFamily; font.pixelSize: 10 }
                        }
                    }

                    ListView {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        spacing: 2
                        model: root.projectAvailable ? root.projectTags : []
                        delegate: Rectangle {
                            required property var modelData
                            width: ListView.view.width
                            implicitHeight: 34
                            color: modelData.tag === root.selectedTag ? HyTokens.selectionBackground : HyTokens.surfacePanel
                            border.color: modelData.tag === root.selectedTag ? HyTokens.brandPrimary : HyTokens.borderSubtleLight
                            border.width: 1
                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 8
                                anchors.rightMargin: 8
                                spacing: 8
                                Text {
                                    Layout.preferredWidth: 110
                                    text: modelData.tag
                                    color: HyTokens.textPrimary
                                    font.family: HyTokens.fontCodeFamily
                                    font.pixelSize: 11
                                    elide: Text.ElideRight
                                }
                                Text {
                                    Layout.preferredWidth: 80
                                    text: modelData.value
                                    color: HyTokens.textPrimary
                                    font.family: HyTokens.fontCodeFamily
                                    font.pixelSize: 11
                                }
                                RowLayout {
                                    Layout.preferredWidth: 80
                                    spacing: 4
                                    Rectangle {
                                        width: 8; height: 8; radius: 4
                                        color: root.projectAvailable ? (root.qualityColor[modelData.quality] || HyTokens.textSecondary) : HyTokens.textSecondary
                                    }
                                    Text {
                                        text: modelData.quality
                                        color: HyTokens.textSecondary
                                        font.family: HyTokens.fontCodeFamily
                                        font.pixelSize: 10
                                    }
                                }
                                Text {
                                    Layout.preferredWidth: 110
                                    text: modelData.freshness
                                    color: modelData.freshness === "stale" ? HyTokens.stateWarning : HyTokens.textSecondary
                                    font.family: HyTokens.fontCodeFamily
                                    font.pixelSize: 10
                                }
                                Text {
                                    Layout.fillWidth: true
                                    text: modelData.ts
                                    color: HyTokens.textSecondary
                                    font.family: HyTokens.fontCodeFamily
                                    font.pixelSize: 10
                                }
                            }
                            MouseArea {
                                anchors.fill: parent
                                cursorShape: Qt.PointingHandCursor
                                onClicked: root.selectedTag = modelData.tag
                            }
                        }
                    }

                    Text {
                        visible: !root.projectAvailable
                        Layout.fillWidth: true
                        text: "当前展示工程定义数据；未接入现场观测值。"
                        color: HyTokens.stateCriticalRed
                        font.family: HyTokens.fontFamily
                        font.pixelSize: 11
                        wrapMode: Text.WordWrap
                    }
                }
            }

            // ── 右：详情 / 差异 / 受控操作 ──────────────────────────────
            Rectangle {
                Layout.preferredWidth: 380
                Layout.fillHeight: true
                radius: HyTokens.radiusLg
                color: HyTokens.surfacePanelLight
                border.color: HyTokens.borderSubtleLight
                border.width: 1
                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: HyTokens.spaceMd
                    spacing: HyTokens.spaceSm

                    Text {
                        text: "诊断详情 · " + root.selectedTag
                        color: HyTokens.textPrimary
                        font.family: HyTokens.fontFamily
                        font.pixelSize: 13
                        font.bold: true
                    }

                    GridLayout {
                        Layout.fillWidth: true
                        columns: 2
                        columnSpacing: 8
                        rowSpacing: 4
                        Repeater {
                            model: root.selectedRow() ? [
                                { k: "当前值", v: root.selectedRow().value },
                                { k: "样本质量", v: root.selectedRow().quality },
                                { k: "新鲜度", v: root.selectedRow().freshness },
                                { k: "来源", v: root.selectedRow().source },
                                { k: "来源时间", v: root.selectedRow().ts }
                            ] : []
                            delegate: RowLayout {
                                required property var modelData
                                Layout.fillWidth: true
                                Text {
                                    Layout.preferredWidth: 72
                                    text: modelData.k
                                    color: HyTokens.textSecondary
                                    font.family: HyTokens.fontFamily
                                    font.pixelSize: 11
                                }
                                Text {
                                    Layout.fillWidth: true
                                    text: modelData.v
                                    color: HyTokens.textPrimary
                                    font.family: HyTokens.fontCodeFamily
                                    font.pixelSize: 11
                                    elide: Text.ElideRight
                                }
                            }
                        }
                    }

                    Text {
                        Layout.topMargin: HyTokens.spaceSm
                        text: "工程定义检查"
                        color: HyTokens.textPrimary
                        font.family: HyTokens.fontFamily
                        font.pixelSize: 12
                        font.bold: true
                    }
                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 44
                        radius: HyTokens.radiusSm
                        color: HyTokens.surfacePanel
                        border.color: HyTokens.borderSubtleLight
                        border.width: 1
                        Text {
                            anchors.fill: parent
                            anchors.margins: 8
                            text: {
                                const row = root.selectedRow()
                                const base = root.baselineValues[root.selectedTag]
                                if (!row) return "未选择 Tag"
                                if (base === undefined) return "未接入现场数据，不进行数值比较"
                                return "基线 " + base + " → 当前 " + row.value
                                       + (base !== row.value ? "（存在差异）" : "（一致）")
                            }
                            color: HyTokens.textPrimary
                            font.family: HyTokens.fontCodeFamily
                            font.pixelSize: 11
                            wrapMode: Text.WordWrap
                            verticalAlignment: Text.AlignVCenter
                        }
                    }

                    Text {
                        Layout.topMargin: HyTokens.spaceSm
                        text: "受控操作"
                        color: HyTokens.textPrimary
                        font.family: HyTokens.fontFamily
                        font.pixelSize: 12
                        font.bold: true
                    }
                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 56
                        radius: HyTokens.radiusSm
                        color: HyTokens.surfacePanelLight
                        border.color: HyTokens.borderSubtleLight
                        border.width: 1
                        Text {
                            anchors.fill: parent
                            anchors.margins: 8
                            text: "只读模式：本页不修改工程，不控制现场设备。AI 诊断尚未接入时，仅展示工程事实。"
                            color: HyTokens.textSecondary
                            font.family: HyTokens.fontFamily
                            font.pixelSize: 10
                            wrapMode: Text.WordWrap
                            verticalAlignment: Text.AlignVCenter
                        }
                    }
                    Item { Layout.fillHeight: true }
                }
            }
        }
    }
}

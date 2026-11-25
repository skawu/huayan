pragma ComponentBehavior: Bound

// alarmRules 告警规则编辑器（#1177 第一阶段：目的建设页面）
// 职责：配置告警条件、级别、确认和恢复语义（IA 基线任务）。
// 交互：规则列表（启用/停用、选择、新增、删除）+ 条件编辑器（比较符/阈值/级别/消息）
//       + 实时求值预览（当前值 vs 阈值，诚实呈现「将触发/不触发」）。
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

Rectangle {
    id: root
    color: HyDesignerPageTheme.bgLight

    property var rules: [
        { id: "ar-1", name: "泵前压力高报", tag: "pressure", op: ">", threshold: 1.6, level: "high", enabled: true,
          message: "泵前压力超过 1.6 MPa" },
        { id: "ar-2", name: "电机未运行", tag: "motor_status", op: "==", threshold: 0, level: "medium", enabled: true,
          message: "电机状态为非运行" },
        { id: "ar-3", name: "罐液位低报", tag: "tank_level", op: "<", threshold: 0.3, level: "low", enabled: false,
          message: "罐液位低于 30%" }
    ]
    property string selectedId: "ar-1"
    // 模拟当前值（真实运行态由 Runtime 唯一权威提供；原型本地演示）
    property var currentValues: ({ "pressure": 1.72, "motor_status": 1, "tank_level": 0.45 })
    // #1177 U4 边界：求值预览只在全局「模拟预览」模式下展示 mock 当前值；
    // REAL 模式下当前值由 RTDB/运行态提供，原型不预览（与 preview 一致）。
    property bool simulationPreviewEnabled: true

    readonly property var ops: [">", ">=", "<", "<=", "=="]
    readonly property var levels: [
        { key: "high", label: "高级", color: HyDesignerPageTheme.dangerRed },
        { key: "medium", label: "中级", color: HyDesignerPageTheme.warning },
        { key: "low", label: "低级", color: HyDesignerPageTheme.primaryBlue }
    ]

    function selectedRule() {
        for (let i = 0; i < rules.length; ++i) if (rules[i].id === selectedId) return rules[i]
        return null
    }
    function levelMeta(k) {
        for (let i = 0; i < levels.length; ++i) if (levels[i].key === k) return levels[i]
        return levels[2]
    }
    function patchSelected(fields) {
        const next = rules.slice()
        for (let i = 0; i < next.length; ++i) {
            if (next[i].id === selectedId) { next[i] = Object.assign({}, next[i], fields); break }
        }
        rules = next
    }
    function evaluate(rule) {
        if (!root.simulationPreviewEnabled)
            return { state: "offline", text: "真实接入模式：当前值由 RTDB/运行态提供，原型不预览" }
        const v = currentValues[rule.tag]
        if (v === undefined) return { state: "unknown", text: "无当前值（离线）" }
        let hit = false
        switch (rule.op) {
        case ">": hit = v > rule.threshold; break
        case ">=": hit = v >= rule.threshold; break
        case "<": hit = v < rule.threshold; break
        case "<=": hit = v <= rule.threshold; break
        case "==": hit = v === rule.threshold; break
        }
        return hit
            ? { state: "trigger", text: "将触发（当前 " + v + " " + rule.op + " " + rule.threshold + "）" }
            : { state: "ok", text: "不触发（当前 " + v + " " + rule.op + " " + rule.threshold + "）" }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: HyDesignerPageTheme.marginPage + 6
        spacing: HyDesignerPageTheme.spacingMd

        RowLayout {
            Layout.fillWidth: true
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2
                Text {
                    text: "alarmRules · 告警规则编辑器"
                    color: HyDesignerPageTheme.textPrimary
                    font.family: HyDesignerPageTheme.headingFont
                    font.pixelSize: 18
                    font.bold: true
                }
                Text {
                    text: "配置告警条件、级别、确认和恢复语义；规则评估由运行态执行，本页只定义规则。"
                    color: HyDesignerPageTheme.textSecondary
                    font.family: HyDesignerPageTheme.bodyFont
                    font.pixelSize: 12
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: HyDesignerPageTheme.spacingMd

            // ── 左：规则列表 ────────────────────────────────────────────
            Rectangle {
                Layout.preferredWidth: 380
                Layout.fillHeight: true
                radius: HyDesignerPageTheme.radiusLg
                color: HyDesignerPageTheme.panelLight
                border.color: HyDesignerPageTheme.borderLight
                border.width: 1
                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: HyDesignerPageTheme.spacingMd
                    spacing: HyDesignerPageTheme.spacingSm

                    RowLayout {
                        Layout.fillWidth: true
                        Text {
                            Layout.fillWidth: true
                            text: "规则（" + root.rules.length + "）"
                            color: HyDesignerPageTheme.textPrimary
                            font.family: HyDesignerPageTheme.bodyFont
                            font.pixelSize: 13
                            font.bold: true
                        }
                        Rectangle {
                            implicitWidth: 56
                            implicitHeight: 26
                            radius: HyDesignerPageTheme.radiusSm
                            color: HyDesignerPageTheme.primaryBlue
                            Text {
                                anchors.centerIn: parent
                                text: "新增"
                                color: HyDesignerPageTheme.onAccentText
                                font.family: HyDesignerPageTheme.bodyFont
                                font.pixelSize: 12
                            }
                            MouseArea {
                                anchors.fill: parent
                                cursorShape: Qt.PointingHandCursor
                                onClicked: {
                                    const n = root.rules.length + 1
                                    const r = { id: "ar-" + n, name: "新规则 " + n, tag: "pressure", op: ">",
                                                threshold: 2.0, level: "medium", enabled: true, message: "" }
                                    root.rules = root.rules.concat([r])
                                    root.selectedId = r.id
                                }
                            }
                        }
                    }

                    ListView {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        spacing: 6
                        model: root.rules
                        delegate: Rectangle {
                            required property var modelData
                            width: ListView.view.width
                            implicitHeight: 62
                            radius: HyDesignerPageTheme.radiusMd
                            color: modelData.id === root.selectedId ? HyDesignerPageTheme.tableRowHover : HyDesignerPageTheme.bgLight
                            border.color: modelData.id === root.selectedId ? HyDesignerPageTheme.primaryBlue : HyDesignerPageTheme.borderLight
                            border.width: 1
                            RowLayout {
                                anchors.fill: parent
                                anchors.margins: 8
                                spacing: 8
                                Rectangle {
                                    Layout.alignment: Qt.AlignTop
                                    implicitWidth: 6
                                    implicitHeight: 40
                                    radius: 3
                                    color: root.levelMeta(modelData.level).color
                                    opacity: modelData.enabled ? 1.0 : 0.3
                                }
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 2
                                    Text {
                                        text: modelData.name
                                        color: modelData.enabled ? HyDesignerPageTheme.textPrimary : HyDesignerPageTheme.textSecondary
                                        font.family: HyDesignerPageTheme.bodyFont
                                        font.pixelSize: 12
                                        font.bold: true
                                        elide: Text.ElideRight
                                        Layout.fillWidth: true
                                    }
                                    Text {
                                        text: modelData.tag + " " + modelData.op + " " + modelData.threshold
                                              + " · " + root.levelMeta(modelData.level).label
                                              + (modelData.enabled ? "" : " · 已停用")
                                        color: HyDesignerPageTheme.textSecondary
                                        font.family: HyDesignerPageTheme.monoFont
                                        font.pixelSize: 11
                                        elide: Text.ElideRight
                                        Layout.fillWidth: true
                                    }
                                }
                                Rectangle {
                                    implicitWidth: swText.implicitWidth + 8
                                    implicitHeight: 18
                                    radius: 9
                                    color: modelData.enabled ? HyDesignerPageTheme.success : HyDesignerPageTheme.borderLight
                                    Text {
                                        id: swText
                                        anchors.centerIn: parent
                                        text: modelData.enabled ? "启用" : "停用"
                                        color: HyDesignerPageTheme.onAccentText
                                        font.family: HyDesignerPageTheme.bodyFont
                                        font.pixelSize: 10
                                    }
                                    MouseArea {
                                        anchors.fill: parent
                                        cursorShape: Qt.PointingHandCursor
                                        onClicked: {
                                            const next = root.rules.slice()
                                            for (let i = 0; i < next.length; ++i)
                                                if (next[i].id === modelData.id)
                                                    next[i] = Object.assign({}, next[i], { enabled: !next[i].enabled })
                                            root.rules = next
                                        }
                                    }
                                }
                            }
                            MouseArea {
                                anchors.fill: parent
                                cursorShape: Qt.PointingHandCursor
                                onClicked: root.selectedId = modelData.id
                            }
                        }
                    }
                }
            }

            // ── 右：条件编辑器 ──────────────────────────────────────────
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                radius: HyDesignerPageTheme.radiusLg
                color: HyDesignerPageTheme.panelLight
                border.color: HyDesignerPageTheme.borderLight
                border.width: 1
                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: HyDesignerPageTheme.spacingMd
                    spacing: HyDesignerPageTheme.spacingSm

                    Text {
                        text: "条件 · " + (root.selectedRule() ? root.selectedRule().name : "未选择")
                        color: HyDesignerPageTheme.textPrimary
                        font.family: HyDesignerPageTheme.bodyFont
                        font.pixelSize: 13
                        font.bold: true
                    }

                    ScrollView {
                        id: ruleScroll
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        ColumnLayout {
                            width: ruleScroll.width
                            spacing: HyDesignerPageTheme.spacingSm

                            Repeater {
                                model: root.selectedRule() ? [
                                    { key: "name", label: "规则名称", mono: false },
                                    { key: "tag", label: "关联 Tag", mono: true },
                                    { key: "threshold", label: "阈值", mono: true },
                                    { key: "message", label: "告警消息", mono: false }
                                ] : []
                                delegate: RowLayout {
                                    required property var modelData
                                    Layout.fillWidth: true
                                    spacing: HyDesignerPageTheme.spacingSm
                                    Text {
                                        Layout.preferredWidth: 72
                                        text: modelData.label
                                        color: HyDesignerPageTheme.textSecondary
                                        font.family: HyDesignerPageTheme.bodyFont
                                        font.pixelSize: 12
                                    }
                                    Rectangle {
                                        Layout.fillWidth: true
                                        implicitHeight: 30
                                        radius: HyDesignerPageTheme.radiusSm
                                        color: HyDesignerPageTheme.bgLight
                                        border.color: HyDesignerPageTheme.borderLight
                                        border.width: 1
                                        TextInput {
                                            anchors.fill: parent
                                            anchors.margins: 8
                                            text: {
                                                const r = root.selectedRule()
                                                return r ? String(r[modelData.key]) : ""
                                            }
                                            color: HyDesignerPageTheme.textPrimary
                                            font.family: modelData.mono ? HyDesignerPageTheme.monoFont : HyDesignerPageTheme.bodyFont
                                            font.pixelSize: 12
                                            selectByMouse: true
                                            onTextEdited: {
                                                const patch = {}
                                                patch[modelData.key] = modelData.key === "threshold" ? parseFloat(text) : text
                                                root.patchSelected(patch)
                                            }
                                        }
                                    }
                                }
                            }

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: HyDesignerPageTheme.spacingSm
                                Text {
                                    Layout.preferredWidth: 72
                                    text: "比较符"
                                    color: HyDesignerPageTheme.textSecondary
                                    font.family: HyDesignerPageTheme.bodyFont
                                    font.pixelSize: 12
                                }
                                Repeater {
                                    model: root.ops
                                    delegate: Rectangle {
                                        required property var modelData
                                        implicitWidth: 40
                                        implicitHeight: 28
                                        radius: HyDesignerPageTheme.radiusSm
                                        color: root.selectedRule() && root.selectedRule().op === modelData
                                            ? HyDesignerPageTheme.primaryBlue : HyDesignerPageTheme.bgLight
                                        border.color: root.selectedRule() && root.selectedRule().op === modelData
                                            ? HyDesignerPageTheme.primaryBlue : HyDesignerPageTheme.borderLight
                                        border.width: 1
                                        Text {
                                            anchors.centerIn: parent
                                            text: modelData
                                            color: root.selectedRule() && root.selectedRule().op === modelData
                                                ? HyDesignerPageTheme.onAccentText : HyDesignerPageTheme.textPrimary
                                            font.family: HyDesignerPageTheme.monoFont
                                            font.pixelSize: 12
                                        }
                                        MouseArea {
                                            anchors.fill: parent
                                            cursorShape: Qt.PointingHandCursor
                                            onClicked: root.patchSelected({ op: modelData })
                                        }
                                    }
                                }
                            }

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: HyDesignerPageTheme.spacingSm
                                Text {
                                    Layout.preferredWidth: 72
                                    text: "级别"
                                    color: HyDesignerPageTheme.textSecondary
                                    font.family: HyDesignerPageTheme.bodyFont
                                    font.pixelSize: 12
                                }
                                Repeater {
                                    model: root.levels
                                    delegate: Rectangle {
                                        required property var modelData
                                        implicitWidth: 64
                                        implicitHeight: 28
                                        radius: HyDesignerPageTheme.radiusSm
                                        color: root.selectedRule() && root.selectedRule().level === modelData.key
                                            ? modelData.color : HyDesignerPageTheme.bgLight
                                        border.color: modelData.color
                                        border.width: 1
                                        Text {
                                            anchors.centerIn: parent
                                            text: modelData.label
                                            color: root.selectedRule() && root.selectedRule().level === modelData.key
                                                ? HyDesignerPageTheme.onAccentText : HyDesignerPageTheme.textPrimary
                                            font.family: HyDesignerPageTheme.bodyFont
                                            font.pixelSize: 12
                                        }
                                        MouseArea {
                                            anchors.fill: parent
                                            cursorShape: Qt.PointingHandCursor
                                            onClicked: root.patchSelected({ level: modelData.key })
                                        }
                                    }
                                }
                            }

                            // 求值预览
                            Rectangle {
                                Layout.fillWidth: true
                                Layout.topMargin: HyDesignerPageTheme.spacingSm
                                implicitHeight: evalRow.implicitHeight + 16
                                radius: HyDesignerPageTheme.radiusMd
                                color: HyDesignerPageTheme.bgLight
                                border.color: HyDesignerPageTheme.borderLight
                                border.width: 1
                                property var evalResult: root.selectedRule() ? root.evaluate(root.selectedRule()) : null
                                RowLayout {
                                    id: evalRow
                                    anchors.fill: parent
                                    anchors.margins: 8
                                    spacing: 8
                                    Rectangle {
                                        Layout.alignment: Qt.AlignVCenter
                                        width: 10; height: 10; radius: 5
                                        color: parent.parent.evalResult
                                            ? (parent.parent.evalResult.state === "trigger" ? HyDesignerPageTheme.dangerRed
                                               : (parent.parent.evalResult.state === "ok" ? HyDesignerPageTheme.success : HyDesignerPageTheme.textSecondary))
                                            : HyDesignerPageTheme.textSecondary
                                    }
                                    Text {
                                        Layout.fillWidth: true
                                        text: parent.parent.evalResult ? parent.parent.evalResult.text : "未选择规则"
                                        color: HyDesignerPageTheme.textPrimary
                                        font.family: HyDesignerPageTheme.monoFont
                                        font.pixelSize: 11
                                        wrapMode: Text.WordWrap
                                    }
                                }
                            }

                            Text {
                                Layout.fillWidth: true
                                text: "确认与恢复：告警触发后需人工确认（acknowledge）；恢复条件由运行态按规则逆条件判定。消息模板支持 {value}/{threshold} 占位（生产实现）。"
                                color: HyDesignerPageTheme.textSecondary
                                font.family: HyDesignerPageTheme.bodyFont
                                font.pixelSize: 10
                                wrapMode: Text.WordWrap
                            }

                            RowLayout {
                                Layout.fillWidth: true
                                Layout.topMargin: HyDesignerPageTheme.spacingSm
                                Rectangle {
                                    implicitWidth: delText.implicitWidth + 20
                                    implicitHeight: 28
                                    radius: HyDesignerPageTheme.radiusSm
                                    color: HyDesignerPageTheme.bgLight
                                    border.color: HyDesignerPageTheme.dangerRed
                                    border.width: 1
                                    Text {
                                        id: delText
                                        anchors.centerIn: parent
                                        text: "删除规则"
                                        color: HyDesignerPageTheme.dangerRed
                                        font.family: HyDesignerPageTheme.bodyFont
                                        font.pixelSize: 12
                                    }
                                    MouseArea {
                                        anchors.fill: parent
                                        enabled: !!root.selectedRule()
                                        cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                                        onClicked: {
                                            const next = []
                                            for (let i = 0; i < root.rules.length; ++i)
                                                if (root.rules[i].id !== root.selectedId) next.push(root.rules[i])
                                            root.rules = next
                                            root.selectedId = next.length > 0 ? next[0].id : ""
                                        }
                                    }
                                }
                                Item { Layout.fillWidth: true }
                            }
                        }
                    }
                }
            }
        }
    }
}

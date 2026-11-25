pragma ComponentBehavior: Bound

// diagnostics 在线诊断（#1177 第一阶段：目的建设页面）
// 职责：通过 Runtime Backend 执行只读诊断、差异查看和受控操作（IA 基线任务）。
// 交互：Backend 连接状态 → 只读实时表（刷新）→ 选中 Tag 三轴详情 + 差异视图 →
//       受控操作区（只读禁用，附说明）。
import QtQuick
import QtQuick.Layouts
import "../components"

Rectangle {
    id: root
    color: HyDesignerPageTheme.bgLight

    // #1177 U4 边界：本页为只读诊断原型，示例数据不代表实时质量信号；
    // 真实连接态须由 Runtime Backend 驱动，未连接时绝不显示绿/红等质量着色。
    property bool connected: false
    property var tags: [
        { tag: "pressure", value: "1.72", quality: "good", freshness: "fresh", source: "mqtt", ts: "14:32:11.204" },
        { tag: "motor_status", value: "1", quality: "good", freshness: "fresh", source: "mqtt", ts: "14:32:11.204" },
        { tag: "tank_level", value: "0.45", quality: "uncertain", freshness: "stale", source: "mqtt", ts: "14:31:58.901" },
        { tag: "pump.speed", value: "—", quality: "bad", freshness: "never-observed", source: "—", ts: "—" }
    ]
    property string selectedTag: "pressure"
    property var baselineValues: ({ "pressure": "1.68", "tank_level": "0.46" })

    readonly property var qualityColor: ({
        "good": HyDesignerPageTheme.success,
        "uncertain": HyDesignerPageTheme.warning,
        "bad": HyDesignerPageTheme.dangerRed,
        "unknown": HyDesignerPageTheme.textSecondary
    })

    function selectedRow() {
        for (let i = 0; i < tags.length; ++i) if (tags[i].tag === selectedTag) return tags[i]
        return null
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
                    text: "diagnostics · 在线诊断"
                    color: HyDesignerPageTheme.textPrimary
                    font.family: HyDesignerPageTheme.headingFont
                    font.pixelSize: 18
                    font.bold: true
                }
                Text {
                    text: "通过 Runtime Backend 执行只读诊断、差异查看和受控操作；Designer 不直接控制现场设备。"
                    color: HyDesignerPageTheme.textSecondary
                    font.family: HyDesignerPageTheme.bodyFont
                    font.pixelSize: 12
                }
            }
            Rectangle {
                implicitWidth: connText.implicitWidth + 20
                implicitHeight: 24
                radius: HyDesignerPageTheme.radiusMd
                color: HyDesignerPageTheme.bgLight
                border.color: root.connected ? HyDesignerPageTheme.success : HyDesignerPageTheme.dangerRed
                border.width: 1
                RowLayout {
                    anchors.centerIn: parent
                    spacing: 6
                    Rectangle {
                        width: 8; height: 8; radius: 4
                        color: root.connected ? HyDesignerPageTheme.success : HyDesignerPageTheme.dangerRed
                    }
                    Text {
                        id: connText
                        text: root.connected ? "Backend 已连接" : "Backend 未连接"
                        color: HyDesignerPageTheme.textPrimary
                        font.family: HyDesignerPageTheme.bodyFont
                        font.pixelSize: 12
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: HyDesignerPageTheme.spacingMd

            // ── 左：实时只读表 ──────────────────────────────────────────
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

                    RowLayout {
                        Layout.fillWidth: true
                        Text {
                            Layout.fillWidth: true
                            text: "实时 Tag（只读）"
                            color: HyDesignerPageTheme.textPrimary
                            font.family: HyDesignerPageTheme.bodyFont
                            font.pixelSize: 13
                            font.bold: true
                        }
                        Rectangle {
                            implicitWidth: refreshText.implicitWidth + 20
                            implicitHeight: 26
                            radius: HyDesignerPageTheme.radiusSm
                            color: root.connected ? HyDesignerPageTheme.primaryBlue : HyDesignerPageTheme.borderLight
                            Text {
                                id: refreshText
                                anchors.centerIn: parent
                                text: "刷新"
                                color: HyDesignerPageTheme.onAccentText
                                font.family: HyDesignerPageTheme.bodyFont
                                font.pixelSize: 12
                            }
                            MouseArea {
                                anchors.fill: parent
                                enabled: root.connected
                                cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                                onClicked: {
                                    // 模拟刷新：stale 行恢复 fresh（演示差异视图的数据源）
                                    const next = root.tags.slice()
                                    for (let i = 0; i < next.length; ++i)
                                        if (next[i].freshness === "stale")
                                            next[i] = Object.assign({}, next[i], { freshness: "fresh", ts: "14:32:41.117" })
                                    root.tags = next
                                }
                            }
                        }
                    }

                    // 表头
                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 28
                        color: HyDesignerPageTheme.tableHeaderBg
                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 8
                            anchors.rightMargin: 8
                            spacing: 8
                            Text { Layout.preferredWidth: 110; text: "Tag"; color: HyDesignerPageTheme.textSecondary; font.family: HyDesignerPageTheme.bodyFont; font.pixelSize: 10 }
                            Text { Layout.preferredWidth: 80; text: "值"; color: HyDesignerPageTheme.textSecondary; font.family: HyDesignerPageTheme.bodyFont; font.pixelSize: 10 }
                            Text { Layout.preferredWidth: 80; text: "质量"; color: HyDesignerPageTheme.textSecondary; font.family: HyDesignerPageTheme.bodyFont; font.pixelSize: 10 }
                            Text { Layout.preferredWidth: 110; text: "新鲜度"; color: HyDesignerPageTheme.textSecondary; font.family: HyDesignerPageTheme.bodyFont; font.pixelSize: 10 }
                            Text { Layout.fillWidth: true; text: "来源时间"; color: HyDesignerPageTheme.textSecondary; font.family: HyDesignerPageTheme.bodyFont; font.pixelSize: 10 }
                        }
                    }

                    ListView {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        spacing: 2
                        model: root.tags
                        delegate: Rectangle {
                            required property var modelData
                            width: ListView.view.width
                            implicitHeight: 34
                            color: modelData.tag === root.selectedTag ? HyDesignerPageTheme.tableRowHover : HyDesignerPageTheme.bgLight
                            border.color: modelData.tag === root.selectedTag ? HyDesignerPageTheme.primaryBlue : HyDesignerPageTheme.borderLight
                            border.width: 1
                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 8
                                anchors.rightMargin: 8
                                spacing: 8
                                Text {
                                    Layout.preferredWidth: 110
                                    text: modelData.tag
                                    color: HyDesignerPageTheme.textPrimary
                                    font.family: HyDesignerPageTheme.monoFont
                                    font.pixelSize: 11
                                    elide: Text.ElideRight
                                }
                                Text {
                                    Layout.preferredWidth: 80
                                    text: modelData.value
                                    color: HyDesignerPageTheme.textPrimary
                                    font.family: HyDesignerPageTheme.monoFont
                                    font.pixelSize: 11
                                }
                                RowLayout {
                                    Layout.preferredWidth: 80
                                    spacing: 4
                                    Rectangle {
                                        width: 8; height: 8; radius: 4
                                        color: root.connected ? (root.qualityColor[modelData.quality] || HyDesignerPageTheme.textSecondary) : HyDesignerPageTheme.textSecondary
                                    }
                                    Text {
                                        text: modelData.quality
                                        color: HyDesignerPageTheme.textSecondary
                                        font.family: HyDesignerPageTheme.monoFont
                                        font.pixelSize: 10
                                    }
                                }
                                Text {
                                    Layout.preferredWidth: 110
                                    text: modelData.freshness
                                    color: modelData.freshness === "stale" ? HyDesignerPageTheme.warning : HyDesignerPageTheme.textSecondary
                                    font.family: HyDesignerPageTheme.monoFont
                                    font.pixelSize: 10
                                }
                                Text {
                                    Layout.fillWidth: true
                                    text: modelData.ts
                                    color: HyDesignerPageTheme.textSecondary
                                    font.family: HyDesignerPageTheme.monoFont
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
                        visible: !root.connected
                        Layout.fillWidth: true
                        text: "Backend 未连接：无实时数据。连接恢复后自动刷新；不显示陈旧值冒充实时。"
                        color: HyDesignerPageTheme.dangerRed
                        font.family: HyDesignerPageTheme.bodyFont
                        font.pixelSize: 11
                        wrapMode: Text.WordWrap
                    }
                }
            }

            // ── 右：详情 / 差异 / 受控操作 ──────────────────────────────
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

                    Text {
                        text: "诊断详情 · " + root.selectedTag
                        color: HyDesignerPageTheme.textPrimary
                        font.family: HyDesignerPageTheme.bodyFont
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
                                    color: HyDesignerPageTheme.textSecondary
                                    font.family: HyDesignerPageTheme.bodyFont
                                    font.pixelSize: 11
                                }
                                Text {
                                    Layout.fillWidth: true
                                    text: modelData.v
                                    color: HyDesignerPageTheme.textPrimary
                                    font.family: HyDesignerPageTheme.monoFont
                                    font.pixelSize: 11
                                    elide: Text.ElideRight
                                }
                            }
                        }
                    }

                    Text {
                        Layout.topMargin: HyDesignerPageTheme.spacingSm
                        text: "差异视图（当前 vs 基线修订）"
                        color: HyDesignerPageTheme.textPrimary
                        font.family: HyDesignerPageTheme.bodyFont
                        font.pixelSize: 12
                        font.bold: true
                    }
                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 44
                        radius: HyDesignerPageTheme.radiusSm
                        color: HyDesignerPageTheme.bgLight
                        border.color: HyDesignerPageTheme.borderLight
                        border.width: 1
                        Text {
                            anchors.fill: parent
                            anchors.margins: 8
                            text: {
                                const row = root.selectedRow()
                                const base = root.baselineValues[root.selectedTag]
                                if (!row) return "未选择 Tag"
                                if (base === undefined) return "基线中无此 Tag（新增点位）"
                                return "基线 " + base + " → 当前 " + row.value
                                       + (base !== row.value ? "（存在差异）" : "（一致）")
                            }
                            color: HyDesignerPageTheme.textPrimary
                            font.family: HyDesignerPageTheme.monoFont
                            font.pixelSize: 11
                            wrapMode: Text.WordWrap
                            verticalAlignment: Text.AlignVCenter
                        }
                    }

                    Text {
                        Layout.topMargin: HyDesignerPageTheme.spacingSm
                        text: "受控操作"
                        color: HyDesignerPageTheme.textPrimary
                        font.family: HyDesignerPageTheme.bodyFont
                        font.pixelSize: 12
                        font.bold: true
                    }
                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 56
                        radius: HyDesignerPageTheme.radiusSm
                        color: HyDesignerPageTheme.panelLight
                        border.color: HyDesignerPageTheme.borderLight
                        border.width: 1
                        Text {
                            anchors.fill: parent
                            anchors.margins: 8
                            text: "只读模式：诊断不提供写入口。受控写操作（如参数调整）需在获得明确授权的运行时入口执行，并留审计证据。"
                            color: HyDesignerPageTheme.textSecondary
                            font.family: HyDesignerPageTheme.bodyFont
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

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

/**
 * Tag Metadata Display — V0.1 Runtime 最小 tag 状态显示入口
 *
 * 显示 tag 的以下元数据：
 * - 名称 / 值
 * - 质量状态 (fresh/good, stale, bad, offline, unknown)
 * - 时间戳
 * - 数据源
 *
 * 入口：可通过 Runtime 调试面板或状态栏加载。
 * 关联：#428、#422、#410
 */
Item {
    id: root

    property var tagService: null
    property var dataBridge: null
    property string tagName: ""
    property int updateIntervalMs: 1000

    signal tagQualityChanged(string tagName, int quality, string description)

    onTagNameChanged: {
        updateDisplay()
    }

    Timer {
        interval: root.updateIntervalMs
        running: root.tagName.length > 0
        repeat: true
        onTriggered: updateDisplay()
    }

    function updateDisplay() {
        if (!root.dataBridge || root.tagName.length === 0) return

        var info = root.dataBridge.getTagInfo(root.tagName)
        if (Object.keys(info).length === 0) {
            nameLabel.text = root.tagName
            valueLabel.text = "—"
            qualityIndicator.color = "#808080"
            qualityLabel.text = "offline"
            timestampLabel.text = "—"
            sourceLabel.text = "—"
            return
        }

        nameLabel.text = info.name || root.tagName
        valueLabel.text = info.value !== undefined ? String(info.value) : "—"

        var qualityStr = info.qualityState || info.qualityString || ""
        var qualityCode = info.quality !== undefined ? Number(info.quality) : -1

        // Quality color coding
        if (qualityStr === "good" || qualityCode === 0) {
            qualityIndicator.color = "#00cc66"
            qualityLabel.text = "fresh"
        } else if (qualityStr === "stale" || qualityCode === 1) {
            qualityIndicator.color = "#ffaa00"
            qualityLabel.text = "stale"
        } else if (qualityStr === "bad" || qualityCode === 2) {
            qualityIndicator.color = "#ff3333"
            qualityLabel.text = "bad"
        } else if (qualityStr === "unknown" || qualityCode === 3) {
            qualityIndicator.color = "#808080"
            qualityLabel.text = "unknown"
        } else if (qualityStr === "offline" || qualityCode === 4 || qualityStr === "disconnected") {
            qualityIndicator.color = "#ff3333"
            qualityLabel.text = "offline"
        } else {
            qualityIndicator.color = "#808080"
            qualityLabel.text = qualityStr || "unknown"
        }

        timestampLabel.text = info.timestamp || info.lastUpdate || "—"
        sourceLabel.text = info.source || "—"
        sequenceLabel.text = info.sequence !== undefined ? String(info.sequence) : "—"
    }

    // ── UI ──

    ColumnLayout {
        anchors.fill: parent
        spacing: 2

        // Header: Tag name + value
        RowLayout {
            Layout.fillWidth: true
            spacing: 4

            Rectangle {
                id: qualityIndicator
                width: 10
                height: 10
                radius: 5
                color: "#808080"
            }

            Text {
                id: nameLabel
                font.bold: true
                font.pixelSize: 12
                color: "#e0e0e0"
                text: "—"
            }

            Item { Layout.fillWidth: true }

            Text {
                id: valueLabel
                font.pixelSize: 12
                color: "#ffffff"
                text: "—"
            }
        }

        // Metadata rows
        GridLayout {
            columns: 2
            columnSpacing: 8
            rowSpacing: 1

            Text { text: "Status:"; font.pixelSize: 10; color: "#808080" }
            Text {
                id: qualityLabel
                font.pixelSize: 10
                color: qualityIndicator.color
                text: "—"
            }

            Text { text: "Timestamp:"; font.pixelSize: 10; color: "#808080" }
            Text {
                id: timestampLabel
                font.pixelSize: 10
                color: "#c0c0c0"
                text: "—"
            }

            Text { text: "Source:"; font.pixelSize: 10; color: "#808080" }
            Text {
                id: sourceLabel
                font.pixelSize: 10
                color: "#c0c0c0"
                text: "—"
            }

            Text { text: "Sequence:"; font.pixelSize: 10; color: "#808080" }
            Text {
                id: sequenceLabel
                font.pixelSize: 10
                color: "#c0c0c0"
                text: "—"
            }
        }
    }
}

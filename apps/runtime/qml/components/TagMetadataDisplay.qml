import QtQuick
import QtQuick.Layouts

/**
 * Tag Metadata Display — V0.1 Runtime 最小 tag 状态显示入口
 *
 * 显示 tag 的以下元数据：
 * - 名称 / 值
 * - 质量状态 (fresh/good, stale, bad, offline, unknown)
 *   支持 quality 为字符串 ("good", "fresh", "stale", "bad") 或数字 (0-4)
 * - 时间戳 / 数据源 / 序列号
 *
 * 入口：可通过 Runtime 调试面板或状态栏加载。
 * 关联：#428、#422、#410
 */
import "../theme" as Theme
Item {
    property var tokens: Theme.HyDesignTokens
    id: root

    property var tagService: null
    property var dataBridge: null
    property string tagName: ""
    property int updateIntervalMs: 1000

    signal tagQualityChanged(string tagName, int quality, string description)

    onTagNameChanged: updateDisplay()

    Timer {
        interval: root.updateIntervalMs
        running: root.tagName.length > 0
        repeat: true
        onTriggered: updateDisplay()
    }

    /// Resolve quality state from dataBridge.getTagInfo().
    /// Handles qualityState string, qualityString string, and numeric quality (0-4).
    /// Returns { state: "fresh"|"stale"|"offline"|"unknown", label: "display text" }
    function resolveQuality(info) {
        var rawStr = (info.qualityState || info.qualityString || "").toString().toLowerCase().trim()
        var rawNum = info.quality !== undefined ? Number(info.quality) : NaN

        // Priority: string-based resolution
        if (rawStr === "good" || rawStr === "fresh") {
            return { state: "fresh", label: "fresh" }
        }
        if (rawStr === "stale") {
            return { state: "stale", label: "stale" }
        }
        if (rawStr === "bad") {
            return { state: "offline", label: "bad" }
        }
        if (rawStr === "offline" || rawStr === "disconnected") {
            return { state: "offline", label: "offline" }
        }
        if (rawStr === "unknown") {
            return { state: "unknown", label: "unknown" }
        }
        if (rawStr.length > 0) {
            // Unrecognised string — display it raw as unknown
            return { state: "unknown", label: rawStr }
        }

        // Fallback: numeric resolution (only when no string info)
        if (!isNaN(rawNum) && rawNum >= 0 && rawNum <= 4) {
            var code = Math.floor(rawNum)
            if (code === 0) return { state: "fresh", label: "fresh" }
            if (code === 1) return { state: "stale", label: "stale" }
            if (code === 2) return { state: "offline", label: "bad" }
            if (code === 3) return { state: "unknown", label: "unknown" }
            if (code === 4) return { state: "offline", label: "offline" }
        }

        // No usable quality info at all
        return { state: "unknown", label: "unknown" }
    }

    function updateDisplay() {
        if (!root.dataBridge || root.tagName.length === 0) return

        var info = root.dataBridge.getTagInfo(root.tagName)
        if (Object.keys(info).length === 0) {
            setOfflineDisplay()
            return
        }

        nameLabel.text = info.name || root.tagName
        valueLabel.text = info.value !== undefined ? String(info.value) : "—"

        var q = resolveQuality(info)
        if (q.state === "fresh") {
            qualityIndicator.color = tokens.pageSuccess
            qualityLabel.text = "fresh"
        } else if (q.state === "stale") {
            qualityIndicator.color = tokens.colorWarning
            qualityLabel.text = "stale"
        } else if (q.state === "offline") {
            qualityIndicator.color = tokens.pageDanger
            qualityLabel.text = q.label  // "bad" or "offline"
        } else {
            qualityIndicator.color = tokens.pageTextNeutral
            qualityLabel.text = q.label  // "unknown" or raw unrecognised string
        }

        timestampLabel.text = info.timestamp || info.lastUpdate || "—"
        sourceLabel.text = info.source || "—"
        sequenceLabel.text = info.sequence !== undefined ? String(info.sequence) : "—"
    }

    function setOfflineDisplay() {
        nameLabel.text = root.tagName
        valueLabel.text = "—"
        qualityIndicator.color = tokens.pageTextNeutral
        qualityLabel.text = "offline"
        timestampLabel.text = "—"
        sourceLabel.text = "—"
        sequenceLabel.text = "—"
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
                Layout.preferredWidth: 10
                Layout.preferredHeight: 10
                radius: 5
                color: tokens.pageTextNeutral
            }

            Text {
                id: nameLabel
                font.bold: true
                font.pixelSize: 12
                color: tokens.colorTextPrimary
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

            Text { text: "Status:"; font.pixelSize: 10; color: tokens.pageTextNeutral }
            Text {
                id: qualityLabel
                font.pixelSize: 10
                color: qualityIndicator.color
                text: "—"
            }

            Text { text: "Timestamp:"; font.pixelSize: 10; color: tokens.pageTextNeutral }
            Text {
                id: timestampLabel
                font.pixelSize: 10
                color: tokens.colorTextPrimary
                text: "—"
            }

            Text { text: "Source:"; font.pixelSize: 10; color: tokens.pageTextNeutral }
            Text {
                id: sourceLabel
                font.pixelSize: 10
                color: tokens.colorTextPrimary
                text: "—"
            }

            Text { text: "Sequence:"; font.pixelSize: 10; color: tokens.pageTextNeutral }
            Text {
                id: sequenceLabel
                font.pixelSize: 10
                color: tokens.colorTextPrimary
                text: "—"
            }
        }
    }
}

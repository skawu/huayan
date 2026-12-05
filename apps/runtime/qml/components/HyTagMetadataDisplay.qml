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

    /// Canonical 三轴解析（唯一事实源 = Tag.h 的 SampleQuality/Freshness/Connectivity）。
    /// 绝不按 legacy getTagInfo().quality 数字推断：该码 1=Stale，而 canonical
    /// SampleQuality=1 是 Uncertain，两者语义不同，混用会把坏/不确定样本显示错。
    /// 三轴分别表达；这里只推导「综合呈现态」用于颜色/文字，连接态另起一行显示。
    /// 语义优先级（不可互相代替）：
    ///   observation != observed / freshness=never-observed -> 从未观测（无有效值）
    ///   connectivity=disconnected|error 且从未观测        -> 离线（区别于从未观测）
    ///   connectivity=connected|connecting 且 freshness=stale -> 重连后尚未取得新样本
    ///   freshness=fresh  + sampleQuality=good             -> 新鲜·质量正常
    ///   freshness=fresh  + sampleQuality=bad              -> 新鲜·质量坏
    ///   freshness=fresh  + sampleQuality=uncertain/unknown-> 质量不确定
    ///   freshness=stale                                   -> 陈旧（历史值，非实时）
    function resolveState(info) {
        if (!info || Object.keys(info).length === 0) {
            return { key: "never-observed", label: "从未观测", color: tokens.pageTextMuted,
                     connectivity: "unknown", quality: "unknown", freshness: "never-observed",
                     hasValue: false, historical: false }
        }
        const conn = (info.connectivity || "unknown").toString().toLowerCase()
        const quality = (info.sampleQuality || "unknown").toString().toLowerCase()
        const freshness = (info.freshness || "never-observed").toString().toLowerCase()
        const observed = (info.observation || "") === "observed"
        const offline = conn === "disconnected" || conn === "error"
        const historical = freshness === "stale"
        const hasValue = observed && (freshness === "fresh" || freshness === "stale")

        let key, label, color
        if (freshness === "never-observed" || !observed) {
            key = offline ? "offline" : "never-observed"
            label = offline ? "离线 · 从未观测" : "从未观测"
            color = tokens.pageTextMuted
        } else if (offline) {
            key = "offline"
            label = "离线 · 保留最后值"
            color = tokens.pageDangerSoft
        } else if (historical && (conn === "connected" || conn === "connecting")) {
            key = "reconnect-pending"
            label = "重连中 · 等待新样本"
            color = tokens.colorWarning
        } else if (historical) {
            key = "stale"
            label = "陈旧 · 历史值"
            color = tokens.colorWarning
        } else if (quality === "good") {
            key = "fresh-good"
            label = "新鲜 · 质量正常"
            color = tokens.pageSuccess
        } else if (quality === "bad") {
            key = "fresh-bad"
            label = "新鲜 · 质量坏"
            color = tokens.pageDanger
        } else {
            key = "uncertain"
            label = "质量不确定"
            color = tokens.colorWarning
        }
        return { key: key, label: label, color: color, connectivity: conn,
                 quality: quality, freshness: freshness, hasValue: hasValue, historical: historical }
    }

    function formatValue(v) {
        if (v === undefined || v === null || v === "") return "—"
        const n = Number(v)
        if (!isNaN(n) && typeof v !== "boolean") {
            // 现场读数不需要 15 位浮点尾噪；最多 3 位小数，显著改善可读性。
            return String(Math.round(n * 1000) / 1000)
        }
        return String(v)
    }

    function updateDisplay() {
        if (!root.dataBridge || root.tagName.length === 0) return

        var info = root.dataBridge.getTagInfo(root.tagName)
        var s = resolveState(info)
        nameLabel.text = info && info.name ? info.name : root.tagName
        // 没有有效样本时显示 —，绝不把设计/静态值冒充现场读数。
        // 有最后已知值（stale/offline 保留值）时明确标注历史，不冒充实时。
        valueLabel.text = s.hasValue
            ? (formatValue(info.value) + (s.historical ? " · 历史" : ""))
            : "—"
        valueLabel.color = s.hasValue ? tokens.colorTextPrimary : tokens.pageTextMuted

        qualityIndicator.color = s.color
        qualityLabel.text = s.label
        qualityLabel.color = s.color
        // 三轴分列：连接 / 样本质量 / 新鲜度，不相互代替。
        connectivityLabel.text = s.connectivity
        sampleQualityLabel.text = s.quality
        freshnessLabel.text = s.freshness

        // 时间只显示可靠事实：sourceTimestamp 无效（mock/未采样）时回退 lastUpdate，
        // 都没有则 —，绝不展示 "Invalid Date" 冒充有效时间。
        var t = info ? info.lastUpdate : null
        if (!t) t = info ? info.timestamp : null
        if (!t && info && info.sourceTimestamp instanceof Date
                && !isNaN(info.sourceTimestamp.getTime())) {
            t = info.sourceTimestamp
        }
        timestampLabel.text = (t instanceof Date) ? (isNaN(t.getTime()) ? "—" : String(t))
            : (t ? String(t) : "—")
        sourceLabel.text = info && info.source ? info.source : "—"
        sequenceLabel.text = info && info.sequence !== undefined ? String(info.sequence) : "—"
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

            Text { text: "状态:"; font.pixelSize: 10; color: tokens.pageTextNeutral }
            Text {
                id: qualityLabel
                font.pixelSize: 10
                font.bold: true
                color: qualityIndicator.color
                text: "—"
            }

            Text { text: "连接:"; font.pixelSize: 10; color: tokens.pageTextNeutral }
            Text { id: connectivityLabel; font.pixelSize: 10; color: tokens.colorTextPrimary; text: "—" }

            Text { text: "样本质量:"; font.pixelSize: 10; color: tokens.pageTextNeutral }
            Text { id: sampleQualityLabel; font.pixelSize: 10; color: tokens.colorTextPrimary; text: "—" }

            Text { text: "新鲜度:"; font.pixelSize: 10; color: tokens.pageTextNeutral }
            Text { id: freshnessLabel; font.pixelSize: 10; color: tokens.colorTextPrimary; text: "—" }

            Text { text: "时间:"; font.pixelSize: 10; color: tokens.pageTextNeutral }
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

pragma ComponentBehavior: Bound

import QtQuick
import "../../theme"

Rectangle {
    id: root

    property string title: "指标"
    property string value: "--"
    property string unit: ""
    property string status: "normal"
    property string trend: "stable"
    property string iconName: ""
    property bool emphasis: false
    // ── 运行样本质量/新鲜度（系统态，非用户可绑定；由场景 applyTagState 写入）──
    // 与 HyGauge/HyTrend 同契约：tagQuality 0=Good 1=Bad 2=Uncertain；
    // tagFreshness: never-observed|fresh|stale。质量须诚实呈现，不得冒充实时 Good。
    property int tagQuality: 0
    property string tagFreshness: "never-observed"
    // Presentation evaluation outcome, independent of sample quality.
    property bool bindingEvaluationFailed: false
    // 连接轴（TagConnectivity 字符串），由 HyRuntimeScene 独立投影。
    // stale + connected = 重连后尚未取得新样本；offline = 断线。均不得显示 Fresh Good。
    property string tagConnectivity: "unknown"
    readonly property bool __offline: tagConnectivity === "disconnected" || tagConnectivity === "error"
    readonly property bool __reconnectPending:
        tagFreshness === "stale" && (tagConnectivity === "connected" || tagConnectivity === "connecting")
    property color toneColor: HyThemeTokens.colorAccent
    property color panelColor: HyThemeTokens.pageSurfaceRaised
    property color lineColor: HyThemeTokens.colorBorder
    property color textColor: HyThemeTokens.colorTextPrimary
    property color mutedTextColor: HyThemeTokens.colorTextSecondary
    property color valueColor: textColor

    readonly property color statusColor: {
        if (status === "alarm" || status === "danger")   return HyThemeTokens.colorDanger
        if (status === "warning") return HyThemeTokens.colorWarning
        if (status === "offline" || status === "disabled") return HyThemeTokens.colorTextSecondary
        return toneColor
    }

    readonly property string trendArrow: {
        if (trend === "up")    return "\u25B2"
        if (trend === "down")  return "\u25BC"
        return "\u25C6"
    }

    readonly property color trendColor: {
        if (trend === "up")    return HyThemeTokens.colorSuccess
        if (trend === "down")  return HyThemeTokens.colorDanger
        return mutedTextColor
    }

    // 样本质量诚实呈现：连接 / 新鲜度 / 质量三轴分别表达，互不替代。
    readonly property string __qualityLabel:
        bindingEvaluationFailed ? (tagQuality === 1 ? "绑定失败·BAD" : "绑定求值失败") :
        tagFreshness === "never-observed" ? (__offline ? "离线·无数据" : "从未观测") :
        __offline ? "离线·保留值" :
        __reconnectPending ? "重连待新样本" :
        tagFreshness === "stale" ? "陈旧·历史" :
        tagQuality === 0 ? "新鲜·Good" :
        tagQuality === 1 ? "新鲜·BAD" :
        tagQuality === 2 ? "Uncertain" : ""
    readonly property color __qualityColor:
        bindingEvaluationFailed ? HyThemeTokens.colorWarning :
        tagFreshness === "never-observed" ? HyThemeTokens.colorTextSecondary :
        __offline ? HyThemeTokens.colorDanger :
        __reconnectPending ? HyThemeTokens.colorWarning :
        tagFreshness === "stale" ? HyThemeTokens.colorWarning :
        tagQuality === 0 ? HyThemeTokens.colorSuccess :
        tagQuality === 1 ? HyThemeTokens.colorDanger :
        tagQuality === 2 ? HyThemeTokens.colorWarning :
        HyThemeTokens.colorSuccess

    // #3102: no observed sample is not a measured zero; stale/bad data
    // cannot justify a green NORMAL badge independently of its quality stamp.
    readonly property bool __hasObservedValue:
        !bindingEvaluationFailed && (tagFreshness === "fresh" || tagFreshness === "stale")
    // 数值只保留 3 位小数，消除 mock/现场 double 的 15 位尾噪；
    // 陈旧/离线保留值明确加「历史」，绝不当实时读数。
    function __formatReading(v) {
        const n = Number(v)
        if (isNaN(n) || v === "" || v === null || v === undefined) return String(v === null || v === undefined ? "—" : v)
        return String(Math.round(n * 1000) / 1000)
    }
    readonly property string __displayValue:
        !__hasObservedValue ? "—" :
        (tagFreshness === "stale" || __offline
            ? __formatReading(value) + " · 历史"
            : __formatReading(value))
    readonly property bool __statusVisible:
        !bindingEvaluationFailed && tagConnectivity === "connected" && tagFreshness === "fresh" && tagQuality === 0 && status.length > 0

    radius: 12
    color: panelColor
    border.width: 1
    border.color: lineColor

    Behavior on color { ColorAnimation { duration: 200 } }

    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        height: 3
        radius: 2
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: 0.0; color: root.statusColor }
            GradientStop { position: 0.6; color: root.toneColor }
            GradientStop { position: 1.0; color: Qt.rgba(0,0,0,0) }
        }
    }

    // 质量戳（系统态，与 HyGauge 同契约）：诚实呈现 Good/Bad/Stale/无数据。
    Rectangle {
        anchors.top: parent.top
        anchors.right: parent.right
        anchors.margins: 8
        width: qBadgeLabel.width + 14
        height: 16
        radius: 8
        color: root.__qualityColor
        opacity: 0.92
        visible: root.__qualityLabel.length > 0

        Text {
            id: qBadgeLabel
            anchors.centerIn: parent
            text: root.__qualityLabel
            font.pixelSize: 9
            font.bold: true
            font.family: "Noto Sans SC"
            color: "white"
        }
    }

    Rectangle {
        anchors.fill: parent
        anchors.margins: 1
        radius: 11
        color: "transparent"
        border.width: 1
        border.color: Qt.rgba(1, 1, 1, 0.04)
    }

    Column {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 6

        Row {
            spacing: 8

            Rectangle {
                width: 22
                height: 22
                radius: 6
                color: Qt.rgba(root.statusColor.r, root.statusColor.g, root.statusColor.b, 0.12)
                visible: root.iconName.length > 0

                Text {
                    anchors.centerIn: parent
                    text: root.iconName
                    color: root.statusColor
                    font.pixelSize: 12
                }
            }

            Text {
                text: root.title.toUpperCase()
                color: root.mutedTextColor
                font.pixelSize: 10
                font.family: "Noto Sans SC"
                font.letterSpacing: 1.4
                anchors.verticalCenter: parent.verticalCenter
            }
        }

        Row {
            spacing: 8

            Text {
                text: root.__displayValue
                color: root.valueColor
                font.pixelSize: root.emphasis ? 32 : 24
                font.bold: true
                font.family: "Noto Sans SC"
            }

            Text {
                text: root.unit
                color: root.toneColor
                font.pixelSize: 14
                font.family: "Noto Sans SC"
                anchors.baseline: parent.children[0].baseline
                anchors.baselineOffset: 4
            }
        }

        Row {
            spacing: 12

            Text {
                text: root.trendArrow
                color: root.trendColor
                font.pixelSize: 11
                visible: root.__statusVisible && root.trend.length > 0
            }

            Rectangle {
                height: 18
                width: statusLabel.width + 12
                radius: 4
                color: Qt.rgba(root.statusColor.r, root.statusColor.g, root.statusColor.b, 0.1)
                visible: root.__statusVisible

                Text {
                    id: statusLabel
                    anchors.centerIn: parent
                    text: root.status.toUpperCase()
                    color: root.statusColor
                    font.pixelSize: 9
                    font.bold: true
                    font.family: "Noto Sans SC"
                    font.letterSpacing: 0.8
                }
            }
        }
    }
}

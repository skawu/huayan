pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Huayan.DesignSystem 1.0

Item {
    id: root
    property string title: ""
    property string unitName: ""
    property url graphicSource
    property var readings: []
    property bool offlinePreview: false
    property var boundProperties: null
    property int tagQuality: 2
    property string tagFreshness: "never-observed"
    // Presentation evaluation outcome, independent of sample quality.
    property bool bindingEvaluationFailed: false
    property string tagConnectivity: "unknown"
    readonly property bool liveObserved: root.boundProperties !== null && root.boundProperties !== undefined && !root.offlinePreview && !root.bindingEvaluationFailed && root.tagFreshness === "fresh" && root.tagQuality === 0 && root.tagConnectivity === "connected"
    readonly property string observationText: {
        if (root.offlinePreview) return "离线只读 · 无观测"
        if (!root.boundProperties) return "设计态 · 未观测"
        if (Object.keys(root.boundProperties).length === 0) return "未配置绑定"
        if (root.bindingEvaluationFailed) return root.tagQuality === 1 ? "绑定失败 · BAD" : "绑定求值失败"
        if (root.tagConnectivity === "disconnected" || root.tagConnectivity === "error") return "连接中断"
        if (root.tagConnectivity !== "connected") return "连接待确认"
        if (root.tagFreshness === "never-observed") return "从未观测"
        if (root.tagFreshness !== "fresh") return "数据陈旧 · 等待新样本"
        if (root.tagQuality !== 0) return "数据质量异常"
        return "来源已连接 · 新鲜样本"
    }
    function valueText(propertyId, value, kind, unit, trueText, falseText) {
        if (!root.liveObserved || !root.boundProperties[propertyId])
            return "—"
        if (kind === "bool")
            return typeof value === "boolean" ? (value ? trueText : falseText) : "—"
        if (typeof value !== "number" || !isFinite(value))
            return "—"
        return String(value) + (unit ? " " + unit : "")
    }
    Rectangle {
        anchors.fill: parent
        radius: 8
        color: HyTokens.authoredColor("surfacePanel")
        border.width: 1
        border.color: HyTokens.authoredColor("borderSubtle")
    }
    RowLayout {
        anchors.fill: parent
        anchors.margins: 8
        spacing: 8
        Item {
            Layout.preferredWidth: Math.max(0, root.width * 0.40 - 8)
            Layout.fillHeight: true
            clip: true
            Image {
                id: graphic
                anchors.fill: parent
                source: root.graphicSource
                fillMode: Image.PreserveAspectFit
                mipmap: true
            }
            Text {
                anchors.centerIn: parent
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.Wrap
                visible: graphic.status === Image.Error
                text: "设备图形不可用"
                color: HyTokens.authoredColor("stateWarning")
                font.pixelSize: 11
            }
        }
        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 2
            Text {
                Layout.fillWidth: true
                text: root.title + (root.unitName ? " · " + root.unitName : "")
                elide: Text.ElideRight
                font.pixelSize: 13
                font.bold: true
                color: HyTokens.authoredColor("textPrimary")
            }
            Repeater {
                model: root.readings
                delegate: Text {
                    required property var modelData
                    Layout.fillWidth: true
                    text: modelData.label + "  " + modelData.text
                    font.pixelSize: 12
                    color: modelData.text === "—" ? HyTokens.authoredColor("textDisabled") : HyTokens.authoredColor("textPrimary")
                    elide: Text.ElideRight
                }
            }
            Text {
                Layout.fillWidth: true
                text: root.observationText
                elide: Text.ElideRight
                color: HyTokens.authoredColor("textSecondary")
                font.pixelSize: 10
            }
            Item { Layout.fillHeight: true }
        }
    }
}

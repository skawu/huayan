pragma ComponentBehavior: Bound
import QtQuick
import Huayan.DesignSystem 1.0
import "qrc:/apps/common/qml/components/status/HyStatusSemantics.js" as StatusSemantics

// 设计态预览：只展示**设计态示例状态**，实时状态由运行态经 tagManager 绑定。
Item {
    id: root
    property bool offlinePreview: false
    property string tagFreshness: ""
    property string tagConnectivity: ""
    property string assetId: ""
    property string title: "状态灯"
    property string label: ""
    // Design-time counterpart of the status-light component's showLabel.
    // Default true preserves the existing visual; a model-supplied false
    // must actually hide the label rather than throwing during projection.
    property bool showLabel: true
    property bool on: false
    property string status: "unknown"
    property var state: undefined

    readonly property bool compact: root.height > 0 && root.height < 120
    // Explicit state takes precedence over legacy design-only on/status.
    // An invalid explicit state is never substituted by example defaults.
    readonly property var presentation: root.offlinePreview
        ? { state: "offline", tone: "neutral", text: "无观测数据" }
        : root.tagFreshness === "stale" || root.tagFreshness === "never-observed"
            ? StatusSemantics.sample(undefined, root.tagFreshness, 2, root.tagConnectivity, false)
            : StatusSemantics.configured(root.state !== undefined ? root.state
              : StatusSemantics.normalized(root.status) === "normal" && !root.on
                ? "stopped" : root.status)
    readonly property bool shownOn: presentation.tone !== "neutral"
    readonly property string shownStatus: presentation.state
    readonly property color dotColor: presentation.tone === "good" ? HyTokens.authoredColor("stateGood")
        : presentation.tone === "warning" ? HyTokens.authoredColor("stateWarning")
        : presentation.tone === "critical" ? HyTokens.authoredColor("stateCritical") : HyTokens.authoredColor("textDisabled")
    readonly property string statusText: presentation.text

    Rectangle {
        anchors.fill: parent
        radius: 10
        color: HyTokens.authoredColor("surfacePanel")
        border.width: 1
        border.color: root.offlinePreview ? HyTokens.authoredColor("borderSubtle")
                     : root.shownStatus === "alarm" ? HyTokens.authoredColor("stateCritical")
                     : (root.shownStatus === "warning" ? HyTokens.authoredColor("stateWarning") : HyTokens.authoredColor("borderSubtle"))

        Row {
            anchors.fill: parent
            anchors.margins: root.height <= 48 ? 4 : root.compact ? 8 : 12
            spacing: root.compact ? 8 : 12

            Rectangle {
                width: root.compact ? 14 : 20
                height: width
                radius: width / 2
                color: root.dotColor
                anchors.verticalCenter: parent.verticalCenter
            }

            Column {
                width: parent.width - (root.compact ? 22 : 32)
                anchors.verticalCenter: parent.verticalCenter
                spacing: 2
                Text {
                    visible: root.showLabel
                    text: (root.label && root.label.length > 0) ? root.label : root.title
                    color: HyTokens.authoredColor("textPrimary")
                    font.pixelSize: root.compact ? 11 : 13
                    font.bold: true
                    elide: Text.ElideRight
                    width: parent.width
                }
                Text {
                    objectName: "statusLightStateText"
                    text: root.statusText
                    color: root.dotColor
                    font.pixelSize: root.compact ? 10 : 12
                }
                Text {
                    visible: !root.compact
                    text: root.offlinePreview ? "离线只读 · 未连接实时数据" : "设计态示例 · 未连接实时数据"
                    color: HyTokens.authoredColor("textSecondary")
                    font.pixelSize: 10
                }
            }
        }
    }
}

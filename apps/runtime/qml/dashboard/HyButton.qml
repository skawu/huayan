pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls

/*!
    \qmltype HyButton
    \brief Industrial control button for real-time tag interaction.

    Features:
    - Momentary or toggle/latching mode
    - Color-coded states (Start=green, Stop=red, etc.)
    - Visual feedback on press/release
    - Emits tag command on activation
    - Quality-aware disabled state
*/

import "../theme" as Theme
Item {
    property var tokens: Theme.HyDesignTokens
    id: root

    // ── Public Properties ──────────────────────────────────────

    /// Button label text
    property string text: "Button"

    /// Button style: "start", "stop", "primary", "secondary"
    property string buttonStyle: "primary"

    /// Momentary (auto-release) or toggle (latching)
    property bool isMomentary: true

    /// Current toggle state (for toggle mode)
    property bool toggled: false

    /// Tag path for the control command (area/device/tag)
    property string tagPath: ""

    /// Area segment for MQTT action topic
    property string actionArea: ""

    /// Device segment for MQTT action topic
    property string actionDevice: ""

    /// Tag segment for MQTT action topic
    property string actionTag: ""

    /// Action type: "toggle", "ramp", "pulse", "setpoint"
    property string actionType: "toggle"

    /// Value to publish when activated
    property double commandValue: 1.0

    /// Value to publish when deactivated (momentary release)
    property double releaseValue: 0.0

    /// For ramp: target value
    property double rampTarget: 0.0

    /// For ramp: duration in seconds
    property double rampDuration: 5.0

    /// For pulse: duration in milliseconds
    property int pulseDurationMs: 500

    /// Tag quality: 0=Good, 1=Bad, 2=Uncertain
    property int tagQuality: 0

    /// Busy/processing indicator
    property bool busy: false

    /// Disabled state
    property bool disabled: false

    /// Reference to the ActionExecutor context property
    property var actionExecutor: null

    // #1177 阶段②诚实合规：控制动作真实可执行性。原型未接入真实动作执行器
    // （actionExecutor 为 null 或未配置 area/tag），点击仅模拟/打日志、不下发真实命令——
    // 必须醒目标注（琥珀边框 + "模拟执行" 角标 + Tooltip），不冒充真实控制。
    readonly property bool __actionLive:
        actionExecutor !== null && actionArea.length > 0 && actionTag.length > 0
    readonly property string actionStateLabel:
        __actionLive ? "实时控制" : "模拟执行"

    implicitWidth: 100
    implicitHeight: 40

    // ── Signals ────────────────────────────────────────────────

    /// Emitted when button is pressed/activated
    signal activated(double value)

    /// Emitted when button is released/deactivated
    signal deactivated(double value)

    /// Emitted when an action completes via ActionExecutor
    signal actionCompleted(string actionId, bool success, string message)

    /// Emitted when an action fails via ActionExecutor
    signal actionFailed(string actionId, string errorMessage)

    // ── Helper: Execute action via ActionExecutor ──────────────

    /// Execute an action through ActionExecutor and optionally connect result callbacks
    function execAction(type, value, callback) {
        if (!root.actionExecutor) return ""

        var area = root.actionArea.length > 0 ? root.actionArea : "default"
        var device = root.actionDevice.length > 0 ? root.actionDevice : "default"

        var actionId
        if (type === "ramp" || type === "pulse") {
            actionId = root.actionExecutor.executeActionEx(
                type, area, device, root.actionTag,
                value, root.rampTarget, root.rampDuration, root.pulseDurationMs, "dashboard")
        } else {
            actionId = root.actionExecutor.executeAction(
                type, area, device, root.actionTag, value, "dashboard")
        }

        if (actionId && actionId.length > 0 && callback) {
            // Connect to actionCompleted/actionFailed for the callback
            // 先声明后赋值：`completedConn` 的函数体引用了 `failedConn`，若在同一条
            // `var ... = function` 链中声明晚于引用点，qmllint 会报 `var-used-before-declaration`
            // （D121-b=A）。提前声明不改语义：两个回调都在下方 connect 之前完成赋值。
            var completedConn
            var failedConn
            completedConn = function(aid, ok, msg) {
                if (aid === actionId) {
                    root.actionCompleted.disconnect(completedConn)
                    root.actionFailed.disconnect(failedConn)
                    root.busy = false
                    callback(aid, ok, msg)
                }
            }
            failedConn = function(aid, err) {
                if (aid === actionId) {
                    root.actionCompleted.disconnect(completedConn)
                    root.actionFailed.disconnect(failedConn)
                    root.busy = false
                    root.actionFailed(aid, err)
                    if (callback) callback(aid, false, err)
                }
            }
            root.actionCompleted.connect(completedConn)
            root.actionFailed.connect(failedConn)
            root.busy = true
        }

        return actionId || ""
    }

    // ── State colors ───────────────────────────────────────────
    readonly property color __baseColor:
        disabled ? tokens.pageTextNeutral :
        buttonStyle === "start" ? tokens.colorSuccess :
        buttonStyle === "stop"  ? tokens.pageDanger :
        buttonStyle === "primary" ? tokens.pageAccentStrong :
        tokens.colorBorder

    readonly property color __hoverColor:
        disabled ? tokens.pageTextNeutral :
        buttonStyle === "start" ? tokens.colorSuccess :
        buttonStyle === "stop"  ? tokens.colorDanger :
        buttonStyle === "primary" ? tokens.chartSeries1 :
        tokens.pageTextDim

    readonly property color __pressedColor:
        disabled ? tokens.pageTextNeutral :
        buttonStyle === "start" ? tokens.colorSuccess :
        buttonStyle === "stop"  ? tokens.pageDanger :
        buttonStyle === "primary" ? tokens.pageAccentStrong :
        tokens.pageSurfaceRaised

    // ── Visual ─────────────────────────────────────────────────
    Rectangle {
        anchors.fill: parent
        radius: 6
        color: mouseArea.pressed ? __pressedColor :
               mouseArea.containsMouse ? __hoverColor :
               toggled && !isMomentary ? __pressedColor :
               __baseColor
        border.width: disabled || tagQuality === 1 || !root.__actionLive ? 2 : 1
        border.color: !root.__actionLive ? tokens.pageWarningAmber :
                      tagQuality === 1 ? tokens.pageDanger :
                      tagQuality === 2 ? tokens.pageWarningAmber :
                      tokens.pageTextMutedAlt

        Behavior on color {
            ColorAnimation { duration: 100 }
        }

        // Content row
        Row {
            anchors.centerIn: parent
            spacing: 6

            // Busy indicator
            BusyIndicator {
                width: 16
                height: 16
                running: root.busy
                visible: root.busy
                anchors.verticalCenter: parent.verticalCenter
            }

            // Label
            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: root.text
                font.pixelSize: 12
                font.bold: true
                color: disabled ? tokens.colorTextSecondary : "white"
            }
        }

        // Quality indicator dot
        Rectangle {
            anchors.top: parent.top
            anchors.right: parent.right
            anchors.margins: 4
            width: 6
            height: 6
            radius: 3
            visible: tagQuality !== 0
            color: tagQuality === 1 ? tokens.pageDanger :
                   tagQuality === 2 ? tokens.pageWarningAmber : "transparent"
        }

        // 受控动作诚实标注：未接入真实动作执行器时显 "模拟执行"（琥珀、醒目），不冒充真实控制。
        Text {
            anchors.bottom: parent.bottom
            anchors.left: parent.left
            anchors.margins: 4
            text: root.actionStateLabel
            visible: !root.__actionLive
            font.pixelSize: 8
            font.bold: true
            color: tokens.pageWarningAmber
        }

        MouseArea {
            id: mouseArea
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: disabled || tagQuality === 1 ? Qt.ArrowCursor : Qt.PointingHandCursor
            enabled: !disabled && tagQuality !== 1
            // 诚实 Tooltip：未接入真实设备时明确告知点击不会下发真实命令。
            ToolTip.visible: mouseArea.containsMouse
            ToolTip.text: root.__actionLive
                ? "实时控制命令（已接入动作执行器）"
                : "未接入真实设备：模拟执行，点击不会下发真实命令"

            onPressed: {
                // Use ActionExecutor if available and configured
                var useExecutor = root.actionExecutor !== null
                                 && root.actionArea.length > 0
                                 && root.actionTag.length > 0

                if (useExecutor && !root.isMomentary) {
                    // Toggle: use toggled state
                    root.toggled = !root.toggled
                    var toggleValue = root.toggled ? root.commandValue : root.releaseValue
                    execAction("toggle", toggleValue, function(aid, ok, msg) {
                        if (!ok) root.toggled = !root.toggled // revert on failure
                    })
                } else if (useExecutor) {
                    // Momentary: execute on press
                    var aid = execAction(root.actionType, root.commandValue)
                    root.activated(root.commandValue)
                } else if (root.isMomentary) {
                    root.activated(root.commandValue)
                } else {
                    root.toggled = !root.toggled
                    if (root.toggled) {
                        root.activated(root.commandValue)
                    } else {
                        root.deactivated(root.releaseValue)
                    }
                }
            }

            onReleased: {
                if (!(root.actionExecutor !== null
                      && root.actionArea.length > 0
                      && root.actionTag.length > 0)
                    && root.isMomentary) {
                    root.deactivated(root.releaseValue)
                }
            }
        }
    }
}

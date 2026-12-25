pragma ComponentBehavior: Bound

import QtQuick
import "qrc:/apps/common/qml/components/status/HyStatusSemantics.js" as StatusSemantics

/*!
    \qmltype HyPump
    \inqmlmodule Huayan.Components
    \brief SVG-rendered centrifugal pump with state coloring, rotating impeller, and data overlay.

    Displays a centrifugal pump P&ID symbol with inlet/outlet pipe connections,
    an animated rotating impeller, and real-time data labels for flow rate,
    discharge pressure, and RPM.

    Properties identical to the original Rectangle-based version per the
    SVG-migration contract — only the visual rendering has changed.
*/
Item {
    id: root

    // ── Public API (unchanged from original) ──

    /*! Pump output flow rate in m³/h. Displayed on the component. */
    property real flowRate: 0.0

    /*! Discharge pressure in MPa. Displayed on the component. */
    property real dischargePressure: 0.0

    /*! When false, hides the four corner readings so an embedding card can render
        the same values once. Runtime keeps the default true. */
    property bool showReadings: true

    /*! Rotational speed in RPM. Drives impeller animation speed. */
    property real rpm: 0.0

    /*! Valve opening 0.0–1.0 (displayed as percentage 0–100). */
    property real valveOpening: 100.0

    /*! When \c true the impeller rotates; when \c false it remains static. */
    property var isRunning: false

    /*! When \c true shows an additional alarm indicator. */
    property var hasAlarm: false

    /*! Operational state.
        \value 0 Normal  (green)
        \value 1 Offline (gray)
        \value 2 Alarm   (red)
        \value 3 Warning (orange)
    */
    property var currentState: 0

    /*! Runtime theme supplied by HyRuntimeScene. When absent the component
        keeps the light DesignSystem palette used by the Designer preview. */
    property var theme: null

    /*! Runtime binding context filled by HyRuntimeScene from bindingModels.sourceRef.
        null = Designer component preview (show configured properties).
        {} = real Runtime widget with no declared measurement binding (show no data).
        nonempty map = only listed properties have live measurements. */
    property var boundProperties: null

    // Runtime sample state, conservatively projected by HyRuntimeScene from
    // all bindingModels.sourceRef values. Design-time defaults do not become
    // a live running/normal claim until fresh Good evidence arrives.
    property int tagQuality: 2
    property string tagFreshness: "never-observed"
    // Presentation evaluation outcome, independent of sample quality.
    property bool bindingEvaluationFailed: false
    // 连接轴（TagConnectivity 字符串），由 HyRuntimeScene 独立投影。
    property string tagConnectivity: "unknown"
    readonly property bool __offline: tagConnectivity === "disconnected" || tagConnectivity === "error"
    readonly property bool __reconnectPending:
        tagFreshness === "stale" && (tagConnectivity === "connected" || tagConnectivity === "connecting")

    implicitWidth: 120
    implicitHeight: 120

    readonly property bool __hasLiveQuality:
        !bindingEvaluationFailed && tagFreshness === "fresh" && tagQuality === 0 && tagConnectivity === "connected"
    readonly property var equipmentPresentation: StatusSemantics.deviceSample("pump", undefined,
        __isBound("hasAlarm") ? hasAlarm : undefined,
        __isBound("isRunning") ? isRunning : undefined,
        __isBound("currentState") ? currentState : undefined,
        tagFreshness, tagQuality, tagConnectivity, bindingEvaluationFailed)
    readonly property string statusText: equipmentPresentation.text
    readonly property int __effectiveCurrentState:
        equipmentPresentation.state === "alarm" ? 2 : equipmentPresentation.state === "warning" ? 3
        : equipmentPresentation.state === "normal" ? 0 : 1
    readonly property bool __effectiveIsRunning: __hasLiveQuality && __isBound("isRunning") && isRunning === true
    // Retain an observed alarm as a historical indication when the source
    // is no longer live; only a current observation may animate it.
    readonly property bool __observedAlarm:
        tagFreshness !== "never-observed" && hasAlarm === true && (!__hasBindings || __isBound("hasAlarm"))
    readonly property bool __effectiveHasAlarm: __hasLiveQuality && __observedAlarm
    readonly property string __qualityLabel:
        bindingEvaluationFailed ? (tagQuality === 1 ? "绑定失败·BAD" : "绑定求值失败") :
        tagFreshness === "never-observed" ? (__offline ? "离线·无数据" : "从未观测") :
        __offline ? (tagQuality === 1 ? "离线·BAD保留值" : "离线·保留值") :
        __reconnectPending ? "重连待新样本" :
        tagConnectivity === "connecting" ? (tagQuality === 1 ? "连接中·BAD" : "连接中·保留值") :
        tagConnectivity !== "connected" ? (tagQuality === 1 ? "连接未知·BAD" : "连接未知·保留值") :
        tagFreshness !== "fresh" ? (tagQuality === 1 ? "陈旧·BAD" : "陈旧·历史") :
        tagQuality === 0 ? "新鲜·Good" :
        tagQuality === 1 ? "新鲜·BAD" : "Uncertain"
    readonly property color __qualityColor:
        bindingEvaluationFailed ? themeColor("themeWarning", "#FFA500") :
        tagFreshness === "never-observed" ? themeColor("themeMuted", "#9E9E9E") :
        __offline ? themeColor("themeDanger", "#B71C1C") :
        __reconnectPending ? themeColor("themeWarning", "#FFA500") :
        tagConnectivity !== "connected" || tagFreshness !== "fresh" ? themeColor("themeWarning", "#FFA500") :
        tagQuality === 0 ? themeColor("themeSuccess", "#1B5E20") :
        tagQuality === 1 ? themeColor("themeDanger", "#B71C1C") :
        themeColor("themeWarning", "#E65100")

    // Presence of a Runtime context is distinct from having any bindings.
    // A completely unbound Runtime pump must not turn default 0/100% into readings.
    readonly property bool __hasBindings:
        boundProperties !== null && boundProperties !== undefined

    // ── State colour palette (per SVG-migration spec) ──
    readonly property var __colors: [
        "#00FF7F",  // 0 normal
        "#808080",  // 1 offline
        "#FF0000",  // 2 alarm
        "#FFA500"   // 3 warning
    ]

    readonly property var __bgColors: [
        "#E6F7E6",  // 0 normal
        "#F5F5F5",  // 1 offline
        "#FFEBEE",  // 2 alarm
        "#FFF8E1"   // 3 warning
    ]

    readonly property var __textColors: [
        "#1B5E20",  // 0 normal
        "#616161",  // 1 offline
        "#B71C1C",  // 2 alarm
        "#E65100"   // 3 warning
    ]

    function themeColor(name, fallback) {
        if (!theme) return fallback
        const value = theme[name]
        return (value === undefined || value === null) ? fallback : value
    }

    /*! Resolve state color for the conservatively observed state. */
    function stateColor() {
        if (theme) {
            return root.__effectiveCurrentState === 0 ? themeColor("themeSuccess", "#24D18B")
                 : root.__effectiveCurrentState === 1 ? themeColor("themeMuted", "#78909C")
                 : root.__effectiveCurrentState === 2 ? themeColor("themeDanger", "#F44336")
                 : themeColor("themeWarning", "#FF9F43");
        }
        return root.__colors[root.__effectiveCurrentState] || "#808080";
    }

    /*! Resolve background tint for the conservatively observed state. */
    function stateBgColor() {
        if (theme) {
            return root.__effectiveCurrentState === 2 ? "#3A1E24"
                 : root.__effectiveCurrentState === 3 ? "#3A2E18"
                 : themeColor("themeSurfaceRaised", "#1B2838");
        }
        return root.__bgColors[root.__effectiveCurrentState] || "#F5F5F5";
    }

    /*! Resolve text / label color for the conservatively observed state. */
    function stateTextColor() {
        if (theme) {
            return root.__effectiveCurrentState === 0 ? themeColor("themeText", "#E6F0FB")
                 : root.__effectiveCurrentState === 1 ? themeColor("themeMuted", "#78909C")
                 : root.__effectiveCurrentState === 2 ? themeColor("themeDanger", "#F44336")
                 : themeColor("themeWarning", "#FF9F43");
        }
        return root.__textColors[root.__effectiveCurrentState] || "#616161";
    }

    function __isBound(name) {
        return !!(root.boundProperties && root.boundProperties[name])
    }

    /*!
        Design preview (no real bindings) keeps configured values visible.
        Runtime bindings never promote a configured default into a measurement:
        unbound -> dash, never-observed -> dash, stale/Bad -> historical value
        with an explicit suffix, fresh Good -> the observed value.
    */
    function __valueText(name, observedText) {
        if (root.bindingEvaluationFailed) return "—"
        if (!root.__hasBindings)
            return observedText
        if (!root.__isBound(name) || root.tagFreshness === "never-observed")
            return "—"
        // Connection and quality are independent; never present a retained
        // value as live simply because its last sample was fresh and Good.
        let text = observedText
        if (root.__offline) text += " · 离线历史"
        else if (root.tagConnectivity === "connecting") text += " · 连接中"
        else if (root.tagConnectivity !== "connected") text += " · 连接未知"
        else if (root.tagFreshness !== "fresh") text += " · 陈旧"
        if (root.tagQuality === 1) text += " BAD"
        else if (root.tagQuality !== 0) text += " ?"
        return text
    }

    function __valueColor(name) {
        if (!root.__hasBindings)
            return root.stateTextColor()
        if (!root.__isBound(name) || root.tagFreshness === "never-observed")
            return themeColor("themeMuted", "#9E9E9E")
        if (root.tagFreshness === "stale")
            return themeColor("themeWarning", "#FFA500")
        if (root.tagQuality === 1)
            return themeColor("themeDanger", "#B71C1C")
        if (root.tagQuality === 2)
            return themeColor("themeWarning", "#E65100")
        return root.stateTextColor()
    }

    /*! Clamp \p v to [0, 1] and return a 0–100 percentage string. */
    function formatValveOpening(v) {
        return Math.min(100, Math.max(0, v * 100)).toFixed(0) + "%";
    }

    // ════════════════════════════════════════════════════════════════
    // Impeller rotation animation
    // ════════════════════════════════════════════════════════════════

    // Starts at 0 (default for real type).  The animation provides the value
    // when running; when stopped it stays at its last position (or 0 initially).
    property real __impellerAngle

    SequentialAnimation on __impellerAngle {
        running: root.__effectiveIsRunning
        loops: Animation.Infinite
        NumberAnimation {
            from: 0
            to: 360
            // Faster RPM → shorter duration (clamped between 500ms and 3000ms)
            duration: Math.max(500, 3000 - root.rpm * 2)
            easing.type: Easing.Linear
        }
    }

    // ── Canvas helper: portable rounded-rect path ──
    // Defined as a function property; call via  root.roundRect(ctx, x, y, w, h, r)
    readonly property var roundRect: function(ctx, x, y, w, h, r) {
        var rad = Math.min(r, w / 2, h / 2);
        ctx.beginPath();
        ctx.moveTo(x + rad, y);
        ctx.lineTo(x + w - rad, y);
        ctx.quadraticCurveTo(x + w, y, x + w, y + rad);
        ctx.lineTo(x + w, y + h - rad);
        ctx.quadraticCurveTo(x + w, y + h, x + w - rad, y + h);
        ctx.lineTo(x + rad, y + h);
        ctx.quadraticCurveTo(x, y + h, x, y + h - rad);
        ctx.lineTo(x, y + rad);
        ctx.quadraticCurveTo(x, y, x + rad, y);
        ctx.closePath();
    }

    // ════════════════════════════════════════════════════════════════
    // Layer 1 – State-coloured background border
    // ════════════════════════════════════════════════════════════════

    Rectangle {
        anchors.fill: parent
        radius: 60
        color: root.stateBgColor()
        border.width: 2
        border.color: root.stateColor()
    }

    // ════════════════════════════════════════════════════════════════
    // Layer 2 – SVG pump graphic (body + pipes, static)
    // ════════════════════════════════════════════════════════════════

    Item {
        id: pumpGroup
        anchors.centerIn: parent
        width: 96
        height: 86

        Canvas {
            id: bodyCanvas
            anchors.fill: parent
            antialiasing: true

            onPaint: {
                var ctx = getContext("2d");
                ctx.reset();

                var cx = 48;      // horizontal centre of pump body
                var cy = 44;      // vertical centre of pump body
                var roundRect = root.roundRect;

                // ── Inlet pipe (left side) ──
                roundRect(ctx, 0, 39, 18, 10, 2);
                ctx.fillStyle = "#B0BEC5";
                ctx.fill();
                ctx.strokeStyle = "#78909C";
                ctx.lineWidth = 1.5;
                ctx.stroke();

                // ── Outlet pipe (top side) ──
                roundRect(ctx, 42, 0, 12, 22, 2);
                ctx.fillStyle = "#B0BEC5";
                ctx.fill();
                ctx.strokeStyle = "#78909C";
                ctx.lineWidth = 1.5;
                ctx.stroke();

                // ── Pump body casing (rounded rectangle) ──
                roundRect(ctx, 16, 20, 64, 48, 10);
                ctx.fillStyle = "#CFD8DC";
                ctx.fill();
                ctx.strokeStyle = "#78909C";
                ctx.lineWidth = 2;
                ctx.stroke();

                // ── Pump cavity — inner circle where the impeller lives ──
                ctx.beginPath();
                ctx.arc(cx, cy, 20, 0, Math.PI * 2);
                ctx.fillStyle = "#ECEFF1";
                ctx.fill();
                ctx.strokeStyle = "#90A4AE";
                ctx.lineWidth = 1;
                ctx.stroke();

                // ── Pump mounting feet ──
                roundRect(ctx, 34, 68, 12, 5, 2);
                ctx.fillStyle = "#90A4AE";
                ctx.fill();
                roundRect(ctx, 50, 68, 12, 5, 2);
                ctx.fillStyle = "#90A4AE";
                ctx.fill();

                // ── Pipe flanges ──
                roundRect(ctx, -1, 37, 4, 14, 1);
                ctx.fillStyle = "#78909C";
                ctx.fill();
                roundRect(ctx, 40, -1, 16, 4, 1);
                ctx.fillStyle = "#78909C";
                ctx.fill();

                // ── Flow direction arrow — inlet (left to right) ──
                ctx.beginPath();
                ctx.moveTo(10, 44);
                ctx.lineTo(14, 44);
                ctx.strokeStyle = "#546E7A";
                ctx.lineWidth = 1.5;
                ctx.stroke();

                ctx.beginPath();
                ctx.moveTo(14, 41);
                ctx.lineTo(17, 44);
                ctx.lineTo(14, 47);
                ctx.closePath();
                ctx.fillStyle = "#546E7A";
                ctx.fill();

                // ── Flow direction arrow — outlet (bottom to top) ──
                ctx.beginPath();
                ctx.moveTo(48, 10);
                ctx.lineTo(48, 14);
                ctx.strokeStyle = "#546E7A";
                ctx.lineWidth = 1.5;
                ctx.stroke();

                ctx.beginPath();
                ctx.moveTo(45, 14);
                ctx.lineTo(48, 17);
                ctx.lineTo(51, 14);
                ctx.closePath();
                ctx.fillStyle = "#546E7A";
                ctx.fill();
            }
        }

        // ════════════════════════════════════════════════════════════
        // Layer 3 – Rotating impeller (centred in pump cavity)
        // ════════════════════════════════════════════════════════════

        Item {
            id: impellerContainer
            x: 28   // (48 centre) - (20 outer r) = 28
            y: 24   // (44 centre) - (20 outer r) = 24
            width: 40
            height: 40

            transform: Rotation {
                origin.x: 20
                origin.y: 20
                angle: root.__impellerAngle
            }

            Canvas {
                id: impellerCanvas
                anchors.fill: parent
                antialiasing: true

                onPaint: {
                    var ctx = getContext("2d");
                    ctx.reset();

                    var cx = 20;
                    var cy = 20;

                    // Outer impeller ring
                    ctx.beginPath();
                    ctx.arc(cx, cy, 18, 0, Math.PI * 2);
                    ctx.fillStyle = "#B0BEC5";
                    ctx.fill();
                    ctx.strokeStyle = "#78909C";
                    ctx.lineWidth = 1.5;
                    ctx.stroke();

                    // 6 curved centrifugal blades
                    ctx.strokeStyle = "#37474F";
                    ctx.lineWidth = 2.5;
                    ctx.lineCap = "round";

                    for (var i = 0; i < 6; i++) {
                        var a = i * Math.PI / 3;           // blade angle
                        var aOff = a + 0.35;               // curve offset angle
                        var startR = 5;
                        var endR = 17;

                        var sx = cx + Math.cos(a) * startR;
                        var sy = cy + Math.sin(a) * startR;
                        var ex = cx + Math.cos(aOff) * endR;
                        var ey = cy + Math.sin(aOff) * endR;
                        var mx = cx + Math.cos(a + 0.17) * 12;
                        var my = cy + Math.sin(a + 0.17) * 12;

                        ctx.beginPath();
                        ctx.moveTo(sx, sy);
                        ctx.quadraticCurveTo(mx, my, ex, ey);
                        ctx.stroke();
                    }

                    // Hub — outer ring
                    ctx.beginPath();
                    ctx.arc(cx, cy, 6, 0, Math.PI * 2);
                    ctx.fillStyle = "#546E7A";
                    ctx.fill();

                    // Hub — centre dot
                    ctx.beginPath();
                    ctx.arc(cx, cy, 3, 0, Math.PI * 2);
                    ctx.fillStyle = "#78909C";
                    ctx.fill();
                }
            }
        }
    }

    // ════════════════════════════════════════════════════════════════
    // Layer 4 – Data overlay labels
    // ════════════════════════════════════════════════════════════════

    // Flow rate — top-right corner
    Text {
        id: flowLabel
        objectName: "pumpFlowValue"
        visible: root.showReadings
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.rightMargin: 4
        anchors.topMargin: 4
        width: parent.width - 8
        horizontalAlignment: Text.AlignRight
        elide: Text.ElideLeft
        text: root.__valueText("flowRate", root.flowRate.toFixed(1) + " m³/h")
        font.pixelSize: 10
        font.bold: true
        font.family: "Consolas"
        color: root.__valueColor("flowRate")
    }

    // Discharge pressure — below flow rate
    Text {
        id: pressureLabel
        objectName: "pumpPressureValue"
        visible: root.showReadings
        anchors.right: parent.right
        anchors.top: flowLabel.bottom
        anchors.rightMargin: 4
        anchors.topMargin: 1
        width: parent.width - 8
        horizontalAlignment: Text.AlignRight
        elide: Text.ElideLeft
        text: root.__valueText("dischargePressure",
                               root.dischargePressure.toFixed(1) + " MPa")
        font.pixelSize: 9
        font.family: "Consolas"
        color: root.__valueColor("dischargePressure")
    }

    // Valve opening — below pump group
    Text {
        id: valveLabel
        objectName: "pumpValveValue"
        visible: root.showReadings
        anchors.bottom: pumpGroup.bottom
        anchors.bottomMargin: -14
        anchors.horizontalCenter: parent.horizontalCenter
        width: parent.width - 8
        horizontalAlignment: Text.AlignHCenter
        elide: Text.ElideRight
        text: root.__valueText("valveOpening",
                               root.formatValveOpening(root.valveOpening))
        font.pixelSize: 9
        font.family: "Consolas"
        color: root.__valueColor("valveOpening")
    }

    // RPM — right side of pump
    Text {
        id: rpmLabel
        objectName: "pumpRpmValue"
        visible: root.showReadings
        anchors.right: parent.right
        anchors.verticalCenter: pumpGroup.verticalCenter
        anchors.rightMargin: 4
        width: parent.width - 8
        horizontalAlignment: Text.AlignRight
        elide: Text.ElideLeft
        text: root.__valueText("rpm", root.rpm.toFixed(0) + " RPM")
        font.pixelSize: 9
        font.family: "Consolas"
        color: root.__valueColor("rpm")
    }

    // ════════════════════════════════════════════════════════════════
    // Layer 5 – Alarm indicator (pulsing when hasAlarm is true)
    // ════════════════════════════════════════════════════════════════

    Rectangle {
        id: alarmIndicator
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.leftMargin: 6
        anchors.topMargin: 6
        width: 10
        height: 10
        radius: 5
        color: "#FF1744"
        visible: root.__observedAlarm

        SequentialAnimation on opacity {
            running: root.__effectiveHasAlarm
            loops: Animation.Infinite
            NumberAnimation { from: 1.0; to: 0.3; duration: 500; easing.type: Easing.InOutQuad }
            NumberAnimation { from: 0.3; to: 1.0; duration: 500; easing.type: Easing.InOutQuad }
        }
    }

    // ════════════════════════════════════════════════════════════════
    // Layer 6 – Label + state indicator dot
    // ════════════════════════════════════════════════════════════════

    // Pump label
    Text {
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 4
        anchors.horizontalCenter: parent.horizontalCenter
        objectName: "pumpOperationalStatus"
        text: root.statusText
        font.pixelSize: 11
        font.bold: true
        color: root.stateTextColor()
    }

    // State indicator dot
    Rectangle {
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 18
        anchors.horizontalCenter: parent.horizontalCenter
        width: 8
        height: 8
        radius: 4
        color: root.stateColor()
        border.width: 1
        border.color: root.themeColor("themeSurfaceDeep", "#FFFFFF")
    }

    Text {
        objectName: "pumpQualityBadge"
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.leftMargin: 20
        anchors.topMargin: 5
        text: root.__qualityLabel
        color: root.__qualityColor
        font.pixelSize: 8
        font.bold: true
    }
}

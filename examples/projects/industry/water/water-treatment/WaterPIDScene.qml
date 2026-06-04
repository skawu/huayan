/*!
    \qmltype WaterPIDScene
    \brief Main P&ID process flow scene for water treatment plant.

    Hybrid approach: QML Items for equipment symbols (scene-graph batched)
    + Canvas 2D for pipe drawing and flow animation.

    Equipment positions (left-to-right flow):
      Row 1 (y=120): Intake(x=60), Coarse Screen(x=280), Fine Screen(x=470), Grit Chamber(x=660)
      Row 2 (y=540): Primary Clarifier(x=160), AAO Biochemical(x=480), Secondary Clarifier(x=780)
      Row 3 (y=860): Disinfection(x=280), Effluent(x=660)

    Runtime data injected via runtimeDataBridge for tag binding.
*/

import QtQuick 2.15

Item {
    id: root
    width: 1920
    height: 1080

    /* ----- Exposed properties for external binding ----- */
    property var runtimeDataBridge: null
    property real sceneWidth: 1920
    property real sceneHeight: 1080
    property bool flowRunning: true

    /* ----- Background gradient ----- */
    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            orientation: Gradient.Vertical
            GradientStop { position: 0.0; color: "#073042" }
            GradientStop { position: 1.0; color: "#032c40" }
        }
    }

    /* ----- Top bar ----- */
    Rectangle {
        id: topBar
        y: 0
        width: parent.width
        height: 40
        color: "#1a073042"

        Row {
            anchors.left: parent.left
            anchors.leftMargin: 20
            anchors.verticalCenter: parent.verticalCenter
            spacing: 8

            Text {
                text: "华严 Huayan"
                font.pixelSize: 16
                font.bold: true
                color: "#ffffff"
            }
        }

        Text {
            id: datetimeText
            anchors.right: parent.right
            anchors.rightMargin: 20
            anchors.verticalCenter: parent.verticalCenter
            font.pixelSize: 13
            color: "#ffffff"
        }

        Timer {
            interval: 1000
            running: true
            repeat: true
            onTriggered: {
                var now = new Date()
                var year = now.getFullYear()
                var month = ("0" + (now.getMonth() + 1)).slice(-2)
                var day = ("0" + now.getDate()).slice(-2)
                var hours = ("0" + now.getHours()).slice(-2)
                var minutes = ("0" + now.getMinutes()).slice(-2)
                var seconds = ("0" + now.getSeconds()).slice(-2)
                datetimeText.text = year + "-" + month + "-" + day + "  " + hours + ":" + minutes + ":" + seconds
            }
        }
    }

    /* ----- Content area (below top bar) ----- */
    Item {
        y: 40
        width: parent.width
        height: 1040

        /* ============================================================
           Equipment placeholders (Row 1)
           ============================================================ */

        // 1. Intake (进水)
        IntakeSymbol {
            symX: 60; symY: 120
            symW: 140; symH: 100
            objectName: "equipment_intake"
        }

        // 2. Coarse Screen (粗格栅)
        CoarseScreenSymbol {
            symX: 280; symY: 120
            symW: 130; symH: 100
            objectName: "equipment_coarseScreen"
        }

        // 3. Fine Screen (细格栅)
        FineScreenSymbol {
            symX: 470; symY: 120
            symW: 130; symH: 100
            objectName: "equipment_fineScreen"
        }

        // 4. Grit Chamber (沉砂池)
        GritChamberSymbol {
            symX: 660; symY: 120
            symW: 150; symH: 100
            objectName: "equipment_gritChamber"
        }

        /* ============================================================
           Equipment placeholders (Row 2)
           ============================================================ */

        // 5. Primary Clarifier (初沉池)
        PrimaryClarifierSymbol {
            x: 160; symX: 160; y: 540; symY: 540
            symW: 160; symH: 140
            objectName: "equipment_primaryClarifier"
        }

        // 6. AAO Biochemical (AAO生化池)
        AAOSymbol {
            x: 480; symX: 480; y: 540; symY: 540
            symW: 240; symH: 140
            objectName: "equipment_aaoBiochemical"
        }

        // 7. Secondary Clarifier (二沉池)
        SecondaryClarifierSymbol {
            x: 780; symX: 780; y: 540; symY: 540
            symW: 160; symH: 140
            objectName: "equipment_secondaryClarifier"
        }

        /* ============================================================
           Equipment placeholders (Row 3)
           ============================================================ */

        // 8. Disinfection (消毒池)
        DisinfectionSymbol {
            symX: 280; symY: 860
            symW: 140; symH: 110
            uvActive: true
            objectName: "equipment_disinfection"
        }

        // 9. Effluent (出水)
        EffluentSymbol {
            symX: 660; symY: 860
            symW: 140; symH: 100
            qualityPass: true
            objectName: "equipment_effluent"
        }

        /* ============================================================
           Canvas overlay for pipes and flow animation
           ============================================================ */
        Canvas {
            id: pipeCanvas
            anchors.fill: parent
            antialiasing: true
            renderStrategy: Canvas.Cooperative

            onPaint: {
                var ctx = getContext("2d")
                var R = 30  // arcTo corner radius

                ctx.strokeStyle = "#3ee8ff"
                ctx.fillStyle = "#3ee8ff"
                ctx.lineWidth = 4
                ctx.lineCap = "round"
                ctx.lineJoin = "round"

                // --- Arrow helper ---
                var ARROW_W = 6, ARROW_H = 8
                function arrow(cx, xx, yy, angle) {
                    cx.save()
                    cx.translate(xx, yy)
                    cx.rotate(angle)
                    cx.beginPath()
                    cx.moveTo(0, 0)
                    cx.lineTo(-ARROW_W / 2, -ARROW_H)
                    cx.lineTo(ARROW_W / 2, -ARROW_H)
                    cx.closePath()
                    cx.fill()
                    cx.restore()
                }

                // --- Horizontal same-row segments ---
                // [x1, y1, x2, y2]
                var hSegs = [
                    [200, 170, 280, 170], // 1. Intake→CoarseScreen
                    [410, 170, 470, 170], // 2. CoarseScreen→FineScreen
                    [600, 170, 660, 170], // 3. FineScreen→GritChamber
                    [320, 610, 480, 610], // 5. PrimaryClarifier→AAO
                    [720, 610, 780, 610], // 6. AAO→SecondaryClarifier
                    [420, 915, 660, 915]  // 8. Disinfection→Effluent
                ]

                for (var i = 0; i < hSegs.length; i++) {
                    var s = hSegs[i]
                    ctx.beginPath()
                    ctx.moveTo(s[0], s[1])
                    ctx.lineTo(s[2], s[3])
                    ctx.stroke()

                    var dx = s[2] - s[0], dy = s[3] - s[1]
                    var a = Math.atan2(dy, dx)
                    arrow(ctx, s[0] + dx * 0.3, s[1] + dy * 0.3, a)
                    arrow(ctx, s[0] + dx * 0.7, s[1] + dy * 0.7, a)
                }

                // --- Path 4: GritChamber(810,170) → PrimaryClarifier(160,610) ---
                //     right → down → left, two rounded corners
                ctx.beginPath()
                ctx.moveTo(810, 170)
                ctx.lineTo(860 - R, 170)                 // approach corner 1
                ctx.arcTo(860, 170, 860, 170 + R, R)     // turn right→down
                ctx.lineTo(860, 610 - R)                  // approach corner 2
                ctx.arcTo(860, 610, 860 - R, 610, R)     // turn down→left
                ctx.lineTo(160, 610)                      // to PrimaryClarifier
                ctx.stroke()

                // Arrows at ~30% and ~70% of total path
                // total segments: right(20)+arc(47)+down(380)+arc(47)+left(670) ≈ 1164px
                // arrow1 ~30% → 349px → in vertical segment at y≈170+(329/440)*440≈499
                arrow(ctx, 860, 490, Math.PI / 2)         // pointing down
                // arrow2 ~70% → 815px → in left segment at x≈860-(368/670)*670≈492
                arrow(ctx, 490, 610, Math.PI)             // pointing left

                // --- Path 7: SecondaryClarifier(940,610) → Disinfection(280,915) ---
                //     down → left, one rounded corner
                ctx.beginPath()
                ctx.moveTo(940, 610)
                ctx.lineTo(940, 915 - R)                  // approach corner
                ctx.arcTo(940, 915, 940 - R, 915, R)     // turn down→left
                ctx.lineTo(280, 915)                      // to Disinfection
                ctx.stroke()

                // arrow1 ~30% → in vertical segment
                arrow(ctx, 940, 720, Math.PI / 2)         // pointing down
                // arrow2 ~70% → in left segment
                arrow(ctx, 600, 915, Math.PI)             // pointing left
            }
        }

        /* ============================================================
           Flow animation overlay (animated particles along pipe paths)
           ============================================================ */
        Canvas {
            id: flowCanvas
            anchors.fill: parent
            antialiasing: true
            renderStrategy: Canvas.Cooperative
            visible: root.flowRunning

            // Path definitions matching pipeCanvas pipe segments
            property var flowPaths: [
                [{x1:200,y1:170,x2:280,y2:170}],                     // 0: Intake→CoarseScreen
                [{x1:410,y1:170,x2:470,y2:170}],                     // 1: CoarseScreen→FineScreen
                [{x1:600,y1:170,x2:660,y2:170}],                     // 2: FineScreen→GritChamber
                [{x1:320,y1:610,x2:480,y2:610}],                     // 3: PrimaryClarifier→AAO
                [{x1:720,y1:610,x2:780,y2:610}],                     // 4: AAO→SecondaryClarifier
                [{x1:420,y1:915,x2:660,y2:915}],                     // 5: Disinfection→Effluent
                // 6: GritChamber→PrimaryClarifier (L-path, y=170→y=610→x=160)
                [{x1:810,y1:170,x2:860,y2:170},
                 {x1:860,y1:170,x2:860,y2:610},
                 {x1:860,y1:610,x2:160,y2:610}],
                // 7: SecondaryClarifier→Disinfection (L-path, y=610→y=915→x=280)
                [{x1:940,y1:610,x2:940,y2:915},
                 {x1:940,y1:915,x2:280,y2:915}]
            ]

            property var flowParticles: {
                var p = []
                // Speeds tuned per path so all paths appear visually balanced
                var speeds = [0.004, 0.004, 0.004, 0.004, 0.004, 0.004,
                              0.0015, 0.002]  // L-paths slower due to longer distance
                for (var path = 0; path < 8; path++) {
                    for (var i = 0; i < 3; i++)
                        p.push({ path: path, t: i / 3, speed: speeds[path] * (0.8 + Math.random() * 0.4) })
                }
                return p
            }

            function _segLen(x1, y1, x2, y2) {
                var dx = x2 - x1, dy = y2 - y1
                return Math.sqrt(dx * dx + dy * dy)
            }

            function getPos(segs, t) {
                var total = 0
                for (var i = 0; i < segs.length; i++)
                    total += _segLen(segs[i].x1, segs[i].y1, segs[i].x2, segs[i].y2)
                var target = t * total, acc = 0
                for (i = 0; i < segs.length; i++) {
                    var s = segs[i], sl = _segLen(s.x1, s.y1, s.x2, s.y2)
                    if (acc + sl >= target) {
                        var lt = (target - acc) / sl
                        return { x: s.x1 + (s.x2 - s.x1) * lt, y: s.y1 + (s.y2 - s.y1) * lt }
                    }
                    acc += sl
                }
                var last = segs[segs.length - 1]
                return { x: last.x2, y: last.y2 }
            }

            onPaint: {
                var ctx = getContext("2d")
                ctx.clearRect(0, 0, width, height)
                for (var i = 0; i < flowParticles.length; i++) {
                    var pt = flowParticles[i]
                    var pos = getPos(flowPaths[pt.path], pt.t)
                    // Soft glow
                    ctx.beginPath(); ctx.arc(pos.x, pos.y, 6, 0, Math.PI * 2)
                    ctx.fillStyle = "#0d3ee8ff"; ctx.fill()
                    // Particle core
                    ctx.beginPath(); ctx.arc(pos.x, pos.y, 3, 0, Math.PI * 2)
                    ctx.fillStyle = "#3ee8ff"; ctx.fill()
                    // Bright highlight
                    ctx.beginPath(); ctx.arc(pos.x, pos.y, 1.2, 0, Math.PI * 2)
                    ctx.fillStyle = "#c0ffff"; ctx.fill()
                }
            }
        }

        /* ============================================================
           Data labels (above each equipment symbol)
           ============================================================ */

        // Row 1 labels (y = symY - 30)
        Text { id: lblIntake;     x: 80;  y: 90;  font.pixelSize: 11; font.weight: Font.Medium; color: "#3ee8ff"; style: Text.Outline; styleColor: "#80000000" }
        Text { id: lblCoarse;     x: 300; y: 90;  font.pixelSize: 11; font.weight: Font.Medium; color: "#3ee8ff"; style: Text.Outline; styleColor: "#80000000" }
        Text { id: lblFine;       x: 490; y: 90;  font.pixelSize: 11; font.weight: Font.Medium; color: "#3ee8ff"; style: Text.Outline; styleColor: "#80000000" }
        Text { id: lblGrit;       x: 680; y: 90;  font.pixelSize: 11; font.weight: Font.Medium; color: "#3ee8ff"; style: Text.Outline; styleColor: "#80000000" }

        // Row 2 labels
        Text { id: lblPrimary;    x: 180; y: 510; font.pixelSize: 11; font.weight: Font.Medium; color: "#3ee8ff"; style: Text.Outline; styleColor: "#80000000" }
        Text { id: lblAAO;        x: 500; y: 510; font.pixelSize: 11; font.weight: Font.Medium; color: "#3ee8ff"; style: Text.Outline; styleColor: "#80000000" }
        Text { id: lblSecondary;  x: 800; y: 510; font.pixelSize: 11; font.weight: Font.Medium; color: "#3ee8ff"; style: Text.Outline; styleColor: "#80000000" }

        // Row 3 labels
        Text { id: lblDisinfect;  x: 300; y: 830; font.pixelSize: 11; font.weight: Font.Medium; color: "#3ee8ff"; style: Text.Outline; styleColor: "#80000000" }
        Text { id: lblEffluent;   x: 680; y: 830; font.pixelSize: 11; font.weight: Font.Medium; color: "#3ee8ff"; style: Text.Outline; styleColor: "#80000000" }

        /* ============================================================
           Data refresh timer (updates labels every 1s)
           ============================================================ */
        Timer {
            id: dataTimer
            interval: 1000
            running: true
            repeat: true

            property var g: function(name) {
                return root.runtimeDataBridge ? (root.runtimeDataBridge.getTagValue(name) || "---") : "---"
            }

            onTriggered: {
                var g = dataTimer.g

                // --- Equipment labels ---
                lblIntake.text    = "取水泵站: " + g("raw_water_flow") + " m³/h"
                lblCoarse.text    = "粗格栅: " + g("coarse_screen_status")
                lblFine.text      = "细格栅: " + g("fine_screen_status")
                lblGrit.text      = "沉砂池: " + g("grit_removal_rate") + " %"
                lblPrimary.text   = "初沉池: " + g("primary_sludge_flow") + " m³/h"
                lblAAO.text       = "AAO生化池: " + g("aao_do_aerobic") + " mg/L"
                lblSecondary.text = "二沉池: " + g("secondary_effluent_turbidity") + " NTU"
                lblDisinfect.text = "消毒池: " + g("chlorine_residual") + " mg/L"
                lblEffluent.text  = "出水口: " + g("effluent_flow") + " m³/h"
            }
        }

        /* ============================================================
           Flow animation timer (updates particle positions ~25fps)
           ============================================================ */
        Timer {
            id: flowTimer
            interval: 40
            running: root.flowRunning
            repeat: true
            onTriggered: {
                for (var i = 0; i < flowCanvas.flowParticles.length; i++) {
                    var p = flowCanvas.flowParticles[i]
                    p.t += p.speed
                    if (p.t > 1.0) p.t -= 1.0
                    if (p.t < 0.0) p.t += 1.0
                }
                flowCanvas.requestPaint()
            }
        }
    }
}

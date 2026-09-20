pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../../../../designer/qml/prototype"
import "../../../../apps/common/qml/components/process"
import "../../../../apps/common/qml/components/equipment"

import "../../theme" as Theme
Rectangle {
    property var tokens: Theme.HyDesignTokens {}
    id: root

    Layout.fillWidth: true
    Layout.fillHeight: true
    color: tokens.pageSurfaceDeep
    border.width: 1
    border.color: tokens.colorBorderSoft

    Item {
        anchors.fill: parent
        anchors.margins: 16

        Text {
            x: 20; y: 10
            text: "运输系统实时总览"
            color: HyPrototypeTheme.ink
            font.pixelSize: 24
            font.bold: true
            font.family: HyPrototypeTheme.headingFont
        }
        Text {
            x: 20; y: 44
            text: "皮带 / 转载点 / 水泵房 / 煤仓 / 视频联动"
            color: HyPrototypeTheme.muted
            font.pixelSize: 13
            font.family: HyPrototypeTheme.bodyFont
        }

        // KPI band
        HyRuntimeKpiBand {
            x: 0; y: 70
            width: parent.width
            height: 100
        }

        // ═══════════════════════════════════════════════════════════
        // LEFT — Tank farm (raw material storage)
        // ═══════════════════════════════════════════════════════════

        HyTank {
            id: tankTK101
            x: 25; y: 210
            level: 72.0
            capacity: 5000.0
            temperature: 28.0
            pressure: 0.3
            tankType: 0
            currentState: 0
        }
        Text {
            x: 25; y: 190
            text: "TK-101 原料罐"
            color: HyPrototypeTheme.ink
            font.pixelSize: 11; font.bold: true
        }

        HyTank {
            id: tankTK102
            x: 140; y: 210
            level: 45.0
            capacity: 3000.0
            temperature: 32.0
            pressure: 0.2
            tankType: 1
            currentState: 0
        }
        Text {
            x: 140; y: 190
            text: "TK-102 缓冲罐"
            color: HyPrototypeTheme.ink
            font.pixelSize: 11; font.bold: true
        }

        // ═══════════════════════════════════════════════════════════
        // UPPER BELT — Conveyor 1 with inline valves
        // ═══════════════════════════════════════════════════════════

        // Conveyor 1
        HyBelt {
            x: 310; y: 240
            width: 520; height: 80
            isRunning: true
            speed: 2.35
            load: 1250.6
        }
        Text {
            x: 330; y: 220
            text: "1#皮带机  运行"
            color: HyPrototypeTheme.ink
            font.pixelSize: 14; font.bold: true
        }

        // Valve FV-101 — after C1, before TP1
        HyValve {
            x: 850; y: 230
            opening: 85.0
            currentState: 0
            isSealed: true
        }
        Text {
            x: 850; y: 210
            text: "FV-101 进料阀"
            color: HyPrototypeTheme.ink
            font.pixelSize: 11; font.bold: true
        }

        // Transfer points (upper)
        HyTransferPointItem { x: 720; y: 230; title: "转载点1"; status: "运行"; fill: HyPrototypeTheme.success }

        // ═══════════════════════════════════════════════════════════
        // MIDDLE BELT — Conveyor 2 with valves
        // ═══════════════════════════════════════════════════════════

        // Conveyor 2
        HyBelt {
            x: 260; y: 410
            width: 560; height: 80
            isRunning: true
            speed: 2.30
            load: 1140.2
        }
        Text {
            x: 280; y: 390
            text: "2#皮带机  运行"
            color: HyPrototypeTheme.ink
            font.pixelSize: 14; font.bold: true
        }

        // Valve FV-102 — along C2, before TP2
        HyValve {
            x: 840; y: 400
            opening: 60.0
            currentState: 0
            isSealed: true
        }
        Text {
            x: 840; y: 380
            text: "FV-102 调节阀"
            color: HyPrototypeTheme.ink
            font.pixelSize: 11; font.bold: true
        }

        HyTransferPointItem { x: 900; y: 395; title: "转载点2"; status: "故障"; fill: HyPrototypeTheme.warning }

        // ═══════════════════════════════════════════════════════════
        // LOWER BELT — Conveyor 3 with stop valve
        // ═══════════════════════════════════════════════════════════

        // Conveyor 3
        HyBelt {
            x: 130; y: 590
            width: 550; height: 80
            isRunning: false
            speed: 0.0
            load: 0.0
            currentState: 2
        }
        Text {
            x: 150; y: 570
            text: "3#皮带机  停止"
            color: HyPrototypeTheme.danger
            font.pixelSize: 14; font.bold: true
        }

        // Valve FV-103 — shut-off valve, alarm state
        HyValve {
            x: 370; y: 580
            opening: 0.0
            currentState: 2
            isSealed: false
            hasAlarm: true
        }
        Text {
            x: 370; y: 560
            text: "FV-103 切断阀"
            color: HyPrototypeTheme.danger
            font.pixelSize: 11; font.bold: true
        }

        // Valve FV-104 — open valve along C3
        HyValve {
            x: 560; y: 580
            opening: 100.0
            currentState: 0
            isSealed: true
        }
        Text {
            x: 560; y: 560
            text: "FV-104 出料阀"
            color: HyPrototypeTheme.ink
            font.pixelSize: 11; font.bold: true
        }

        HyTransferPointItem { x: 735; y: 580; title: "转载点3"; status: "运行"; fill: HyPrototypeTheme.success }

        // ═══════════════════════════════════════════════════════════
        // RIGHT — Silo storage
        // ═══════════════════════════════════════════════════════════

        // Silo 1 (existing)
        IndustrialSiloUnit {
            x: 1000; y: 520
            title: "煤仓"
            valueText: "3.25 m"
            levelRatio: 0.65
            state: "normal"
        }

        // Silo 2 — buffer silo
        IndustrialSiloUnit {
            x: 1200; y: 240
            title: "缓冲仓"
            valueText: "1.85 m"
            levelRatio: 0.37
            state: "normal"
        }

        // ═══════════════════════════════════════════════════════════
        // BOTTOM — Pump station
        // ═══════════════════════════════════════════════════════════

        // Pump 1 (existing) — feed water pump
        HyPump {
            x: 70; y: 730
            isRunning: true
            flowRate: 1250.6
            dischargePressure: 0.42
            rpm: 1480
            currentState: 0
        }

        // Pump 2 — drain pump (stopped)
        HyPump {
            x: 240; y: 730
            isRunning: false
            flowRate: 0.0
            dischargePressure: 0.0
            rpm: 0
            currentState: 1
        }

        // Pump 3 — circulation pump
        HyPump {
            x: 410; y: 730
            isRunning: true
            flowRate: 850.3
            dischargePressure: 0.35
            rpm: 2950
            currentState: 0
        }

        // Control strip
        HyControlStrip { x: 570; y: 780 }
    }
}

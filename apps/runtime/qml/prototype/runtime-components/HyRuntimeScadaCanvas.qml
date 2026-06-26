pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../../../../designer/qml/prototype"
import "../../../../apps/common/qml/components/process"
import "../../../../apps/common/qml/components/equipment"

Rectangle {
    id: root

    Layout.fillWidth: true
    Layout.fillHeight: true
    color: "#08131f"
    border.width: 1
    border.color: "#17334b"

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

        // Conveyor 1
        HyBelt {
            x: 120; y: 240
            width: 520; height: 80
            isRunning: true
            speed: 2.35
            load: 1250.6
        }
        Text {
            x: 140; y: 220
            text: "1#皮带机  运行"
            color: HyPrototypeTheme.ink
            font.pixelSize: 14; font.bold: true
        }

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

        // Transfer points
        HyTransferPointItem { x: 720; y: 230; title: "转载点1"; status: "运行"; fill: HyPrototypeTheme.success }
        HyTransferPointItem { x: 900; y: 395; title: "转载点2"; status: "故障"; fill: HyPrototypeTheme.warning }
        HyTransferPointItem { x: 735; y: 580; title: "转载点3"; status: "运行"; fill: HyPrototypeTheme.success }

        // Silo
        IndustrialSiloUnit {
            x: 1010; y: 520
            title: "煤仓"
            valueText: "3.25 m"
            levelRatio: 0.65
            state: "normal"
        }

        // Pump
        HyPump {
            x: 70; y: 730
            isRunning: true
            flowRate: 1250.6
            dischargePressure: 0.42
            rpm: 1480
            currentState: 0
        }

        // Control strip
        HyControlStrip { x: 570; y: 780 }
    }
}

pragma ComponentBehavior: Bound

import QtQuick
import "../qml/components/common" as CommonComponents
import "../qml/components/process" as ProcessComponents

Item {
    id: root

    property var theme

    readonly property var headerStatuses: [
        { title: "Line", value: "A-01", tone: root.theme.themeAccent },
        { title: "Route", value: "Silo A", tone: root.theme.themeSuccess },
        { title: "Alert", value: "01", tone: root.theme.themeWarning }
    ]
    readonly property var metricCards: [
        { x: 36, y: 134, w: 246, h: 126, title: "Feed Rate", value: "1280", unit: "t/h", tone: root.theme.themeAccent },
        { x: 296, y: 134, w: 246, h: 126, title: "Crusher Load", value: "76", unit: "%", tone: root.theme.themeWarning },
        { x: 556, y: 134, w: 246, h: 126, title: "Storage Level", value: "64.2", unit: "%", tone: root.theme.themeSuccess },
        { x: 816, y: 134, w: 246, h: 126, title: "Mainline Speed", value: "4.8", unit: "m/s", tone: root.theme.themeAccent }
    ]
    readonly property var summaryCards: [
        { title: "Dispatch Route", value: "Mainline -> Silo A", tone: root.theme.themeAccent },
        { title: "Crusher Health", value: "Nominal", tone: root.theme.themeSuccess },
        { title: "Transfer Chute", value: "Inspection", tone: root.theme.themeWarning }
    ]
    readonly property var alarmEvents: [
        { line: "18:26  CV-02 drive current stable at 91 A", tone: root.theme.themeAccent },
        { line: "18:28  Crusher feed moisture trending high", tone: root.theme.themeWarning },
        { line: "18:31  Route B diverted for maintenance hold", tone: root.theme.themeDanger },
        { line: "18:33  Silo A ready for reclaim dispatch", tone: root.theme.themeSuccess }
    ]
    readonly property var processSectionMarkers: [
        { x: 30, label: "01  SOURCE YARD" },
        { x: 314, label: "02  CRUSHING AND MAIN CONVEYING" },
        { x: 824, label: "03  TRANSFER AND STORAGE ROUTING" }
    ]
    readonly property var processAnnotations: [
        { x: 82, y: 132, title: "BIN-01", note: "Source bunker / reclaim ready", tone: root.theme.themeAccent },
        { x: 234, y: 120, title: "DRIVE END", note: "CV-01 drive and take-up", tone: root.theme.themeAccent },
        { x: 428, y: 102, title: "CR-01", note: "Primary reduction node", tone: root.theme.themeWarning },
        { x: 586, y: 120, title: "MAINLINE", note: "CV-02 transport section", tone: root.theme.themeAccent },
        { x: 744, y: 116, title: "FG-01", note: "Feeder route selector", tone: root.theme.themeWarning },
        { x: 972, y: 94, title: "CH-01", note: "Transfer chute and split", tone: root.theme.themeAccent },
        { x: 1262, y: 74, title: "ST-01", note: "Storage route A", tone: root.theme.themeSuccess },
        { x: 1262, y: 254, title: "ST-02", note: "Storage route B", tone: root.theme.themeWarning }
    ]
    readonly property var routeTags: [
        { x: 250, y: 226, title: "HEAD", tone: root.theme.themeAccent },
        { x: 612, y: 226, title: "DRV", tone: root.theme.themeAccent },
        { x: 1026, y: 224, title: "SPLIT", tone: root.theme.themeWarning },
        { x: 1186, y: 148, title: "RTE-A", tone: root.theme.themeSuccess },
        { x: 1186, y: 296, title: "RTE-B", tone: root.theme.themeWarning },
        { x: 1354, y: 458, title: "OUT", tone: root.theme.themeAccent }
    ]
    readonly property var equipmentTags: [
        { x: 60, y: 182, title: "BIN-01", tone: root.theme.themeAccent },
        { x: 292, y: 238, title: "CV-01", tone: root.theme.themeAccent },
        { x: 432, y: 268, title: "CR-01", tone: root.theme.themeWarning },
        { x: 640, y: 238, title: "CV-02", tone: root.theme.themeAccent },
        { x: 812, y: 266, title: "FG-01", tone: root.theme.themeWarning },
        { x: 1042, y: 266, title: "CH-01", tone: root.theme.themeAccent },
        { x: 1326, y: 194, title: "SA", tone: root.theme.themeSuccess },
        { x: 1326, y: 370, title: "SB", tone: root.theme.themeWarning }
    ]
    readonly property var sectionCornerTags: [
        { x: 246, y: 34, title: "SRC", tone: root.theme.themeAccent },
        { x: 756, y: 34, title: "DRV", tone: root.theme.themeWarning },
        { x: 1394, y: 34, title: "RTR", tone: root.theme.themeSuccess }
    ]
    readonly property var localNodeNotes: [
        { x: 150, y: 238, title: "INFEED", note: "reclaim ready", tone: root.theme.themeAccent },
        { x: 470, y: 254, title: "CRUSH", note: "torque nominal", tone: root.theme.themeWarning },
        { x: 716, y: 238, title: "MAIN", note: "belt healthy", tone: root.theme.themeAccent },
        { x: 1112, y: 154, title: "SPLIT", note: "A priority", tone: root.theme.themeWarning },
        { x: 1388, y: 430, title: "DISCH", note: "reclaim ready", tone: root.theme.themeSuccess },
        { x: 1266, y: 642, title: "RECLAIM", note: "outlet ready", tone: root.theme.themeAccent },
        { x: 1218, y: 702, title: "OUTLET", note: "discharge header", tone: root.theme.themeAccent }
    ]
    readonly property var summaryStripItems: [
        { title: "Replica Focus", tone: root.theme.themeAccent, description: "P0 page prioritizes real device semantics, route logic, and dense industrial framing." },
        { title: "Mainline Logic", tone: root.theme.themeSuccess, description: "Raw bin -> belt -> crusher -> mainline -> chute split -> storage routing." },
        { title: "Operator Checks", tone: root.theme.themeWarning, description: "State lights, chute condition, crusher load, and route notes stay visible on one screen." },
        { title: "V1 Goal", tone: root.theme.themeAccent, description: "This page is the first path toward one-to-one replication of the owner reference screens." }
    ]

    anchors.fill: parent

    CommonComponents.IndustrialPageHeader {
        x: 32
        y: 24
        width: parent.width - 64
        height: 88
        title: "P0 MAINLINE CONVEYING CONTROL"
        subtitle: "Coal feed / crushing / transfer chute / silo routing"
        statusItems: root.headerStatuses
        panelColor: root.theme.themeSurfaceDeep
        lineColor: root.theme.themeLine
        accentColor: root.theme.themeAccent
        textColor: root.theme.themeText
        mutedTextColor: root.theme.themeMuted
        statusPanelColor: root.theme.themeSurfaceAlt
        statusLineColor: root.theme.themeSoftLine
    }

    Repeater {
        model: root.metricCards

        delegate: CommonComponents.IndustrialMetricCard {
            required property var modelData
            x: modelData.x
            y: modelData.y
            width: modelData.w
            height: modelData.h
            title: modelData.title
            value: modelData.value
            unit: modelData.unit
            toneColor: modelData.tone
            panelColor: root.theme.themeSurface
            lineColor: root.theme.themeLine
            textColor: root.theme.themeText
            mutedTextColor: root.theme.themeMuted
        }
    }

    CommonComponents.IndustrialRegionPanel {
        x: 36
        y: 286
        width: 1476
        height: 522
        title: "P0 Conveying Replica Region"
        subtitle: "Source bunker / belt mainline / crusher / transfer chute / silo dispatch"
        panelColor: root.theme.themeSurfaceDeep
        lineColor: root.theme.themeLine
        accentColor: root.theme.themeAccentSoft
        textColor: root.theme.themeText
        mutedTextColor: root.theme.themeMuted

        Rectangle {
            width: parent.width
            height: 420
            radius: 20
            color: "#091723"
            border.width: 1
            border.color: root.theme.themeSoftLine

            Repeater {
                model: 8

                Rectangle {
                    required property int index
                    x: 24 + index * 176
                    y: 18
                    width: 1
                    height: parent.height - 36
                    color: "#123246"
                    opacity: 0.22
                }
            }

            Repeater {
                model: 6

                Rectangle {
                    required property int index
                    x: 24
                    y: 28 + index * 58
                    width: parent.width - 48
                    height: 1
                    color: "#143549"
                    opacity: 0.18
                }
            }

            Rectangle {
                x: 16
                y: 26
                width: 274
                height: 320
                radius: 16
                color: "#0c1d2b"
                border.width: 1
                border.color: "#1c415d"
            }

            Rectangle {
                x: 304
                y: 26
                width: 496
                height: 320
                radius: 16
                color: "#0d1c29"
                border.width: 1
                border.color: "#204666"
            }

            Rectangle {
                x: 814
                y: 26
                width: 626
                height: 320
                radius: 16
                color: "#0b1b28"
                border.width: 1
                border.color: "#214767"
            }

            Rectangle {
                x: 20
                y: 356
                width: parent.width - 40
                height: 44
                radius: 12
                color: "#08131d"
                border.width: 1
                border.color: root.theme.themeSoftLine
            }

            Rectangle {
                x: 148
                y: 146
                width: 742
                height: 98
                radius: 16
                color: "#08131d"
                border.width: 1
                border.color: "#173c58"
                opacity: 0.34
            }

            Rectangle {
                x: 1000
                y: 116
                width: 158
                height: 166
                radius: 20
                color: "#091825"
                border.width: 1
                border.color: "#214260"
                opacity: 0.56
            }

            Rectangle {
                x: 986
                y: 138
                width: 188
                height: 132
                radius: 18
                color: "#08141f"
                border.width: 1
                border.color: "#18374f"
                opacity: 0.42
            }

            Rectangle {
                x: 960
                y: 132
                width: 252
                height: 192
                radius: 26
                color: "#08131d"
                border.width: 1
                border.color: "#204766"
                opacity: 0.26
            }

            Rectangle {
                x: 1198
                y: 138
                width: 222
                height: 560
                radius: 18
                color: "#08121c"
                border.width: 1
                border.color: "#183d58"
                opacity: 0.16
            }

            Rectangle {
                x: 968
                y: 100
                width: 236
                height: 214
                radius: 26
                color: "#081520"
                border.width: 1
                border.color: "#214767"
                opacity: 0.24
            }

            Rectangle {
                x: 1188
                y: 108
                width: 214
                height: 308
                radius: 22
                color: "#081520"
                border.width: 1
                border.color: "#1d4362"
                opacity: 0.28
            }

            Rectangle {
                x: 1208
                y: 128
                width: 188
                height: 324
                radius: 18
                color: "#091622"
                border.width: 1
                border.color: "#17394f"
                opacity: 0.22
            }

            Repeater {
                model: root.processSectionMarkers

                delegate: Column {
                    id: sectionMarker
                    required property var modelData
                    x: modelData.x
                    y: 32
                    spacing: 4

                    Rectangle {
                        width: 172
                        height: 4
                        radius: 2
                        color: root.theme.themeAccent
                        opacity: 0.72
                    }

                    Text { text: sectionMarker.modelData.label; color: root.theme.themeText; font.pixelSize: 14; font.bold: true }
                }
            }

            Text { x: 30; y: 62; text: "Raw coal bunker and mainline infeed"; color: root.theme.themeMuted; font.pixelSize: 11 }
            Text { x: 314; y: 62; text: "Primary crusher, drive train, and route dispatch"; color: root.theme.themeMuted; font.pixelSize: 11 }
            Text { x: 824; y: 62; text: "Split chute, storage silos, route indicators, and reclaim notes"; color: root.theme.themeMuted; font.pixelSize: 11 }

            Rectangle { x: 296; y: 28; width: 1; height: 318; color: "#244863"; opacity: 0.5 }
            Rectangle { x: 806; y: 28; width: 1; height: 318; color: "#244863"; opacity: 0.5 }
            Rectangle { x: 1232; y: 72; width: 1; height: 258; color: "#244863"; opacity: 0.28 }

            Repeater {
                model: root.sectionCornerTags

                delegate: Rectangle {
                    id: sectionCornerTag
                    required property var modelData
                    x: modelData.x
                    y: modelData.y
                    width: 38
                    height: 18
                    radius: 6
                    color: "#07131d"
                    border.width: 1
                    border.color: modelData.tone
                    opacity: 0.9

                    Text {
                        anchors.centerIn: parent
                        text: sectionCornerTag.modelData.title
                        color: sectionCornerTag.modelData.tone
                        font.pixelSize: 9
                        font.bold: true
                    }
                }
            }

            ProcessComponents.IndustrialFlowConnector { fromPoint: Qt.point(176, 192); toPoint: Qt.point(332, 192); lineColor: root.theme.themeAccent; thickness: 6 }
            ProcessComponents.IndustrialFlowConnector { fromPoint: Qt.point(522, 192); toPoint: Qt.point(694, 192); lineColor: root.theme.themeAccent; thickness: 6 }
            ProcessComponents.IndustrialFlowConnector { fromPoint: Qt.point(896, 192); toPoint: Qt.point(1016, 192); lineColor: root.theme.themeAccent; thickness: 6 }
            ProcessComponents.IndustrialFlowConnector { fromPoint: Qt.point(1132, 192); toPoint: Qt.point(1246, 138); lineColor: root.theme.themeWarning; thickness: 6 }
            ProcessComponents.IndustrialFlowConnector { fromPoint: Qt.point(1132, 208); toPoint: Qt.point(1246, 286); lineColor: root.theme.themeSuccess; thickness: 6 }

            ProcessComponents.IndustrialSiloUnit {
                x: 34
                y: 104
                title: "Raw Coal Bin"
                valueText: "72%"
                levelRatio: 0.72
                state: "normal"
                iconSource: "qrc:/assets/primitives/devices/fluid/device-tank.svg"
                panelColor: root.theme.themeSurfaceAlt
                lineColor: root.theme.themeLine
                textColor: root.theme.themeText
                mutedTextColor: root.theme.themeMuted
            }

            ProcessComponents.IndustrialConveyorSegment {
                x: 178
                y: 156
                width: 176
                height: 72
                title: "CV-01"
                statusText: "1.28 kt/h"
                state: "normal"
                iconSource: "qrc:/assets/primitives/devices/material/device-belt-conveyor.svg"
                panelColor: "#102437"
                lineColor: root.theme.themeLine
                textColor: root.theme.themeText
                mutedTextColor: root.theme.themeMuted
            }

            ProcessComponents.IndustrialEquipmentBlock {
                x: 378
                y: 128
                width: 154
                height: 130
                title: "Crusher"
                subtitle: "Primary reduction"
                state: "normal"
                iconSource: "qrc:/assets/primitives/devices/material/device-material-processor.svg"
                panelColor: root.theme.themeSurfaceAlt
                lineColor: root.theme.themeLine
                textColor: root.theme.themeText
                mutedTextColor: root.theme.themeMuted
            }

            ProcessComponents.IndustrialConveyorSegment {
                x: 540
                y: 156
                width: 184
                height: 72
                title: "CV-02"
                statusText: "4.8 m/s"
                state: "normal"
                iconSource: "qrc:/assets/primitives/devices/material/device-belt-conveyor.svg"
                panelColor: "#102437"
                lineColor: root.theme.themeLine
                textColor: root.theme.themeText
                mutedTextColor: root.theme.themeMuted
            }

            ProcessComponents.IndustrialEquipmentBlock {
                x: 738
                y: 130
                width: 158
                height: 126
                title: "Feeder"
                subtitle: "Dispatch gate"
                state: "stopped"
                iconSource: "qrc:/assets/primitives/devices/material/device-belt-conveyor.svg"
                panelColor: root.theme.themeSurfaceAlt
                lineColor: root.theme.themeLine
                textColor: root.theme.themeText
                mutedTextColor: root.theme.themeMuted
            }

            Rectangle {
                x: 1014
                y: 112
                width: 126
                height: 146
                radius: 18
                color: "#0e1f2d"
                border.width: 1
                border.color: root.theme.themeAccent

                Image {
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.top: parent.top
                    anchors.topMargin: 14
                    width: 102
                    height: 74
                    source: "qrc:/assets/primitives/process/proc_flow_arrow.svg"
                    fillMode: Image.PreserveAspectFit
                    smooth: true
                }

                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.bottom: parent.bottom
                    anchors.bottomMargin: 30
                    text: "Transfer"
                    color: root.theme.themeText
                    font.pixelSize: 15
                    font.bold: true
                }

                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.bottom: parent.bottom
                    anchors.bottomMargin: 14
                    text: "A/B split"
                    color: root.theme.themeMuted
                    font.pixelSize: 11
                }
            }

            Rectangle {
                x: 1006
                y: 118
                width: 18
                height: 154
                radius: 9
                color: "#0e2232"
                border.width: 1
                border.color: root.theme.themeAccent
                opacity: 0.74
            }

            Rectangle {
                x: 1136
                y: 164
                width: 40
                height: 20
                radius: 8
                color: "#17384c"
                border.width: 1
                border.color: root.theme.themeWarning
                opacity: 0.88
            }

            Rectangle {
                x: 1150
                y: 190
                width: 82
                height: 12
                radius: 6
                color: "#18384c"
                border.width: 1
                border.color: root.theme.themeLine
                opacity: 0.92
            }

            Rectangle {
                x: 994
                y: 104
                width: 164
                height: 168
                radius: 22
                color: "#0a1823"
                border.width: 1
                border.color: "#204766"
                opacity: 0.3
            }

            Rectangle {
                x: 1084
                y: 148
                width: 72
                height: 132
                radius: 18
                color: "#0d2335"
                border.width: 1
                border.color: root.theme.themeAccent
                opacity: 0.34
            }

            Rectangle {
                x: 1094
                y: 164
                width: 34
                height: 28
                radius: 8
                color: "#102538"
                border.width: 1
                border.color: root.theme.themeAccent
            }

            Rectangle {
                x: 1126
                y: 158
                width: 20
                height: 10
                radius: 5
                color: "#17384c"
                border.width: 1
                border.color: root.theme.themeAccent
            }

            Rectangle {
                x: 1118
                y: 146
                width: 14
                height: 26
                radius: 6
                color: "#18384d"
                border.width: 1
                border.color: root.theme.themeAccent
            }

            Rectangle {
                x: 1140
                y: 182
                width: 18
                height: 82
                radius: 8
                color: "#0f2433"
                border.width: 1
                border.color: root.theme.themeAccent
                opacity: 0.86
            }

            Rectangle {
                x: 1112
                y: 170
                width: 54
                height: 14
                radius: 7
                color: "#143044"
                border.width: 1
                border.color: root.theme.themeAccent
                opacity: 0.84
            }

            Rectangle {
                x: 1104
                y: 194
                width: 70
                height: 48
                radius: 16
                color: "#0e2435"
                border.width: 1
                border.color: "#1d4c6d"
                opacity: 0.86
            }

            Rectangle {
                x: 1158
                y: 188
                width: 44
                height: 10
                radius: 5
                color: "#17384c"
                border.width: 1
                border.color: root.theme.themeAccent
                opacity: 0.82
            }

            Rectangle {
                x: 1178
                y: 134
                width: 18
                height: 160
                radius: 9
                color: "#0f2333"
                border.width: 1
                border.color: "#1a4f71"
                opacity: 0.62
            }

            ProcessComponents.IndustrialSiloUnit {
                x: 1248
                y: 44
                title: "Silo A"
                valueText: "64%"
                levelRatio: 0.64
                state: "normal"
                iconSource: "qrc:/assets/primitives/devices/fluid/device-tank.svg"
                panelColor: root.theme.themeSurfaceAlt
                lineColor: root.theme.themeLine
                textColor: root.theme.themeText
                mutedTextColor: root.theme.themeMuted
            }

            Rectangle {
                x: 1286
                y: 210
                width: 34
                height: 16
                radius: 6
                color: "#112b3d"
                border.width: 1
                border.color: root.theme.themeSuccess
            }

            Rectangle {
                x: 1286
                y: 386
                width: 34
                height: 16
                radius: 6
                color: "#112b3d"
                border.width: 1
                border.color: root.theme.themeWarning
            }

            Rectangle {
                x: 1236
                y: 430
                width: 188
                height: 28
                radius: 12
                color: "#0d2030"
                border.width: 1
                border.color: root.theme.themeSoftLine
                opacity: 0.88
            }

            Rectangle {
                x: 1238
                y: 454
                width: 194
                height: 214
                radius: 16
                color: "#08131d"
                border.width: 1
                border.color: "#17394f"
                opacity: 0.22
            }

            Rectangle {
                x: 1294
                y: 434
                width: 18
                height: 20
                radius: 5
                color: "#143347"
                border.width: 1
                border.color: root.theme.themeSuccess
            }

            Rectangle {
                x: 1294
                y: 610
                width: 18
                height: 20
                radius: 5
                color: "#143347"
                border.width: 1
                border.color: root.theme.themeWarning
            }

            Rectangle {
                x: 1312
                y: 438
                width: 54
                height: 8
                radius: 4
                color: "#17394f"
                border.width: 1
                border.color: root.theme.themeLine
            }

            Rectangle {
                x: 1372
                y: 438
                width: 28
                height: 16
                radius: 6
                color: "#17364c"
                border.width: 1
                border.color: root.theme.themeAccent
            }

            Rectangle {
                x: 1312
                y: 614
                width: 54
                height: 8
                radius: 4
                color: "#17394f"
                border.width: 1
                border.color: root.theme.themeLine
            }

            Rectangle {
                x: 1372
                y: 614
                width: 28
                height: 16
                radius: 6
                color: "#17364c"
                border.width: 1
                border.color: root.theme.themeWarning
            }

            Rectangle {
                x: 1252
                y: 650
                width: 156
                height: 20
                radius: 10
                color: "#0f2233"
                border.width: 1
                border.color: root.theme.themeSoftLine
            }

            Rectangle {
                x: 1244
                y: 638
                width: 176
                height: 58
                radius: 12
                color: "#0b1b28"
                border.width: 1
                border.color: "#21425f"
                opacity: 0.44
            }

            Rectangle {
                x: 1280
                y: 666
                width: 26
                height: 18
                radius: 5
                color: "#16364c"
                border.width: 1
                border.color: root.theme.themeSuccess
            }

            Rectangle {
                x: 1342
                y: 666
                width: 26
                height: 18
                radius: 5
                color: "#16364c"
                border.width: 1
                border.color: root.theme.themeWarning
            }

            Rectangle {
                x: 1256
                y: 690
                width: 160
                height: 16
                radius: 8
                color: "#102638"
                border.width: 1
                border.color: "#1d4564"
                opacity: 0.92
            }

            ProcessComponents.IndustrialSiloUnit {
                x: 1248
                y: 220
                title: "Silo B"
                valueText: "48%"
                levelRatio: 0.48
                state: "stopped"
                iconSource: "qrc:/assets/primitives/devices/fluid/device-tank.svg"
                panelColor: root.theme.themeSurfaceAlt
                lineColor: root.theme.themeLine
                textColor: root.theme.themeText
                mutedTextColor: root.theme.themeMuted
            }

            CommonComponents.IndustrialStatusLight { x: 242; y: 118; label: "CV-01"; state: "normal"; showLabel: true; textColor: root.theme.themeText }
            CommonComponents.IndustrialStatusLight { x: 612; y: 118; label: "CV-02"; state: "normal"; showLabel: true; textColor: root.theme.themeText }
            CommonComponents.IndustrialStatusLight { x: 930; y: 116; label: "Crusher"; state: "normal"; showLabel: true; textColor: root.theme.themeText }
            CommonComponents.IndustrialStatusLight { x: 930; y: 246; label: "Feeder"; state: "stopped"; showLabel: true; textColor: root.theme.themeText }
            CommonComponents.IndustrialStatusLight { x: 1160; y: 132; label: "Route A"; state: "normal"; showLabel: true; textColor: root.theme.themeText }
            CommonComponents.IndustrialStatusLight { x: 1160; y: 282; label: "Route B"; state: "stopped"; showLabel: true; textColor: root.theme.themeText }

            Rectangle {
                x: 154
                y: 170
                width: 736
                height: 46
                radius: 10
                color: "#06111a"
                border.width: 1
                border.color: "#173c58"
                opacity: 0.84
            }

            Repeater {
                model: [
                    { x: 172, label: "MAINLINE INFEED", value: "CV-01" },
                    { x: 402, label: "PRIMARY REDUCTION", value: "CR-01" },
                    { x: 604, label: "DISPATCH SPEED", value: "4.8 m/s" },
                    { x: 804, label: "FEED GATE", value: "FG-01" }
                ]

                delegate: Column {
                    id: processMetricTag
                    required property var modelData
                    x: modelData.x
                    y: 178
                    spacing: 1

                    Text { text: processMetricTag.modelData.label; color: "#6fa6c7"; font.pixelSize: 9; font.bold: true }
                    Text { text: processMetricTag.modelData.value; color: root.theme.themeText; font.pixelSize: 12; font.bold: true }
                }
            }

            Rectangle {
                x: 900
                y: 286
                width: 324
                height: 62
                radius: 12
                color: "#0f2030"
                border.width: 1
                border.color: root.theme.themeAccent

                Column {
                    anchors.fill: parent
                    anchors.margins: 10
                    spacing: 2

                    Text { text: "ROUTE LOGIC"; color: root.theme.themeText; font.pixelSize: 13; font.bold: true }
                    Text { text: "Transfer chute dispatches to Silo A on load balance; Route B remains maintenance standby."; color: root.theme.themeMuted; width: parent.width; wrapMode: Text.WordWrap; font.pixelSize: 10 }
                }
            }

            Rectangle {
                x: 1234
                y: 286
                width: 180
                height: 62
                radius: 12
                color: "#0b1c29"
                border.width: 1
                border.color: root.theme.themeSoftLine

                Column {
                    anchors.fill: parent
                    anchors.margins: 10
                    spacing: 2

                    Text { text: "RECLAIM STATUS"; color: root.theme.themeText; font.pixelSize: 12; font.bold: true }
                    Text { text: "Silo A reclaim ready / Silo B standby"; color: root.theme.themeMuted; width: parent.width; wrapMode: Text.WordWrap; font.pixelSize: 10 }
                }
            }

            Rectangle {
                x: 1208
                y: 692
                width: 212
                height: 24
                radius: 10
                color: "#08141f"
                border.width: 1
                border.color: root.theme.themeAccentSoft
                opacity: 0.88

                Text {
                    anchors.centerIn: parent
                    text: "RECLAIM / DISCHARGE HEADER"
                    color: root.theme.themeText
                    font.pixelSize: 10
                    font.bold: true
                }
            }

            Rectangle {
                x: 1228
                y: 30
                width: 172
                height: 22
                radius: 10
                color: "#0a1620"
                border.width: 1
                border.color: root.theme.themeSuccess
                opacity: 0.84

                Text {
                    anchors.centerIn: parent
                    text: "STORAGE / RECLAIM UNIT"
                    color: root.theme.themeText
                    font.pixelSize: 10
                    font.bold: true
                }
            }

            Rectangle {
                x: 1208
                y: 52
                width: 74
                height: 18
                radius: 6
                color: "#07131d"
                border.width: 1
                border.color: root.theme.themeSuccess
                opacity: 0.9

                Text {
                    anchors.centerIn: parent
                    text: "SEC-03"
                    color: root.theme.themeSuccess
                    font.pixelSize: 9
                    font.bold: true
                }
            }

            Repeater {
                model: [
                    { x: 34, text: "Infeed bunker" },
                    { x: 196, text: "Primary belt" },
                    { x: 392, text: "Primary crusher" },
                    { x: 560, text: "Mainline belt" },
                    { x: 752, text: "Feed gate" },
                    { x: 1024, text: "Transfer chute" },
                    { x: 1252, text: "Storage silos" }
                ]

                delegate: Text {
                    required property var modelData
                    x: modelData.x
                    y: 372
                    text: modelData.text
                    color: root.theme.themeMuted
                    font.pixelSize: 11
                    font.bold: true
                }
            }

            Repeater {
                model: root.processAnnotations

                delegate: Rectangle {
                    id: processAnnotationCard
                    required property var modelData
                    x: modelData.x
                    y: modelData.y
                    width: 120
                    height: 34
                    radius: 8
                    color: "#07131d"
                    border.width: 1
                    border.color: modelData.tone
                    opacity: 0.92

                    Column {
                        anchors.fill: parent
                        anchors.margins: 6
                        spacing: 1

                        Text { text: processAnnotationCard.modelData.title; color: processAnnotationCard.modelData.tone; font.pixelSize: 9; font.bold: true }
                        Text { text: processAnnotationCard.modelData.note; color: root.theme.themeMuted; font.pixelSize: 9; elide: Text.ElideRight; width: parent.width }
                    }
                }
            }

            Repeater {
                model: root.routeTags

                delegate: Rectangle {
                    id: routeTagBadge
                    required property var modelData
                    x: modelData.x
                    y: modelData.y
                    width: 40
                    height: 18
                    radius: 6
                    color: "#07131d"
                    border.width: 1
                    border.color: modelData.tone
                    opacity: 0.96

                    Text {
                        anchors.centerIn: parent
                        text: routeTagBadge.modelData.title
                        color: routeTagBadge.modelData.tone
                        font.pixelSize: 9
                        font.bold: true
                    }
                }
            }

            Repeater {
                model: root.equipmentTags

                delegate: Rectangle {
                    id: equipmentTagBadge
                    required property var modelData
                    x: modelData.x
                    y: modelData.y
                    width: 46
                    height: 18
                    radius: 6
                    color: "#06111a"
                    border.width: 1
                    border.color: modelData.tone
                    opacity: 0.94

                    Text {
                        anchors.centerIn: parent
                        text: equipmentTagBadge.modelData.title
                        color: equipmentTagBadge.modelData.tone
                        font.pixelSize: 9
                        font.bold: true
                    }
                }
            }

            Repeater {
                model: root.localNodeNotes

                delegate: Rectangle {
                    id: localNodeNoteCard
                    required property var modelData
                    x: modelData.x
                    y: modelData.y
                    width: 78
                    height: 24
                    radius: 8
                    color: "#06111a"
                    border.width: 1
                    border.color: modelData.tone
                    opacity: 0.92

                    Column {
                        anchors.centerIn: parent
                        spacing: 0

                        Text { text: localNodeNoteCard.modelData.title; color: localNodeNoteCard.modelData.tone; font.pixelSize: 8; font.bold: true; horizontalAlignment: Text.AlignHCenter; width: 72 }
                        Text { text: localNodeNoteCard.modelData.note; color: root.theme.themeMuted; font.pixelSize: 7; horizontalAlignment: Text.AlignHCenter; width: 72 }
                    }
                }
            }
        }
    }

    CommonComponents.IndustrialPanelSurface {
        x: 1538
        y: 134
        width: 624
        height: 674
        title: "Dispatch And Route Health"
        panelColor: root.theme.themeSurface
        lineColor: root.theme.themeLine
        titleColor: root.theme.themeText

        Repeater {
            model: root.summaryCards

            delegate: CommonComponents.IndustrialStatusCard {
                required property var modelData
                width: parent.width
                height: 92
                title: modelData.title
                value: modelData.value
                toneColor: modelData.tone
                panelColor: root.theme.themeSurfaceAlt
                lineColor: root.theme.themeSoftLine
                textColor: root.theme.themeText
                mutedTextColor: root.theme.themeMuted
            }
        }

        CommonComponents.IndustrialEventList {
            width: parent.width
            height: 240
            title: "Alarm / Event List"
            events: root.alarmEvents
            panelColor: root.theme.themeSurfaceDeep
            lineColor: root.theme.themeSoftLine
            rowColor: "#0b1722"
            textColor: root.theme.themeText
        }
    }

    CommonComponents.IndustrialSummaryStrip {
        x: 36
        y: 838
        width: 2126
        height: 208
        items: root.summaryStripItems
        panelColor: root.theme.themeSurfaceDeep
        lineColor: root.theme.themeLine
        blockColor: root.theme.themeSurfaceAlt
        blockLineColor: root.theme.themeSoftLine
        textColor: root.theme.themeText
        mutedTextColor: root.theme.themeMuted
    }
}

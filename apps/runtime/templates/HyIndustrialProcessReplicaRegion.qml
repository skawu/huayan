pragma ComponentBehavior: Bound

import QtQuick
import "../qml/components/common" as CommonComponents
import "../qml/components/process" as ProcessComponents
import "../templates" as RuntimeTemplates

    CommonComponents.HyIndustrialRegionPanel {
    property var theme

    readonly property var processSectionMarkers: [
        { x: 30, label: "01  SOURCE YARD" },
        { x: 314, label: "02  CRUSHING AND MAIN CONVEYING" },
        { x: 824, label: "03  TRANSFER AND STORAGE ROUTING" }
    ]
    readonly property var processAnnotations: [
        { x: 82, y: 132, title: "BIN-01", note: "Source bunker / reclaim ready", tone: theme.themeAccent },
        { x: 234, y: 120, title: "DRIVE END", note: "CV-01 drive and take-up", tone: theme.themeAccent },
        { x: 428, y: 102, title: "CR-01", note: "Primary reduction node", tone: theme.themeWarning },
        { x: 586, y: 120, title: "MAINLINE", note: "CV-02 transport section", tone: theme.themeAccent },
        { x: 744, y: 116, title: "FG-01", note: "Feeder route selector", tone: theme.themeWarning },
        { x: 972, y: 94, title: "CH-01", note: "Transfer chute and split", tone: theme.themeAccent },
        { x: 1262, y: 74, title: "ST-01", note: "Storage route A", tone: theme.themeSuccess },
        { x: 1262, y: 254, title: "ST-02", note: "Storage route B", tone: theme.themeWarning }
    ]
    readonly property var routeTags: [
        { x: 250, y: 226, title: "HEAD", tone: theme.themeAccent },
        { x: 612, y: 226, title: "DRV", tone: theme.themeAccent },
        { x: 1026, y: 224, title: "SPLIT", tone: theme.themeWarning },
        { x: 1186, y: 148, title: "RTE-A", tone: theme.themeSuccess },
        { x: 1186, y: 296, title: "RTE-B", tone: theme.themeWarning },
        { x: 1354, y: 458, title: "OUT", tone: theme.themeAccent }
    ]
    readonly property var equipmentTags: [
        { x: 60, y: 182, title: "BIN-01", tone: theme.themeAccent },
        { x: 292, y: 238, title: "CV-01", tone: theme.themeAccent },
        { x: 432, y: 268, title: "CR-01", tone: theme.themeWarning },
        { x: 640, y: 238, title: "CV-02", tone: theme.themeAccent },
        { x: 812, y: 266, title: "FG-01", tone: theme.themeWarning },
        { x: 1042, y: 266, title: "CH-01", tone: theme.themeAccent },
        { x: 1326, y: 194, title: "SA", tone: theme.themeSuccess },
        { x: 1326, y: 370, title: "SB", tone: theme.themeWarning }
    ]
    readonly property var sectionCornerTags: [
        { x: 246, y: 34, title: "SRC", tone: theme.themeAccent },
        { x: 756, y: 34, title: "DRV", tone: theme.themeWarning },
        { x: 1394, y: 34, title: "RTR", tone: theme.themeSuccess }
    ]
    readonly property var localNodeNotes: [
        { x: 150, y: 238, title: "INFEED", note: "reclaim ready", tone: theme.themeAccent },
        { x: 470, y: 254, title: "CRUSH", note: "torque nominal", tone: theme.themeWarning },
        { x: 716, y: 238, title: "MAIN", note: "belt healthy", tone: theme.themeAccent },
        { x: 1112, y: 154, title: "SPLIT", note: "A priority", tone: theme.themeWarning },
        { x: 1388, y: 430, title: "DISCH", note: "reclaim ready", tone: theme.themeSuccess },
        { x: 1266, y: 642, title: "RECLAIM", note: "outlet ready", tone: theme.themeAccent },
        { x: 1218, y: 702, title: "OUTLET", note: "discharge header", tone: theme.themeAccent }
    ]

        x: 36
        y: 286
        width: 1476
        height: 522
        title: "P0 Conveying Replica Region"
        subtitle: "Source bunker / belt mainline / crusher / transfer chute / silo dispatch"
        panelColor: theme.themeSurfaceDeep
        lineColor: theme.themeLine
        accentColor: theme.themeAccentSoft
        textColor: theme.themeText
        mutedTextColor: theme.themeMuted

        Rectangle {
            width: parent.width
            height: 420
            radius: 20
            color: "#091723"
            border.width: 1
            border.color: theme.themeSoftLine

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
                border.color: theme.themeSoftLine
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
                model: processSectionMarkers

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
                        color: theme.themeAccent
                        opacity: 0.72
                    }

                    Text { text: sectionMarker.modelData.label; color: theme.themeText; font.pixelSize: 14; font.bold: true }
                }
            }

            Text { x: 30; y: 62; text: "Raw coal bunker and mainline infeed"; color: theme.themeMuted; font.pixelSize: 11 }
            Text { x: 314; y: 62; text: "Primary crusher, drive train, and route dispatch"; color: theme.themeMuted; font.pixelSize: 11 }
            Text { x: 824; y: 62; text: "Split chute, storage silos, route indicators, and reclaim notes"; color: theme.themeMuted; font.pixelSize: 11 }

            Rectangle { x: 296; y: 28; width: 1; height: 318; color: "#244863"; opacity: 0.5 }
            Rectangle { x: 806; y: 28; width: 1; height: 318; color: "#244863"; opacity: 0.5 }
            Rectangle { x: 1232; y: 72; width: 1; height: 258; color: "#244863"; opacity: 0.28 }

            Repeater {
                model: sectionCornerTags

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

            ProcessComponents.HyIndustrialFlowConnector { fromPoint: Qt.point(176, 192); toPoint: Qt.point(332, 192); lineColor: theme.themeAccent; thickness: 6 }
            ProcessComponents.HyIndustrialFlowConnector { fromPoint: Qt.point(522, 192); toPoint: Qt.point(694, 192); lineColor: theme.themeAccent; thickness: 6 }
            ProcessComponents.HyIndustrialFlowConnector { fromPoint: Qt.point(896, 192); toPoint: Qt.point(1016, 192); lineColor: theme.themeAccent; thickness: 6 }
            ProcessComponents.HyIndustrialFlowConnector { fromPoint: Qt.point(1132, 192); toPoint: Qt.point(1246, 138); lineColor: theme.themeWarning; thickness: 6 }
            ProcessComponents.HyIndustrialFlowConnector { fromPoint: Qt.point(1132, 208); toPoint: Qt.point(1246, 286); lineColor: theme.themeSuccess; thickness: 6 }

            ProcessComponents.HyIndustrialSiloUnit {
                x: 34
                y: 104
                title: "Raw Coal Bin"
                valueText: "72%"
                levelRatio: 0.72
                state: "normal"
                iconSource: "qrc:/assets/primitives/devices/fluid/device-tank.svg"
                panelColor: theme.themeSurfaceAlt
                lineColor: theme.themeLine
                textColor: theme.themeText
                mutedTextColor: theme.themeMuted
            }

            ProcessComponents.HyIndustrialConveyorSegment {
                x: 178
                y: 156
                width: 176
                height: 72
                title: "CV-01"
                statusText: "1.28 kt/h"
                state: "normal"
                iconSource: "qrc:/assets/primitives/devices/material/device-belt-conveyor.svg"
                panelColor: "#102437"
                lineColor: theme.themeLine
                textColor: theme.themeText
                mutedTextColor: theme.themeMuted
            }

            ProcessComponents.HyIndustrialEquipmentBlock {
                x: 378
                y: 128
                width: 154
                height: 130
                title: "Crusher"
                subtitle: "Primary reduction"
                state: "normal"
                iconSource: "qrc:/assets/primitives/devices/material/device-material-processor.svg"
                panelColor: theme.themeSurfaceAlt
                lineColor: theme.themeLine
                textColor: theme.themeText
                mutedTextColor: theme.themeMuted
            }

            ProcessComponents.HyIndustrialConveyorSegment {
                x: 540
                y: 156
                width: 184
                height: 72
                title: "CV-02"
                statusText: "4.8 m/s"
                state: "normal"
                iconSource: "qrc:/assets/primitives/devices/material/device-belt-conveyor.svg"
                panelColor: "#102437"
                lineColor: theme.themeLine
                textColor: theme.themeText
                mutedTextColor: theme.themeMuted
            }

            ProcessComponents.HyIndustrialEquipmentBlock {
                x: 738
                y: 130
                width: 158
                height: 126
                title: "Feeder"
                subtitle: "Dispatch gate"
                state: "stopped"
                iconSource: "qrc:/assets/primitives/devices/material/device-belt-conveyor.svg"
                panelColor: theme.themeSurfaceAlt
                lineColor: theme.themeLine
                textColor: theme.themeText
                mutedTextColor: theme.themeMuted
            }

            RuntimeTemplates.HyIndustrialProcessChuteDecor {
            }

            Rectangle {
                x: 1006
                y: 118
                width: 18
                height: 154
                radius: 9
                color: "#0e2232"
                border.width: 1
                border.color: theme.themeAccent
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
                border.color: theme.themeWarning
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
                border.color: theme.themeLine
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
                border.color: theme.themeAccent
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
                border.color: theme.themeAccent
            }

            Rectangle {
                x: 1126
                y: 158
                width: 20
                height: 10
                radius: 5
                color: "#17384c"
                border.width: 1
                border.color: theme.themeAccent
            }

            Rectangle {
                x: 1118
                y: 146
                width: 14
                height: 26
                radius: 6
                color: "#18384d"
                border.width: 1
                border.color: theme.themeAccent
            }

            Rectangle {
                x: 1140
                y: 182
                width: 18
                height: 82
                radius: 8
                color: "#0f2433"
                border.width: 1
                border.color: theme.themeAccent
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
                border.color: theme.themeAccent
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
                border.color: theme.themeAccent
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

            RuntimeTemplates.HyIndustrialProcessStorageCluster {
                x: 0
                y: 0
                width: parent.width
                height: parent.height
            }

            Rectangle {
                x: 1228
                y: 30
                width: 172
                height: 22
                radius: 10
                color: "#0a1620"
                border.width: 1
                border.color: theme.themeSuccess
                opacity: 0.84

                Text {
                    anchors.centerIn: parent
                    text: "STORAGE / RECLAIM UNIT"
                    color: theme.themeText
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
                border.color: theme.themeSuccess
                opacity: 0.9

                Text {
                    anchors.centerIn: parent
                    text: "SEC-03"
                    color: theme.themeSuccess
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
                    color: theme.themeMuted
                    font.pixelSize: 11
                    font.bold: true
                }
            }

            Repeater {
                model: processAnnotations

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
                        Text { text: processAnnotationCard.modelData.note; color: theme.themeMuted; font.pixelSize: 9; elide: Text.ElideRight; width: parent.width }
                    }
                }
            }

            Repeater {
                model: routeTags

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
                model: equipmentTags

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
                model: localNodeNotes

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
                        Text { text: localNodeNoteCard.modelData.note; color: theme.themeMuted; font.pixelSize: 7; horizontalAlignment: Text.AlignHCenter; width: 72 }
                    }
                }
            }
        }
    }


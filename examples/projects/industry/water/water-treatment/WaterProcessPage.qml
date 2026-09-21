pragma ComponentBehavior: Bound

import QtQuick
import "../../../../../shared/qml/components/base"
import "../../../../../shared/qml/components/display"
import "../../../../../shared/qml/components/alarm"
import "../../../../../shared/qml/components/equipment"
import "../../../../../shared/qml/components/process"
import "../../../../../shared/qml/components/video"
import "../../../../../shared/qml/components/state"
import "../../../../../apps/common/qml/scenegraph"

    Item {
        anchors.fill: parent
        anchors.topMargin: 40

        // ── Process flow diagram ──
        HyPanel {
            x: 30; y: 8
            width: 580; height: 230
            title: "水处理工艺流程"
            statusState: 0

            // Flow diagram canvas
            Canvas {
                x: 15; y: 35
                width: 550; height: 180

                onPaint: {
                    var ctx = getContext("2d")
                    ctx.reset()

                    // Draw water flow path
                    ctx.strokeStyle = "#4A9EFF"
                    ctx.lineWidth = 3
                    ctx.beginPath()
                    ctx.moveTo(10, 90)
                    ctx.lineTo(530, 90)
                    ctx.stroke()

                    // Animated flow arrows (drawn as small triangles)
                    var arrowPositions = [60, 140, 220, 300, 380, 460]
                    ctx.fillStyle = "#4A9EFF"
                    for (var i = 0; i < arrowPositions.length; i++) {
                        ctx.beginPath()
                        ctx.moveTo(arrowPositions[i], 85)
                        ctx.lineTo(arrowPositions[i] + 8, 90)
                        ctx.lineTo(arrowPositions[i], 95)
                        ctx.closePath()
                        ctx.fill()
                    }
                }

                Timer {
                    interval: 2000; running: true; repeat: true
                    onTriggered: parent.requestPaint()
                }
            }

            // Process stage blocks
            // Inlet
            Rectangle {
                x: 18; y: 48; width: 70; height: 36; radius: 6
                color: "#2a5a3a"
                border.width: 1; border.color: "#4a9a5a"
                Text { anchors.centerIn: parent; text: "进水"; font.pixelSize: 10; color: "#FFFFFF"; font.bold: true }
            }
            Text { x: 28; y: 88; text: "3500 m³/h"; font.pixelSize: 8; color: "#4A9EFF" }
            Text { x: 28; y: 100; text: "浊度 25.8 NTU"; font.pixelSize: 8; color: "#FFA726" }

            // Coarse screen
            Rectangle {
                x: 108; y: 48; width: 70; height: 36; radius: 6
                color: "#3a5a6a"
                border.width: 1; border.color: "#5a8a9a"
                Text { anchors.centerIn: parent; text: "粗格栅"; font.pixelSize: 10; color: "#FFFFFF"; font.bold: true }
            }
            Text { x: 118; y: 88; text: "栅距 20mm"; font.pixelSize: 8; color: "#9E9E9E" }

            // Fine screen
            Rectangle {
                x: 198; y: 48; width: 70; height: 36; radius: 6
                color: "#3a5a6a"
                border.width: 1; border.color: "#5a8a9a"
                Text { anchors.centerIn: parent; text: "细格栅"; font.pixelSize: 10; color: "#FFFFFF"; font.bold: true }
            }
            Text { x: 208; y: 88; text: "栅距 5mm"; font.pixelSize: 8; color: "#9E9E9E" }

            // Biochemical tank (AAO)
            Rectangle {
                x: 288; y: 48; width: 90; height: 36; radius: 6
                color: "#5a4a3a"
                border.width: 1; border.color: "#8a7a5a"
                Text { anchors.centerIn: parent; text: "生化池 AAO"; font.pixelSize: 10; color: "#FFFFFF"; font.bold: true }
            }
            Text { x: 298; y: 88; text: "DO 2.8"; font.pixelSize: 8; color: "#4A9EFF" }
            Text { x: 298; y: 100; text: "MLSS 3500"; font.pixelSize: 8; color: "#FFA726" }

            // Sedimentation tank
            Rectangle {
                x: 398; y: 48; width: 70; height: 36; radius: 6
                color: "#4a3a5a"
                border.width: 1; border.color: "#7a5a8a"
                Text { anchors.centerIn: parent; text: "二沉池"; font.pixelSize: 10; color: "#FFFFFF"; font.bold: true }
            }
            Text { x: 408; y: 88; text: "出水浊度 3.5"; font.pixelSize: 8; color: "#81C784" }

            // Disinfection
            Rectangle {
                x: 488; y: 48; width: 60; height: 36; radius: 6
                color: "#2a5a3a"
                border.width: 1; border.color: "#4a9a5a"
                Text { anchors.centerIn: parent; text: "消毒"; font.pixelSize: 10; color: "#FFFFFF"; font.bold: true }
            }
            Text { x: 493; y: 88; text: "余氯 0.85"; font.pixelSize: 8; color: "#4CAF50" }

            // Sludge return line
            Rectangle {
                x: 330; y: 130; width: 130; height: 18; radius: 3
                color: "#3a2a1a"
                border.width: 1; border.color: "#6a4a3a"
                Text { anchors.centerIn: parent; text: "污泥回流  R=80%"; font.pixelSize: 8; color: "#CE93D8" }
            }

            // PAC dosing
            Rectangle {
                x: 330; y: 152; width: 130; height: 18; radius: 3
                color: "#2a3a1a"
                border.width: 1; border.color: "#5a6a3a"
                Text { anchors.centerIn: parent; text: "PAC 投加 800 L/h"; font.pixelSize: 8; color: "#81C784" }
            }
        }

        // ── Water quality parameters at key stages ──
        HyPanel {
            x: 30; y: 248
            width: 580; height: 110
            title: "关键水质参数"
            statusState: 0

            Column {
                x: 15; y: 35; spacing: 4

                // Header
                Row {
                    spacing: 30
                    Text { text: "参数"; font.pixelSize: 9; color: "#9E9E9E"; width: 60 }
                    Text { text: "进水"; font.pixelSize: 9; color: "#9E9E9E"; width: 70 }
                    Text { text: "生化池"; font.pixelSize: 9; color: "#9E9E9E"; width: 70 }
                    Text { text: "出水"; font.pixelSize: 9; color: "#9E9E9E"; width: 70 }
                    Text { text: "去除率"; font.pixelSize: 9; color: "#9E9E9E"; width: 60 }
                    Text { text: "标准"; font.pixelSize: 9; color: "#9E9E9E"; width: 50 }
                }
                Rectangle { width: 550; height: 1; color: "#2a3a55" }

                Row {
                    spacing: 30
                    Text { text: "COD"; font.pixelSize: 9; color: "#E0E0E0"; width: 60 }
                    Text { text: "85 mg/L"; font.pixelSize: 9; color: "#FF6B4A"; width: 70 }
                    Text { text: "42 mg/L"; font.pixelSize: 9; color: "#FFA726"; width: 70 }
                    Text { text: "18.5 mg/L"; font.pixelSize: 9; color: "#4CAF50"; width: 70 }
                    Text { text: "78%"; font.pixelSize: 9; color: "#81C784"; width: 60 }
                    Text { text: "≤50"; font.pixelSize: 9; color: "#616161"; width: 50 }
                }
                Row {
                    spacing: 30
                    Text { text: "NH₃-N"; font.pixelSize: 9; color: "#E0E0E0"; width: 60 }
                    Text { text: "18.5 mg/L"; font.pixelSize: 9; color: "#FF6B4A"; width: 70 }
                    Text { text: "3.2 mg/L"; font.pixelSize: 9; color: "#FFA726"; width: 70 }
                    Text { text: "1.2 mg/L"; font.pixelSize: 9; color: "#4CAF50"; width: 70 }
                    Text { text: "93%"; font.pixelSize: 9; color: "#81C784"; width: 60 }
                    Text { text: "≤8"; font.pixelSize: 9; color: "#616161"; width: 50 }
                }
                Row {
                    spacing: 30
                    Text { text: "TP"; font.pixelSize: 9; color: "#E0E0E0"; width: 60 }
                    Text { text: "4.2 mg/L"; font.pixelSize: 9; color: "#FF6B4A"; width: 70 }
                    Text { text: "0.8 mg/L"; font.pixelSize: 9; color: "#FFA726"; width: 70 }
                    Text { text: "0.32 mg/L"; font.pixelSize: 9; color: "#4CAF50"; width: 70 }
                    Text { text: "92%"; font.pixelSize: 9; color: "#81C784"; width: 60 }
                    Text { text: "≤0.5"; font.pixelSize: 9; color: "#616161"; width: 50 }
                }
            }
        }

        // ── Filtration status ──
        HyPanel {
            x: 30; y: 368
            width: 280; height: 100
            title: "滤池状态"
            statusState: 0

            Column {
                x: 10; y: 35; spacing: 4

                Row {
                    spacing: 8
                    Rectangle { width: 16; height: 16; radius: 3; color: "#4CAF50"
                        Text { anchors.centerIn: parent; text: "1"; font.pixelSize: 8; color: "#FFFFFF"; font.bold: true } }
                    Text { text: "滤池 #1 运行中"; font.pixelSize: 9; color: "#E0E0E0" }
                    Text { text: "流量 420 m³/h"; font.pixelSize: 9; color: "#81C784" }
                }
                Row {
                    spacing: 8
                    Rectangle { width: 16; height: 16; radius: 3; color: "#FFA726"
                        Text { anchors.centerIn: parent; text: "2"; font.pixelSize: 8; color: "#FFFFFF"; font.bold: true } }
                    Text { text: "滤池 #2 反冲洗"; font.pixelSize: 9; color: "#E0E0E0" }
                    Text { text: "压差 0.18 MPa"; font.pixelSize: 9; color: "#FFA726" }
                }
                Row {
                    spacing: 8
                    Rectangle { width: 16; height: 16; radius: 3; color: "#4A9EFF"
                        Text { anchors.centerIn: parent; text: "3"; font.pixelSize: 8; color: "#FFFFFF"; font.bold: true } }
                    Text { text: "滤池 #3 运行中"; font.pixelSize: 9; color: "#E0E0E0" }
                    Text { text: "流量 380 m³/h"; font.pixelSize: 9; color: "#81C784" }
                }
                Row {
                    spacing: 8
                    Rectangle { width: 16; height: 16; radius: 3; color: "#616161"
                        Text { anchors.centerIn: parent; text: "4"; font.pixelSize: 8; color: "#FFFFFF"; font.bold: true } }
                    Text { text: "滤池 #4 备用"; font.pixelSize: 9; color: "#E0E0E0" }
                }
            }
        }

        // ── Dosing system status ──
        HyPanel {
            x: 330; y: 368
            width: 280; height: 100
            title: "加药系统"
            statusState: 0

            Column {
                x: 10; y: 35; spacing: 6

                Row {
                    spacing: 12
                    Column {
                        spacing: 2
                        Text { text: "PAC 聚合氯化铝"; font.pixelSize: 9; color: "#9E9E9E" }
                        Row {
                            spacing: 6
                            Text { text: "800 L/h"; font.pixelSize: 10; color: "#81C784"; font.bold: true }
                            Rectangle { width: 30; height: 16; radius: 3; color: "#4CAF50"
                                Text { anchors.centerIn: parent; text: "运行"; font.pixelSize: 8; color: "#FFFFFF" } }
                        }
                    }
                    Column {
                        spacing: 2
                        Text { text: "PAM 聚丙烯酰胺"; font.pixelSize: 9; color: "#9E9E9E" }
                        Row {
                            spacing: 6
                            Text { text: "350 L/h"; font.pixelSize: 10; color: "#81C784"; font.bold: true }
                            Rectangle { width: 30; height: 16; radius: 3; color: "#4CAF50"
                                Text { anchors.centerIn: parent; text: "运行"; font.pixelSize: 8; color: "#FFFFFF" } }
                        }
                    }
                }

                Row {
                    spacing: 12
                    Column {
                        spacing: 2
                        Text { text: "次氯酸钠"; font.pixelSize: 9; color: "#9E9E9E" }
                        Row {
                            spacing: 6
                            Text { text: "280 L/h"; font.pixelSize: 10; color: "#FFA726"; font.bold: true }
                            Rectangle { width: 30; height: 16; radius: 3; color: "#FF9800"
                                Text { anchors.centerIn: parent; text: "PID"; font.pixelSize: 8; color: "#FFFFFF" } }
                        }
                    }
                    Column {
                        spacing: 2
                        Text { text: "消泡剂"; font.pixelSize: 9; color: "#9E9E9E" }
                        Row {
                            spacing: 6
                            Text { text: "0 L/h"; font.pixelSize: 10; color: "#9E9E9E"; font.bold: true }
                            Rectangle { width: 30; height: 16; radius: 3; color: "#616161"
                                Text { anchors.centerIn: parent; text: "停止"; font.pixelSize: 8; color: "#FFFFFF" } }
                        }
                    }
                }
            }
        }

        // ── Bottom: DO trend ──
        HyTrend {
            x: 30; y: 475
            width: 580; height: 90
            title: "溶解氧 DO 趋势 (生化池好氧段)"
            dataSeries: [
                {timestamp: "09:00", value: 2.5},
                {timestamp: "09:10", value: 2.7},
                {timestamp: "09:20", value: 2.8},
                {timestamp: "09:30", value: 2.6},
                {timestamp: "09:40", value: 2.9},
                {timestamp: "09:50", value: 2.8}
            ]
            currentState: 0
        }
    }

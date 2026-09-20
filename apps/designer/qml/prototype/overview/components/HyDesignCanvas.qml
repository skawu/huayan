pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../../HyPrototypeTheme.qml" as Theme

import "../../../../../common/qml/theme" as SharedTokens
Rectangle {
    property var tokens: SharedTokens.HySharedDesignTokens {}
    id: root
    color: tokens.stateBgIdle
    anchors.fill: parent

    Flickable {
        id: flick
        anchors.fill: parent
        contentWidth: canvasArea.width
        contentHeight: canvasArea.height
        clip: true
        interactive: false

        Item {
            id: canvasArea
            width: Math.max(root.width * 1.5, 1200)
            height: Math.max(root.height * 1.5, 900)

            Canvas {
                id: gridDots
                anchors.fill: parent
                antialiasing: true

                onPaint: {
                    var ctx = getContext("2d");
                    var spacing = 24;
                    var dotRadius = 1.2;
                    ctx.fillStyle = tokens.colorTextPrimary;
                    ctx.clearRect(0, 0, width, height);
                    for (var x = 0; x < width; x += spacing) {
                        for (var y = 0; y < height; y += spacing) {
                            ctx.beginPath();
                            ctx.arc(x, y, dotRadius, 0, Math.PI * 2);
                            ctx.fill();
                        }
                    }
                }
            }

            Label {
                id: titleLabel
                anchors.horizontalCenter: parent.horizontalCenter
                y: 24
                text: "\u4e3b\u753b\u9762"
                color: Theme.HyPrototypeTheme.textPrimary
                font.pixelSize: 22
                font.bold: true
                font.family: Theme.HyPrototypeTheme.headingFont
            }

            Rectangle {
                id: panelPlc1
                x: 120
                y: 110
                width: 220
                height: 160
                radius: Theme.HyPrototypeTheme.radiusMd
                color: Theme.HyPrototypeTheme.panelLight
                border.width: 1
                border.color: Theme.HyPrototypeTheme.borderLight

                ColumnLayout {
                    anchors.centerIn: parent
                    spacing: 6
                    Label {
                        Layout.alignment: Qt.AlignHCenter
                        text: "PLC-01"
                        font.bold: true
                        font.pixelSize: 14
                        font.family: Theme.HyPrototypeTheme.headingFont
                        color: Theme.HyPrototypeTheme.textPrimary
                    }
                    Label {
                        Layout.alignment: Qt.AlignHCenter
                        text: "\u8fd0\u884c\u4e2d"
                        font.pixelSize: 12
                        color: Theme.HyPrototypeTheme.success
                    }
                    Label {
                        Layout.alignment: Qt.AlignHCenter
                        text: "DI: 24  DO: 16"
                        font.pixelSize: 11
                        color: Theme.HyPrototypeTheme.textSecondary
                    }
                }
            }

            Rectangle {
                id: panelPlc2
                x: 480
                y: 110
                width: 220
                height: 160
                radius: Theme.HyPrototypeTheme.radiusMd
                color: Theme.HyPrototypeTheme.panelLight
                border.width: 1
                border.color: Theme.HyPrototypeTheme.borderLight

                ColumnLayout {
                    anchors.centerIn: parent
                    spacing: 6
                    Label {
                        Layout.alignment: Qt.AlignHCenter
                        text: "PLC-02"
                        font.bold: true
                        font.pixelSize: 14
                        font.family: Theme.HyPrototypeTheme.headingFont
                        color: Theme.HyPrototypeTheme.textPrimary
                    }
                    Label {
                        Layout.alignment: Qt.AlignHCenter
                        text: "\u6682\u505c"
                        font.pixelSize: 12
                        color: Theme.HyPrototypeTheme.warning
                    }
                    Label {
                        Layout.alignment: Qt.AlignHCenter
                        text: "DI: 12  DO: 8"
                        font.pixelSize: 11
                        color: Theme.HyPrototypeTheme.textSecondary
                    }
                }
            }

            Rectangle {
                id: panelHmi
                x: 840
                y: 110
                width: 220
                height: 160
                radius: Theme.HyPrototypeTheme.radiusMd
                color: Theme.HyPrototypeTheme.panelLight
                border.width: 1
                border.color: Theme.HyPrototypeTheme.borderLight

                ColumnLayout {
                    anchors.centerIn: parent
                    spacing: 6
                    Label {
                        Layout.alignment: Qt.AlignHCenter
                        text: "HMI-01"
                        font.bold: true
                        font.pixelSize: 14
                        font.family: Theme.HyPrototypeTheme.headingFont
                        color: Theme.HyPrototypeTheme.textPrimary
                    }
                    Label {
                        Layout.alignment: Qt.AlignHCenter
                        text: "\u5728\u7ebf"
                        font.pixelSize: 12
                        color: Theme.HyPrototypeTheme.success
                    }
                    Label {
                        Layout.alignment: Qt.AlignHCenter
                        text: "192.168.1.100"
                        font.pixelSize: 11
                        color: Theme.HyPrototypeTheme.textSecondary
                    }
                }
            }

            Rectangle {
                id: gaugeTemp
                x: 160
                y: 380
                width: 120
                height: 120
                radius: 60
                color: Theme.HyPrototypeTheme.panelLight
                border.width: 2
                border.color: Theme.HyPrototypeTheme.primaryBlue

                ColumnLayout {
                    anchors.centerIn: parent
                    spacing: 2
                    Label {
                        Layout.alignment: Qt.AlignHCenter
                        text: "\u6e29\u5ea6"
                        font.pixelSize: 11
                        color: Theme.HyPrototypeTheme.textSecondary
                    }
                    Label {
                        Layout.alignment: Qt.AlignHCenter
                        text: "78.5\u00b0C"
                        font.bold: true
                        font.pixelSize: 16
                        font.family: Theme.HyPrototypeTheme.monoFont
                        color: Theme.HyPrototypeTheme.textPrimary
                    }
                }
            }

            Rectangle {
                id: gaugePressure
                x: 520
                y: 380
                width: 120
                height: 120
                radius: 60
                color: Theme.HyPrototypeTheme.panelLight
                border.width: 2
                border.color: Theme.HyPrototypeTheme.dangerRed

                ColumnLayout {
                    anchors.centerIn: parent
                    spacing: 2
                    Label {
                        Layout.alignment: Qt.AlignHCenter
                        text: "\u538b\u529b"
                        font.pixelSize: 11
                        color: Theme.HyPrototypeTheme.textSecondary
                    }
                    Label {
                        Layout.alignment: Qt.AlignHCenter
                        text: "4.2 MPa"
                        font.bold: true
                        font.pixelSize: 16
                        font.family: Theme.HyPrototypeTheme.monoFont
                        color: Theme.HyPrototypeTheme.textPrimary
                    }
                }
            }

            Canvas {
                id: connections
                anchors.fill: parent
                antialiasing: true
                z: -1

                onPaint: {
                    var ctx = getContext("2d");
                    ctx.clearRect(0, 0, width, height);
                    ctx.strokeStyle = tokens.pageTextMutedAlt;
                    ctx.lineWidth = 1.5;

                    var pairs = [
                        [panelPlc1, panelPlc2],
                        [panelPlc2, panelHmi],
                        [panelPlc1, gaugeTemp],
                        [panelPlc2, gaugePressure]
                    ];
                    for (var i = 0; i < pairs.length; i++) {
                        var a = pairs[i][0];
                        var b = pairs[i][1];
                        var x1 = a.x + a.width / 2;
                        var y1 = a.y + a.height;
                        var x2 = b.x + b.width / 2;
                        var y2 = b.y;
                        ctx.beginPath();
                        ctx.moveTo(x1, y1);
                        var cpx = (x1 + x2) / 2;
                        var cpy = (y1 + y2) / 2;
                        ctx.bezierCurveTo(cpx, y1 + 20, cpx, y2 - 20, x2, y2);
                        ctx.stroke();
                    }

                    for (var j = 0; j < pairs.length; j++) {
                        var src = pairs[j][0];
                        var dst = pairs[j][1];
                        var sx = src.x + src.width / 2;
                        var sy = src.y + src.height;
                        var dx = dst.x + dst.width / 2;
                        var dy = dst.y;
                        var angle = Math.atan2(dy - sy, dx - sx);
                        ctx.fillStyle = tokens.pageTextMutedAlt;
                        ctx.beginPath();
                        ctx.arc(dx, dy, 4, 0, Math.PI * 2);
                        ctx.fill();
                    }
                }
            }
        }
    }
}

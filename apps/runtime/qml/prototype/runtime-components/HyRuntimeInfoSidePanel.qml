pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../../../../designer/qml/prototype"

Rectangle {
    id: root
    Layout.preferredWidth: 340
    Layout.fillHeight: true
    color: HyPrototypeTheme.bgNav
    border.width: 1
    border.color: HyPrototypeTheme.border

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: HyPrototypeTheme.marginPage
        spacing: HyPrototypeTheme.spacingSm

        InfoPanel { title: "设备详情"; body: "当前设备：1#皮带机\n状态：运行\n带速：2.35 m/s\n电流：56.3 A\n控制权限：允许"; h: 150 }
        TrendPanel {}
        InfoPanel { title: "当前报警"; body: "△ 2#转载点堵塞预警\n✕ 3#皮带停机\n△ 水泵压力低限\n△ 摄像头2离线\n△ 煤仓料位高限"; h: 150 }
        VideoPanel {}
        Item { Layout.fillHeight: true }
    }

    component InfoPanel: Rectangle {
        property string title: ""; property string body: ""; property int h: 120
        Layout.fillWidth: true; Layout.preferredHeight: h
        radius: HyPrototypeTheme.radiusMd; color: HyPrototypeTheme.panel
        border.width: 1; border.color: HyPrototypeTheme.border
        Text { x: 12; y: 10; text: title; color: HyPrototypeTheme.ink; font.pixelSize: 15; font.bold: true; font.family: HyPrototypeTheme.headingFont }
        Text { x: 12; y: 38; width: parent.width - 24; text: body; color: HyPrototypeTheme.muted; font.pixelSize: 12; font.family: HyPrototypeTheme.bodyFont; wrapMode: Text.WordWrap; lineHeight: 1.15 }
    }

    component TrendPanel: Rectangle {
        Layout.fillWidth: true; Layout.preferredHeight: 170
        radius: HyPrototypeTheme.radiusMd; color: HyPrototypeTheme.panel
        border.width: 1; border.color: HyPrototypeTheme.border
        Text { x: 12; y: 10; text: "实时趋势"; color: HyPrototypeTheme.ink; font.pixelSize: 15; font.bold: true; font.family: HyPrototypeTheme.headingFont }
        Canvas { x: 18; y: 50; width: parent.width - 36; height: 90
            onPaint: {
                var ctx = getContext("2d"); ctx.clearRect(0,0,width,height)
                ctx.strokeStyle = HyPrototypeTheme.border
                for (var i=0;i<5;i++){ctx.beginPath();ctx.moveTo(0,i*20);ctx.lineTo(width,i*20);ctx.stroke()}
                ctx.strokeStyle = HyPrototypeTheme.highlight; ctx.lineWidth = 2; ctx.beginPath()
                ctx.moveTo(0,70);ctx.lineTo(50,54);ctx.lineTo(100,60);ctx.lineTo(150,38);ctx.lineTo(210,44);ctx.lineTo(width,28);ctx.stroke()
            }
        }
    }

    component VideoPanel: Rectangle {
        Layout.fillWidth: true; Layout.preferredHeight: 160
        radius: HyPrototypeTheme.radiusMd; color: HyPrototypeTheme.panel
        border.width: 1; border.color: HyPrototypeTheme.border
        Text { x: 12; y: 10; text: "联动视频"; color: HyPrototypeTheme.ink; font.pixelSize: 15; font.bold: true; font.family: HyPrototypeTheme.headingFont }
        Rectangle { x: 16; y: 42; width: parent.width - 32; height: 94; radius: HyPrototypeTheme.radiusSm; color: HyPrototypeTheme.bgDarker; border.width: 1; border.color: "#345f80"
            Text { anchors.centerIn: parent; text: "Camera101  1#皮带机头"; color: HyPrototypeTheme.highlight; font.pixelSize: 13; font.family: HyPrototypeTheme.monoFont }
        }
    }
}

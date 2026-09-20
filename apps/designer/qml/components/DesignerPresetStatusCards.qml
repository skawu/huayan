import QtQuick 2.15
import QtQuick.Layouts 1.15

import "../../../common/qml/theme" as SharedTokens
ColumnLayout {
    property var tokens: SharedTokens.HySharedDesignTokens {}
    id: root

    property string pageTemplateKey: ""
    property string selectedLibrarySourceType: ""
    property color inkColor: tokens.pageTextPrimary
    property color mutedInkColor: tokens.pageTextSecondary
    property color panelColor: tokens.shadowColorBase
    property color borderColor: tokens.colorBorder
    property string headingFontFamily: "Microsoft YaHei UI"
    property string bodyFontFamily: "Microsoft YaHei UI"

    Layout.fillWidth: true
    spacing: 6

    Rectangle {
        visible: root.pageTemplateKey === "video-p0"
        Layout.fillWidth: true
        implicitHeight: 54
        radius: 10
        color: root.panelColor
        border.width: 1
        border.color: root.borderColor

        Column {
            anchors.fill: parent
            anchors.margins: 8
            spacing: 3

            Text {
                text: "Assembly Order"
                color: root.inkColor
                font.pixelSize: 10
                font.bold: true
                font.family: root.headingFontFamily
            }

            Text {
                text: "1 Header  2 Video Wall  3 Operations Rail  4 Joint Monitor Band"
                color: root.mutedInkColor
                font.pixelSize: 9
                wrapMode: Text.WordWrap
                width: parent.width
                font.family: root.bodyFontFamily
            }
        }
    }

    Rectangle {
        visible: root.pageTemplateKey === "overview-p0"
        Layout.fillWidth: true
        implicitHeight: 54
        radius: 10
        color: root.panelColor
        border.width: 1
        border.color: root.borderColor

        Column {
            anchors.fill: parent
            anchors.margins: 8
            spacing: 3

            Text {
                text: "Assembly Order"
                color: root.inkColor
                font.pixelSize: 10
                font.bold: true
                font.family: root.headingFontFamily
            }

            Text {
                text: "1 Header  2 KPI Band  3 Main Region  4 Operations Rail  5 Operations Band"
                color: root.mutedInkColor
                font.pixelSize: 9
                wrapMode: Text.WordWrap
                width: parent.width
                font.family: root.bodyFontFamily
            }
        }
    }

    Rectangle {
        visible: root.pageTemplateKey === "process-p0"
        Layout.fillWidth: true
        implicitHeight: 54
        radius: 10
        color: root.panelColor
        border.width: 1
        border.color: root.borderColor

        Column {
            anchors.fill: parent
            anchors.margins: 8
            spacing: 3

            Text {
                text: "Assembly Order"
                color: root.inkColor
                font.pixelSize: 10
                font.bold: true
                font.family: root.headingFontFamily
            }

            Text {
                text: "1 Mainline  2 Crusher  3 Feeder/Transfer  4 Dual Silo  5 Route Notes"
                color: root.mutedInkColor
                font.pixelSize: 9
                wrapMode: Text.WordWrap
                width: parent.width
                font.family: root.bodyFontFamily
            }
        }
    }

    DesignerInfoCard {
        visible: root.pageTemplateKey === "video-p0" && root.selectedLibrarySourceType === "preset"
        implicitHeight: 62
        title: "Preset Effect"
        body: "Header = monitor command, Video Wall = main watch zone, Operations Rail = state and alarm lane, Joint Band = shift information strip"
        inkColor: root.inkColor
        mutedInkColor: root.mutedInkColor
        panelColor: root.panelColor
        borderColor: root.borderColor
    }

    DesignerInfoCard {
        visible: root.pageTemplateKey === "overview-p0" && root.selectedLibrarySourceType === "preset"
        implicitHeight: 62
        title: "Preset Effect"
        body: "Header = command context, KPI Band = top posture, Area Matrix = central overview zone, Alert Rail = dispatch and alarm lane"
        inkColor: root.inkColor
        mutedInkColor: root.mutedInkColor
        panelColor: root.panelColor
        borderColor: root.borderColor
    }

    DesignerInfoCard {
        visible: root.pageTemplateKey === "process-p0" && root.selectedLibrarySourceType === "preset"
        implicitHeight: 62
        title: "Preset Effect"
        body: "Mainline = backbone, Crusher = reduction node, Feeder/Transfer = split core, Dual Silo = reclaim block, Route Notes = operator annotation"
        inkColor: root.inkColor
        mutedInkColor: root.mutedInkColor
        panelColor: root.panelColor
        borderColor: root.borderColor
    }

    DesignerInfoCard {
        visible: root.pageTemplateKey === "video-p0"
        implicitHeight: 64
        title: "Assembly Result"
        body: "Current build path targets a ready-to-refine P0 video skeleton with a dominant video wall, operations rail, and continuous joint monitor band."
        inkColor: root.inkColor
        mutedInkColor: root.mutedInkColor
        panelColor: root.panelColor
        borderColor: root.borderColor
    }

    DesignerInfoCard {
        visible: root.pageTemplateKey === "overview-p0"
        implicitHeight: 64
        title: "Assembly Result"
        body: "Current build path targets a freeze-ready P0 overview skeleton with a dominant command zone, priority-driven state rail, and continuous operations band."
        inkColor: root.inkColor
        mutedInkColor: root.mutedInkColor
        panelColor: root.panelColor
        borderColor: root.borderColor
    }

    DesignerInfoCard {
        visible: root.pageTemplateKey === "process-p0"
        implicitHeight: 64
        title: "Assembly Result"
        body: "Current build path targets a ready-to-refine P0 skeleton: header, mainline, crusher, feeder transfer, dual silo reclaim, and route note strip."
        inkColor: root.inkColor
        mutedInkColor: root.mutedInkColor
        panelColor: root.panelColor
        borderColor: root.borderColor
    }
}

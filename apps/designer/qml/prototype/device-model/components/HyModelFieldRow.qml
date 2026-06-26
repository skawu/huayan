pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../.."

Rectangle {
    id: root

    property string fieldName: ""
    property string displayName: ""
    property string dataType: ""
    property string rw: ""
    property string unit: ""
    property string defaultVal: ""
    property string requiredText: ""
    property bool active: false
    property bool hovered: false

    readonly property color computedBg: {
        if (root.active) return HyPrototypeTheme.rowActive
        if (root.hovered) return HyPrototypeTheme.panelSoft
        return HyPrototypeTheme.rowInactive
    }

    implicitHeight: 32
    color: computedBg
    border.width: 1
    border.color: root.active ? HyPrototypeTheme.highlight : HyPrototypeTheme.panelSoft

    HoverHandler {
        onHoveredChanged: root.hovered = hovered
    }

    Row {
        anchors.fill: parent
        anchors.leftMargin: 10
        spacing: 0

        Text { width: 150; text: root.fieldName; color: HyPrototypeTheme.ink; font.pixelSize: 12; font.family: HyPrototypeTheme.monoFont; verticalAlignment: Text.AlignVCenter; elide: Text.ElideRight }
        Text { width: 130; text: root.displayName; color: HyPrototypeTheme.ink; font.pixelSize: 12; font.family: HyPrototypeTheme.bodyFont; verticalAlignment: Text.AlignVCenter; elide: Text.ElideRight }
        Text { width: 95; text: root.dataType; color: HyPrototypeTheme.ink; font.pixelSize: 12; font.family: HyPrototypeTheme.monoFont; verticalAlignment: Text.AlignVCenter; elide: Text.ElideRight }
        Text { width: 70; text: root.rw; color: HyPrototypeTheme.ink; font.pixelSize: 12; font.family: HyPrototypeTheme.monoFont; verticalAlignment: Text.AlignVCenter; elide: Text.ElideRight }
        Text { width: 70; text: root.unit.length > 0 ? root.unit : "-"; color: HyPrototypeTheme.ink; font.pixelSize: 12; font.family: HyPrototypeTheme.monoFont; verticalAlignment: Text.AlignVCenter; elide: Text.ElideRight }
        Text { width: 90; text: root.defaultVal; color: HyPrototypeTheme.ink; font.pixelSize: 12; font.family: HyPrototypeTheme.monoFont; verticalAlignment: Text.AlignVCenter; elide: Text.ElideRight }
        Text { width: 70; text: root.requiredText; color: HyPrototypeTheme.ink; font.pixelSize: 12; font.family: HyPrototypeTheme.bodyFont; verticalAlignment: Text.AlignVCenter; elide: Text.ElideRight }
    }
}

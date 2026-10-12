import QtQuick 2.15
import QtQuick.Controls 2.15
import Huayan.Runtime.S0 1.0

// S0 Trial Bundle monitor surface (#2917 / #2908). A non-implementation target
// user loads the approved reference pump, then truthfully monitors running /
// fault / pressure / flow — driven entirely by S0TrialBundleBridge (the
// deterministic S0 monitor engine), no repo / source / hidden-JSON repair.
Item {
    id: root
    implicitWidth: 480
    implicitHeight: 360

    property alias bridge: s0Bridge

    S0TrialBundleBridge { id: s0Bridge }

    Column {
        spacing: 8
        padding: 12
        Text {
            text: "S0 Reference Pump — " + (s0Bridge.admissible ? "admitted" : "not admitted")
            font.bold: true
        }
        Text {
            text: "connection: " + (s0Bridge.connected ? "connected" : "disconnected")
        }
        Repeater {
            model: s0Bridge.metricsView
            delegate: Row {
                spacing: 8
                Text {
                    text: modelData.tagName + " = " + modelData.value
                          + " (" + modelData.quality + ")"
                }
            }
        }
    }
}

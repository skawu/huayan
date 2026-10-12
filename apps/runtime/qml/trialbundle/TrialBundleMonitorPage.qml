import QtQuick 2.15
import QtQuick.Controls 2.15

// S0 Trial Bundle monitor surface (#2917 / #2908). Consumes the wired
// `s0TrialBundle` context property (S0TrialBundleBridge, fed by the runtime
// controlled projection) so a non-implementation target user truthfully
// monitors the approved reference pump (running / fault / pressure / flow),
// with no repo / source / hidden-JSON repair.
Item {
    id: root
    implicitWidth: 480
    implicitHeight: 360

    Column {
        spacing: 8
        padding: 12
        Text {
            text: "S0 Reference Pump — " + (s0TrialBundle.admissible ? "admitted" : "not admitted")
            font.bold: true
            color: s0TrialBundle.connected ? "#16a34a" : "#9ca3af"
        }
        Text {
            text: "connection: " + (s0TrialBundle.connected ? "connected" : "disconnected")
        }
        Repeater {
            model: s0TrialBundle.metricsView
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

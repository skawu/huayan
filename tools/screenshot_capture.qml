pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../apps/designer/qml/components" as DesignerComponents
import "../apps/designer/qml/prototype" as ProtoTheme

ApplicationWindow {
    id: window
    width: 1440
    height: 900
    visible: true
    color: "#0b1320"
    title: "Screenshot Capture"

    Component.onCompleted: {
        bindingActionDialog.open()
        captureTimer.start()
    }

    Timer {
        id: captureTimer
        interval: 500
        onTriggered: {
            window.grabToImage(function(result) {
                result.saveToFile(".omo/evidence/visual-fidelity/task-20-binding-modal.png")
                Qt.quit()
            })
        }
    }

    DesignerComponents.DesignerBindingActionPrototype {
        id: bindingActionDialog
    }
}

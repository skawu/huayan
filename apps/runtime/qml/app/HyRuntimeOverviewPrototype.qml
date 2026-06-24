pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../../../designer/qml/prototype"
import "../prototype/runtime-components"

Rectangle {
    id: root
    color: HyPrototypeTheme.bgDarker

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        HyRuntimeStatusBarPanel {
            id: statusBar
            Layout.fillWidth: true
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            HyRuntimeSideNavPanel {
                id: sideNav
            }

            HyRuntimeScadaCanvas {
                id: scadaCanvas
            }

            HyRuntimeInfoSidePanel {
                id: infoPanel
            }
        }

        HyRuntimeEventLogPanel {
            id: eventLog
        }
    }
}

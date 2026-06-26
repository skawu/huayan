pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../prototype"
import "../prototype/components"
import "../prototype/point-import/components" as PImp

Rectangle {
    id: root
    color: HyPrototypeTheme.bgLight

    RowLayout {
        anchors.fill: parent
        spacing: 0

        // ── Left Sidebar (dark, 240px) ──
        HySideNavigation {
            Layout.preferredWidth: 240
            Layout.fillHeight: true
        }

        // ── Right Content Area (white background) ──
        Rectangle {
            color: HyPrototypeTheme.bgLight
            Layout.fillWidth: true
            Layout.fillHeight: true

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 16
                spacing: 12

                // Header bar with operation buttons + filter
                PImp.HyImportHeaderBar {
                    Layout.fillWidth: true
                }

                // Point preview table (fills remaining space)
                PImp.HyPointPreviewTable {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                }
            }
        }
    }
}

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../prototype"
import "../prototype/point-import/components" as PImp

Rectangle {
    id: root
    color: HyPrototypeTheme.bgDark

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: HyPrototypeTheme.marginPage
        spacing: HyPrototypeTheme.spacingSm

        PImp.HyImportHeaderBar {}

        PImp.HyStatCardRow {}

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: HyPrototypeTheme.spacingSm

            PImp.HyFieldRecognitionPanel {}

            PImp.HyPointPreviewTable {}

            PImp.HyFieldMappingPanel {}
        }
    }
}

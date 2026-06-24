pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../prototype"
import "../prototype/binding-action/components" as BAct

Rectangle {
    id: root
    color: HyPrototypeTheme.bgDark

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: HyPrototypeTheme.marginPage
        spacing: HyPrototypeTheme.spacingSm

        BAct.HyBindingHeaderBar {}

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: HyPrototypeTheme.spacingSm

            BAct.HyObjectTreePanel {}

            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: HyPrototypeTheme.spacingSm

                BAct.HyBindingRulesTable {}

                BAct.HyActionChainPanel {}
            }

            BAct.HyRuleInspectorPanel {}
        }
    }
}

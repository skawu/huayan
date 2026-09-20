pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../../../../apps/common/qml/components/display"

import "../../theme" as Theme
Item {
    property var tokens: Theme.HyDesignTokens {}
    id: root

    property list<var> kpiModel: [
        { title: "瞬时流量", value: "1250.6", unit: "t/h", trend: "up", toneColor: tokens.pageAccentPrimary },
        { title: "累计产量", value: "12580.3", unit: "t", trend: "up", toneColor: tokens.pageSuccess },
        { title: "平均带速", value: "2.35", unit: "m/s", trend: "stable", toneColor: tokens.pageWarning },
        { title: "在线设备", value: "36/38", unit: "", trend: "stable", toneColor: tokens.pageAccentPrimary }
    ]

    RowLayout {
        anchors.fill: parent
        anchors.margins: 20
        spacing: 12

        Repeater {
            model: root.kpiModel

            delegate: HyMetricCard {
                required property var modelData

                title: modelData.title
                value: modelData.value
                unit: modelData.unit
                trend: modelData.trend
                toneColor: modelData.toneColor
                Layout.preferredWidth: 178
                Layout.preferredHeight: 86
            }
        }
    }
}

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

    // #2991 场景复核修正：本页原在壳内再渲染一套 240px 深色侧导航，与应用壳的
    // 三层导航重复（双重导航、焦点分裂）。壳已提供 IA 三层导航，页面内容区
    // 直接铺满编辑器区域。
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 12

        // Header bar with operation buttons + filter
        PImp.HyImportHeaderBar {
            Layout.fillWidth: true
        }

        // 场景开关：#2991「无点位」场景演示
        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            CheckBox {
                id: noPointsToggle
                text: "无点位演示"
                font.pixelSize: 11
                checked: false
                onToggled: pointTable.showEmpty = checked
            }
            Text {
                Layout.fillWidth: true
                text: "开启后展示空态与修复指引（不用空白表格冒充有数据）。"
                color: HyPrototypeTheme.textSecondary
                font.family: HyPrototypeTheme.bodyFont
                font.pixelSize: 10
            }
        }

        // Point preview table (fills remaining space)
        PImp.HyPointPreviewTable {
            id: pointTable
            Layout.fillWidth: true
            Layout.fillHeight: true
        }
    }
}

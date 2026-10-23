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

    // #1177 U2：接收 Shell 的共享选中身份与绑定表，使 P11 选中对象 = 此处绑定目标。
    property string selectedObjectId: ""
    property var objectBindings: ({})
    property var currentBindings: []
    // #1177 U4：接收 Shell 的隔离模拟预览开关（边界在顶栏角标统一标注）。
    property bool simulationPreviewEnabled: false
    // #1177 U4 可诊断性：点位可用性变化回调（壳据此清空/恢复 tagCatalog，模拟数据源被移除）。
    property var onPointsAvailabilityChanged: null

    function refreshBindings() {
        root.currentBindings = (root.objectBindings && root.objectBindings[root.selectedObjectId])
            ? root.objectBindings[root.selectedObjectId].slice() : []
    }
    onSelectedObjectIdChanged: root.refreshBindings()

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
                onToggled: {
                    pointTable.showEmpty = checked
                    if (root.onPointsAvailabilityChanged) root.onPointsAvailabilityChanged(!checked)
                }
            }
            Text {
                Layout.fillWidth: true
                text: "开启后展示空态与修复指引（不用空白表格冒充有数据）。"
                color: HyPrototypeTheme.textSecondary
                font.family: HyPrototypeTheme.bodyFont
                font.pixelSize: 10
            }
        }

        // #1177 U2：选中对象 Tag 绑定卡——P11 选中的画布对象身份即此处绑定目标，
        // 证明跨页共享同一 objectId（P12 插入 → P11 编辑 → P14 绑定）。
        Rectangle {
            Layout.fillWidth: true
            radius: 10
            color: HyPrototypeTheme.bgLight
            border.width: 1
            border.color: HyPrototypeTheme.textSecondary
            Layout.preferredHeight: 140

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 12
                spacing: 6

                Text {
                    text: selectedObjectId ? ("选中对象：" + selectedObjectId) : "未选中对象（先在 P11 选择画布控件，再回来此处绑定 Tag）"
                    color: HyPrototypeTheme.textPrimary
                    font.family: HyPrototypeTheme.bodyFont
                    font.pixelSize: 12
                    font.bold: true
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 6

                    TextField {
                        id: tagInput
                        Layout.fillWidth: true
                        implicitHeight: 30
                        placeholderText: "点表 / Tag 名（如 pump.current）"
                        color: HyPrototypeTheme.textPrimary
                        font.family: HyPrototypeTheme.bodyFont
                        font.pixelSize: 12
                        background: Rectangle { radius: 6; color: HyPrototypeTheme.bgDeep; border.width: 1; border.color: HyPrototypeTheme.textSecondary }
                    }

                    Button {
                        text: "绑定到选中对象"
                        enabled: selectedObjectId !== ""
                        onClicked: {
                            if (!selectedObjectId || !tagInput.text) return
                            if (!objectBindings[selectedObjectId]) objectBindings[selectedObjectId] = []
                            objectBindings[selectedObjectId].push(tagInput.text)
                            root.refreshBindings()
                            tagInput.text = ""
                        }
                    }
                }

                Text {
                    Layout.fillWidth: true
                    text: "已绑定：" + (currentBindings.length ? currentBindings.join("，") : "（无）")
                    color: HyPrototypeTheme.textSecondary
                    font.family: HyPrototypeTheme.bodyFont
                    font.pixelSize: 11
                    wrapMode: Text.WordWrap
                }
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

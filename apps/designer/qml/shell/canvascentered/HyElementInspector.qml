pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Huayan.DesignSystem 1.0

Rectangle {
    id: root
    required property var context
    color: HyTokens.surfacePanel
    readonly property var item: context.selectedItem
    readonly property var identity: context.selectedIdentity
    readonly property string objectLabel: identity ? identity.explicit.label : ""
    readonly property string memberLabel: identity ? identity.member.label : ""
    readonly property string assetLabel: identity ? identity.asset.label : ""
    readonly property string conflictLabel: identity && identity.member.conflicts.length
        ? "同属性存在两类来源：" + identity.member.conflicts.join("、") : ""
    readonly property var sections: !item || !identity ? [] : [
        {title: "身份", fields: [
            {name: "图元标识", value: String(item.id)},
            {name: "类型", value: String(item.type || "未定义")},
            {name: "对象投影", value: objectLabel},
            {name: "成员表现", value: memberLabel},
            {name: "资产引用", value: assetLabel}
        ].concat(identity.legacyAssetRef ? [{name:"旧资产引用",value:identity.legacyAssetRef}] : [])
         .concat(conflictLabel ? [{name:"来源冲突",value:conflictLabel,warning:true}] : [])},
        {title: "几何 · 画布坐标", fields: [
            {name: "X", value: String(item.x)}, {name:"Y", value: String(item.y)},
            {name:"宽度", value: String(item.width)}, {name:"高度", value: String(item.height)}
        ]}
    ]
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: HyTokens.spaceSm
        spacing: HyTokens.spaceSm
        Label { text: "属性检查器"; font.bold: true; color: HyTokens.textPrimary; font.pixelSize: HyTokens.fontSizePanelTitle }
        Label { Layout.fillWidth: true; text: root.item ? root.context.displayItemTitle(root.item)
             : (root.context.selection.identityKind === "multiple" ? "已选择多个图元" : "未选择图元")
             ; font.bold: true; font.pixelSize: HyTokens.fontSizePanelTitle; color: HyTokens.textPrimary; wrapMode: Text.Wrap }
        Label { Layout.fillWidth: true; objectName:"a1InspectorContext"; text: root.item ? "只读 · 当前画布图元" : "在画布或工程树中选择图元"; color: HyTokens.textSecondary; wrapMode: Text.Wrap }
        Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: HyTokens.borderSubtle }
        ListView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: HyTokens.spaceMd
            model: root.sections
            ScrollBar.vertical: ScrollBar {}
            delegate: ColumnLayout {
                id: group
                required property var modelData
                width: ListView.view.width - HyTokens.spaceSm
                spacing: 2
                Label {
                    Layout.fillWidth: true
                    text: group.modelData.title
                    font.bold: true
                    color: HyTokens.textPrimary
                    font.pixelSize: HyTokens.fontSizeControl
                }
                Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: HyTokens.borderSubtle }
                Repeater {
                    model: group.modelData.fields
                    delegate: RowLayout {
                        required property var modelData
                        Layout.fillWidth: true
                        spacing: HyTokens.spaceSm
                        Label { Layout.preferredWidth: 66; text: modelData.name; color: HyTokens.textSecondary; font.pixelSize: HyTokens.fontSizeControl }
                        Label { Layout.fillWidth: true; text: modelData.value; color: modelData.warning ? HyTokens.stateWarning : HyTokens.textPrimary; wrapMode: Text.WrapAnywhere; font.pixelSize: HyTokens.fontSizeBody }
                    }
                }
            }
        }
        Label { Layout.fillWidth: true; text: "通过画布拖动修改位置。参数、数据和业务表单尚未开放。"; wrapMode: Text.Wrap; color: HyTokens.textSecondary; font.pixelSize: HyTokens.fontSizeCaption }
    }
}

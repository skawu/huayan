pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Huayan.DesignSystem 1.0

Rectangle {
    id: root

    // 本组件仅发出用户意图；工程事实写入由宿主壳执行。
    signal newPointRequested()
    property int pointCount: 0

    Layout.fillWidth: true
    implicitHeight: Math.max(80, content.implicitHeight + 24)
    color: HyTokens.surfacePanel
    border.width: 1
    border.color: HyTokens.borderSubtleLight

    ColumnLayout {
        id: content
        anchors.fill: parent
        anchors.margins: 12
        spacing: 8

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Label {
                Layout.fillWidth: true
                text: "点位定义（" + root.pointCount + "）"
                color: HyTokens.textPrimary
                font.pixelSize: 18
                font.bold: true
                font.family: HyTokens.fontFamily
                elide: Text.ElideRight
            }

            HyButton {
                objectName: "pointManagerNewPointButton"
                text: "新建点位"
                Accessible.role: Accessible.Button
                Accessible.name: text
                Accessible.onPressAction: root.newPointRequested()
                onClicked: root.newPointRequested()
            }
        }

        // 当前工程只支持新增点位和既有码绑定命令。未实现的文件导入、删除、
        // 按类型/分类筛选、名称/编号搜索不应伪装成可操作控件。
        Label {
            objectName: "pointManagerUnsupportedCommandsNotice"
            Layout.fillWidth: true
            text: "当前版本暂不支持从文件导入、删除所选点位及筛选/查询。"
            wrapMode: Text.WordWrap
            color: HyTokens.textSecondary
            font.pixelSize: HyTokens.fontSizeCaption
            font.family: HyTokens.fontFamily
            Accessible.role: Accessible.StaticText
            Accessible.name: text
        }
    }
}

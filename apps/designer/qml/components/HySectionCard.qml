pragma ComponentBehavior: Bound

// 统一内容分组卡片：Designer 各工作区的表单/列表分区共用同一视觉与间距规则。
// 标题与说明由属性提供；使用方直接写在卡片内的子项进入内容列，按自然高度伸展，
// 避免固定高度造成的空白或裁切。取色/圆角/间距全部来自 HyTokens。
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Huayan.DesignSystem 1.0

Item {
    id: root

    property string title: ""
    property string subtitle: ""
    default property alias contentData: cardBody.data

    implicitWidth: 320
    // 由内容列的自然高度驱动父布局，避免固定高度造成空白或裁切。
    implicitHeight: cardBody.implicitHeight + HyTokens.spaceMd * 2

    Rectangle {
        anchors.fill: parent
        radius: HyTokens.radiusMd
        color: HyTokens.surfacePanelAlt
        border.width: 1
        border.color: HyTokens.borderSubtle
    }

    ColumnLayout {
        id: cardBody
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: HyTokens.spaceMd
        spacing: HyTokens.spaceSm

        Label {
            visible: root.title.length > 0
            text: root.title
            color: HyTokens.textPrimary
            font.pixelSize: HyTokens.fontSizePanelTitle
            font.bold: true
            font.family: HyTokens.fontFamily
        }
        Label {
            visible: root.subtitle.length > 0
            Layout.fillWidth: true
            text: root.subtitle
            color: HyTokens.textSecondary
            font.pixelSize: HyTokens.fontSizeCaption
            font.family: HyTokens.fontFamily
            wrapMode: Text.WordWrap
        }
    }
}

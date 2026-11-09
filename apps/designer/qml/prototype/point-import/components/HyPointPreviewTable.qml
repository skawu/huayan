pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../.."

Rectangle {
    id: root
    Layout.fillWidth: true
    Layout.fillHeight: true
    color: HyPrototypeTheme.bgLight
    border.width: 1
    border.color: HyPrototypeTheme.borderLight

    // 场景开关：#2991「无点位」场景——开启后隐藏数据行并显示空态。
    property bool showEmpty: false
    // #1177：真实工程点位定义（content.data.tags 投影），由宿主注入。
    property var rows: []
    readonly property var mappedRows: (function () {
        const out = []
        const src = root.rows
        if (!src || typeof src.length !== "number") return out
        for (let i = 0; i < src.length; ++i) {
            const t = src[i] || {}
            out.push({
                device: "工程点位",
                name: String(t.name || ""),
                desc: String(t.description || ""),
                ptype: String(t.dataType || "double"),
                proto: "—",
                addr: "—",
                unit: String(t.unit || ""),
                rw: "R",
                alarm: "无",
                act: true
            })
        }
        return out
    })()
    readonly property bool noRows: root.showEmpty || root.mappedRows.length === 0

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 10
        spacing: 6

        Label {
            text: "数据预览"
            color: HyPrototypeTheme.textPrimary
            font.pixelSize: 16
            font.bold: true
            font.family: HyPrototypeTheme.headingFont
        }

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 30
            color: HyPrototypeTheme.tableHeaderBg
            border.width: 1
            border.color: HyPrototypeTheme.borderLight

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 8
                spacing: 0

                HeaderCell { text: "序号"; Layout.preferredWidth: 46 }
                HeaderCell { text: "设备"; Layout.preferredWidth: 80 }
                HeaderCell { text: "点位编号"; Layout.preferredWidth: 100 }
                HeaderCell { text: "描述"; Layout.fillWidth: true }
                HeaderCell { text: "数据类型"; Layout.preferredWidth: 72 }
                HeaderCell { text: "协议"; Layout.preferredWidth: 72 }
                HeaderCell { text: "地址"; Layout.preferredWidth: 80 }
                HeaderCell { text: "单位"; Layout.preferredWidth: 48 }
                HeaderCell { text: "读写"; Layout.preferredWidth: 52 }
                HeaderCell { text: "告警"; Layout.preferredWidth: 52 }
                HeaderCell { text: "操作"; Layout.preferredWidth: 72 }
            }
        }

        ListView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 1
            visible: !root.noRows

            model: root.mappedRows

            delegate: HyPointPreviewRow {
                required property int index
                required property var modelData

                rowIndex: index
                device: modelData.device
                name: modelData.name
                desc: modelData.desc
                type: modelData.ptype
                proto: modelData.proto
                addr: modelData.addr
                unit: modelData.unit
                rw: modelData.rw
                alarm: modelData.alarm
                active: modelData.act
            }
        }

        // 空态（无点位场景 / 尚未定义点位）：明确指引，不用空白表格或 mock 冒充有数据。
        ColumnLayout {
            visible: root.noRows
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 8
            Item { Layout.fillHeight: true }
            Text {
                Layout.alignment: Qt.AlignHCenter
                text: "尚未定义点位"
                color: HyPrototypeTheme.textPrimary
                font.family: HyPrototypeTheme.headingFont
                font.pixelSize: 15
                font.bold: true
            }
            Text {
                Layout.alignment: Qt.AlignHCenter
                Layout.maximumWidth: 460
                horizontalAlignment: Text.AlignHCenter
                text: "点击上方「新建点位」创建设计态点位定义，保存后写入工程文件。此处不连接设备、不产生实时值；空点位集不会写入任何默认值。"
                color: HyPrototypeTheme.textSecondary
                font.family: HyPrototypeTheme.bodyFont
                font.pixelSize: 12
                wrapMode: Text.WordWrap
            }
            Item { Layout.fillHeight: true }
        }

        component HeaderCell: Text {
            text: ""
            color: HyPrototypeTheme.textSecondary
            font.pixelSize: 11
            font.bold: true
            font.family: HyPrototypeTheme.bodyFont
            verticalAlignment: Text.AlignVCenter
        }
    }
}

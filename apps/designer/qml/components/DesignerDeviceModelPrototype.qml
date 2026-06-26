pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../prototype"

Rectangle {
    id: root
    color: HyPrototypeTheme.bgLight

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 10
        spacing: 8

        // ── 顶部工具条 ──
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 50
            color: HyPrototypeTheme.panelLight
            border.width: 1
            border.color: HyPrototypeTheme.borderLight
            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 14
                anchors.rightMargin: 14
                spacing: 10
                Label {
                    text: "设备模型编辑器"
                    color: HyPrototypeTheme.textPrimary
                    font.pixelSize: 20
                    font.bold: true
                    font.family: HyPrototypeTheme.headingFont
                }
                Label {
                    text: "皮带机模型 / BeltConveyorModel"
                    color: HyPrototypeTheme.primaryBlue
                    font.pixelSize: 13
                    font.family: HyPrototypeTheme.monoFont
                }
                Item { Layout.fillWidth: true }

                Repeater {
                    model: ["新建模型", "复制模板", "校验", "保存模型"]
                    delegate: Rectangle {
                        required property string modelData
                        implicitWidth: 86
                        implicitHeight: 30
                        radius: 5
                        color: btnHover.hovered ? HyPrototypeTheme.borderLight : HyPrototypeTheme.bgLight
                        border.width: 1
                        border.color: HyPrototypeTheme.borderLight
                        HoverHandler { id: btnHover }
                        Text {
                            anchors.centerIn: parent
                            text: modelData
                            color: HyPrototypeTheme.textPrimary
                            font.pixelSize: 12
                            font.bold: true
                            font.family: HyPrototypeTheme.bodyFont
                        }
                    }
                }
            }
        }

        // ── 两栏主体：左表 + 右属性面板 ──
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 8

            // ═══ 左栏：设备表格 ═══
            Rectangle {
                id: tablePanel
                Layout.preferredWidth: 420
                Layout.fillHeight: true
                color: HyPrototypeTheme.panelLight
                border.width: 1
                border.color: HyPrototypeTheme.borderLight

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 10
                    spacing: 0

                    Label {
                        text: "设备模型"
                        color: HyPrototypeTheme.textPrimary
                        font.pixelSize: 16
                        font.bold: true
                        font.family: HyPrototypeTheme.headingFont
                        Layout.bottomMargin: 8
                    }

                    // 表头
                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 36
                        color: HyPrototypeTheme.tableHeaderBg
                        border.width: 1
                        border.color: HyPrototypeTheme.borderLight
                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 8
                            anchors.rightMargin: 8
                            spacing: 0
                            TableHeaderCell { Layout.preferredWidth: 46; text: "序号" }
                            TableHeaderCell { Layout.fillWidth: true; text: "设备名称" }
                            TableHeaderCell { Layout.preferredWidth: 92; text: "设备类型" }
                            TableHeaderCell { Layout.preferredWidth: 80; text: "所属区域" }
                            TableHeaderCell { Layout.preferredWidth: 56; text: "状态" }
                        }
                    }

                    // 表体
                    ListView {
                        id: deviceTable
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        spacing: 0
                        model: ListModel {
                            ListElement { devSeq: "1"; devName: "主皮带机"; devType: "带式输送机"; devArea: "主运巷"; devStatus: "运行" }
                            ListElement { devSeq: "2"; devName: "转载点A"; devType: "转载机"; devArea: "转载区"; devStatus: "运行" }
                            ListElement { devSeq: "3"; devName: "煤仓1号"; devType: "煤仓"; devArea: "储煤区"; devStatus: "停止" }
                            ListElement { devSeq: "4"; devName: "水泵01"; devType: "水泵"; devArea: "排水区"; devStatus: "运行" }
                            ListElement { devSeq: "5"; devName: "摄像头CCTV1"; devType: "监控设备"; devArea: "主运巷"; devStatus: "故障" }
                            ListElement { devSeq: "6"; devName: "转载点B"; devType: "转载机"; devArea: "转载区"; devStatus: "运行" }
                            ListElement { devSeq: "7"; devName: "排水泵站"; devType: "水泵"; devArea: "排水区"; devStatus: "停止" }
                            ListElement { devSeq: "8"; devName: "给煤机01"; devType: "给煤机"; devArea: "储煤区"; devStatus: "运行" }
                        }

                        delegate: Rectangle {
                            id: rowBg
                            required property string devSeq
                            required property string devName
                            required property string devType
                            required property string devArea
                            required property string devStatus

                            width: deviceTable.width
                            implicitHeight: 34
                            color: {
                                if (rowHover.hovered) return HyPrototypeTheme.tableRowHover
                                if (index % 2 === 1) return HyPrototypeTheme.panelLight
                                return HyPrototypeTheme.bgLight
                            }
                            HoverHandler { id: rowHover }

                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 8
                                anchors.rightMargin: 8
                                spacing: 0
                                TableCell { Layout.preferredWidth: 46; text: devSeq; color: HyPrototypeTheme.textSecondary }
                                TableCell { Layout.fillWidth: true; text: devName; bold: true }
                                TableCell { Layout.preferredWidth: 92; text: devType }
                                TableCell { Layout.preferredWidth: 80; text: devArea; color: HyPrototypeTheme.textSecondary }
                                Rectangle {
                                    Layout.preferredWidth: 56
                                    implicitHeight: 34
                                    color: "transparent"
                                    Text {
                                        anchors.centerIn: parent
                                        text: devStatus
                                        font.pixelSize: 12
                                        font.family: HyPrototypeTheme.bodyFont
                                        color: {
                                            if (devStatus === "运行") return "#52C41A"
                                            if (devStatus === "故障") return HyPrototypeTheme.dangerRed
                                            return HyPrototypeTheme.textSecondary
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }

            // ═══ 右栏：属性表单面板 ═══
            Rectangle {
                id: inspectorPanel
                Layout.fillWidth: true
                Layout.fillHeight: true
                color: HyPrototypeTheme.panelLight
                border.width: 1
                border.color: HyPrototypeTheme.borderLight

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 12
                    spacing: 10

                    Label {
                        text: "设备属性"
                        color: HyPrototypeTheme.textPrimary
                        font.pixelSize: 16
                        font.bold: true
                        font.family: HyPrototypeTheme.headingFont
                    }

                    // Tab 栏
                    TabBar {
                        id: tabBar
                        Layout.fillWidth: true
                        background: Rectangle {
                            color: "transparent"
                            Rectangle {
                                anchors.bottom: parent.bottom
                                width: parent.width
                                height: 1
                                color: HyPrototypeTheme.borderLight
                            }
                        }

                        TabButton {
                            text: "基本信息"
                            font.pixelSize: 13
                            font.family: HyPrototypeTheme.bodyFont
                            contentItem: Text {
                                text: parent.text
                                font: parent.font
                                color: parent.checked ? HyPrototypeTheme.primaryBlue : HyPrototypeTheme.textSecondary
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                            }
                            background: Rectangle {
                                color: "transparent"
                                Rectangle {
                                    anchors.bottom: parent.bottom
                                    width: parent.width
                                    height: 2
                                    color: parent.parent.checked ? HyPrototypeTheme.primaryBlue : "transparent"
                                }
                            }
                        }
                        TabButton {
                            text: "通信参数"
                            font.pixelSize: 13
                            font.family: HyPrototypeTheme.bodyFont
                            contentItem: Text {
                                text: parent.text
                                font: parent.font
                                color: parent.checked ? HyPrototypeTheme.primaryBlue : HyPrototypeTheme.textSecondary
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                            }
                            background: Rectangle {
                                color: "transparent"
                                Rectangle {
                                    anchors.bottom: parent.bottom
                                    width: parent.width
                                    height: 2
                                    color: parent.parent.checked ? HyPrototypeTheme.primaryBlue : "transparent"
                                }
                            }
                        }
                        TabButton {
                            text: "高级配置"
                            font.pixelSize: 13
                            font.family: HyPrototypeTheme.bodyFont
                            contentItem: Text {
                                text: parent.text
                                font: parent.font
                                color: parent.checked ? HyPrototypeTheme.primaryBlue : HyPrototypeTheme.textSecondary
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                            }
                            background: Rectangle {
                                color: "transparent"
                                Rectangle {
                                    anchors.bottom: parent.bottom
                                    width: parent.width
                                    height: 2
                                    color: parent.parent.checked ? HyPrototypeTheme.primaryBlue : "transparent"
                                }
                            }
                        }
                    }

                    // Tab 内容区
                    StackLayout {
                        id: tabStack
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        currentIndex: tabBar.currentIndex

                        // ── Tab 1：基本信息 ──
                        ColumnLayout {
                            spacing: 10

                            FormRow { label: "设备名称"; value: "主皮带机" }
                            FormComboRow { label: "所属类型"; model: ["带式输送机", "转载机", "煤仓", "水泵", "给煤机", "监控设备"]; currentIndex: 0 }
                            FormComboRow { label: "厂商品牌"; model: ["西门子 Siemens", "施耐德 Schneider", "ABB", "三菱 Mitsubishi", "汇川 Inovance"]; currentIndex: 0 }
                            FormComboRow { label: "通信协议"; model: ["Modbus TCP", "OPC UA", "Profinet", "EtherNet/IP", "MQTT"]; currentIndex: 0 }

                            Rectangle { Layout.fillWidth: true; implicitHeight: 6; color: "transparent" }

                            // 启用/禁用单选按钮组
                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 10
                                Label {
                                    text: "设备状态"
                                    Layout.preferredWidth: 80
                                    color: HyPrototypeTheme.textSecondary
                                    font.pixelSize: 12
                                    font.family: HyPrototypeTheme.bodyFont
                                }
                                ButtonGroup { id: enableGroup }
                                RadioButton {
                                    text: "启用"
                                    checked: true
                                    ButtonGroup.group: enableGroup
                                    font.pixelSize: 12
                                    font.family: HyPrototypeTheme.bodyFont
                                    contentItem: Text {
                                        text: parent.text
                                        font: parent.font
                                        color: parent.checked ? HyPrototypeTheme.textPrimary : HyPrototypeTheme.textSecondary
                                        verticalAlignment: Text.AlignVCenter
                                        leftPadding: parent.indicator.width + parent.spacing
                                    }
                                    indicator: Rectangle {
                                        implicitWidth: 16; implicitHeight: 16
                                        x: parent.leftPadding
                                        y: parent.height / 2 - height / 2
                                        radius: 8
                                        border.width: 1.5
                                        border.color: parent.checked ? HyPrototypeTheme.primaryBlue : HyPrototypeTheme.borderLight
                                        color: "transparent"
                                        Rectangle {
                                            anchors.centerIn: parent
                                            width: 8; height: 8
                                            radius: 4
                                            color: parent.parent.checked ? HyPrototypeTheme.primaryBlue : "transparent"
                                        }
                                    }
                                }
                                RadioButton {
                                    text: "禁用"
                                    ButtonGroup.group: enableGroup
                                    font.pixelSize: 12
                                    font.family: HyPrototypeTheme.bodyFont
                                    contentItem: Text {
                                        text: parent.text
                                        font: parent.font
                                        color: parent.checked ? HyPrototypeTheme.textPrimary : HyPrototypeTheme.textSecondary
                                        verticalAlignment: Text.AlignVCenter
                                        leftPadding: parent.indicator.width + parent.spacing
                                    }
                                    indicator: Rectangle {
                                        implicitWidth: 16; implicitHeight: 16
                                        x: parent.leftPadding
                                        y: parent.height / 2 - height / 2
                                        radius: 8
                                        border.width: 1.5
                                        border.color: parent.checked ? HyPrototypeTheme.primaryBlue : HyPrototypeTheme.borderLight
                                        color: "transparent"
                                        Rectangle {
                                            anchors.centerIn: parent
                                            width: 8; height: 8
                                            radius: 4
                                            color: parent.parent.checked ? HyPrototypeTheme.primaryBlue : "transparent"
                                        }
                                    }
                                }
                            }

                            Item { Layout.fillHeight: true }
                        }

                        // ── Tab 2：通信参数 ──
                        ColumnLayout {
                            spacing: 10

                            FormRow { label: "IP 地址"; value: "192.168.1.100" }
                            FormRow { label: "端口号"; value: "502" }
                            FormRow { label: "超时设置"; value: "3000 ms" }
                            FormRow { label: "重试次数"; value: "3" }
                            FormRow { label: "从站地址"; value: "1" }

                            Item { Layout.fillHeight: true }
                        }

                        // ── Tab 3：高级配置 ──
                        ColumnLayout {
                            spacing: 10

                            FormComboRow { label: "采集周期"; model: ["100 ms", "500 ms", "1 s", "5 s", "10 s", "30 s"]; currentIndex: 2 }
                            FormComboRow { label: "数据格式"; model: ["Big-Endian", "Little-Endian", "BCD"]; currentIndex: 0 }
                            FormComboRow { label: "存储策略"; model: ["变化存储", "定时存储", "不存储"]; currentIndex: 0 }
                            FormRow { label: "死区值"; value: "0.01" }
                            FormRow { label: "缩放系数"; value: "1.0" }

                            Item { Layout.fillHeight: true }
                        }
                    }

                    // ── 保存 / 取消 按钮 ──
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10
                        Item { Layout.fillWidth: true }

                        Rectangle {
                            implicitWidth: 76; implicitHeight: 32
                            radius: 5
                            color: cancelBtnHover.hovered ? HyPrototypeTheme.borderLight : HyPrototypeTheme.bgLight
                            border.width: 1
                            border.color: HyPrototypeTheme.borderLight
                            HoverHandler { id: cancelBtnHover }
                            Text {
                                anchors.centerIn: parent
                                text: "取消"
                                color: HyPrototypeTheme.textPrimary
                                font.pixelSize: 13
                                font.family: HyPrototypeTheme.bodyFont
                            }
                        }

                        Rectangle {
                            implicitWidth: 76; implicitHeight: 32
                            radius: 5
                            color: saveBtnHover.hovered ? HyPrototypeTheme.primaryBlueDark : HyPrototypeTheme.primaryBlue
                            HoverHandler { id: saveBtnHover }
                            Text {
                                anchors.centerIn: parent
                                text: "保存"
                                color: "#FFFFFF"
                                font.pixelSize: 13
                                font.bold: true
                                font.family: HyPrototypeTheme.bodyFont
                            }
                        }
                    }
                }
            }
        }
    }

    // ═══════════════════════════════════════
    // 内联组件
    // ═══════════════════════════════════════

    component TableHeaderCell: Rectangle {
        property string text: ""
        color: "transparent"
        implicitHeight: 36
        Text {
            anchors.centerIn: parent
            text: parent.text
            color: HyPrototypeTheme.textSecondary
            font.pixelSize: 12
            font.bold: true
            font.family: HyPrototypeTheme.bodyFont
        }
    }

    component TableCell: Rectangle {
        property string text: ""
        property bool bold: false
        color: "transparent"
        implicitHeight: 34
        Text {
            anchors.verticalCenter: parent.verticalCenter
            anchors.left: parent.left
            text: parent.text
            color: parent.color || HyPrototypeTheme.textPrimary
            font.pixelSize: 12
            font.bold: parent.bold
            font.family: HyPrototypeTheme.bodyFont
            elide: Text.ElideRight
        }
    }

    component FormRow: RowLayout {
        property string label: ""
        property string value: ""
        Layout.fillWidth: true
        implicitHeight: 32
        spacing: 10
        Label {
            text: parent.label
            Layout.preferredWidth: 80
            color: HyPrototypeTheme.textSecondary
            font.pixelSize: 12
            font.family: HyPrototypeTheme.bodyFont
        }
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 28
            radius: 4
            color: HyPrototypeTheme.bgLight
            border.width: 1
            border.color: HyPrototypeTheme.borderLight
            Text {
                anchors.verticalCenter: parent.verticalCenter
                anchors.left: parent.left
                anchors.leftMargin: 8
                text: parent.parent.value
                color: HyPrototypeTheme.textPrimary
                font.pixelSize: 12
                font.family: HyPrototypeTheme.monoFont
            }
        }
    }

    component FormComboRow: RowLayout {
        property string label: ""
        property alias model: comboBox.model
        property alias currentIndex: comboBox.currentIndex
        Layout.fillWidth: true
        implicitHeight: 32
        spacing: 10
        Label {
            text: parent.label
            Layout.preferredWidth: 80
            color: HyPrototypeTheme.textSecondary
            font.pixelSize: 12
            font.family: HyPrototypeTheme.bodyFont
        }
        ComboBox {
            id: comboBox
            Layout.fillWidth: true
            implicitHeight: 28
            font.pixelSize: 12
            font.family: HyPrototypeTheme.bodyFont
            background: Rectangle {
                radius: 4
                color: HyPrototypeTheme.bgLight
                border.width: 1
                border.color: HyPrototypeTheme.borderLight
            }
            contentItem: Text {
                text: comboBox.displayText
                font: comboBox.font
                color: HyPrototypeTheme.textPrimary
                verticalAlignment: Text.AlignVCenter
                leftPadding: 8
            }
            indicator: Text {
                x: comboBox.width - width - 10
                y: comboBox.height / 2 - height / 2
                text: "▾"
                color: HyPrototypeTheme.textSecondary
                font.pixelSize: 10
            }
        }
    }
}

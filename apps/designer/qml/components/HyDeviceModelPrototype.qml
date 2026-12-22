pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../prototype"

import "../../../common/qml/theme" as SharedTokens
Rectangle {
    property var tokens: SharedTokens.HySharedDesignTokens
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
                                            if (devStatus === "运行") return tokens.colorSuccess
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
                            id: basicInfoTab
                            text: "基本信息"
                            font.pixelSize: 13
                            font.family: HyPrototypeTheme.bodyFont
                            contentItem: Text {
                                text: basicInfoTab.text
                                font: basicInfoTab.font
                                color: basicInfoTab.checked ? HyPrototypeTheme.primaryBlue : HyPrototypeTheme.textSecondary
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                            }
                            background: Rectangle {
                                color: "transparent"
                                Rectangle {
                                    anchors.bottom: parent.bottom
                                    width: parent.width
                                    height: 2
                                    color: basicInfoTab.checked ? HyPrototypeTheme.primaryBlue : "transparent"
                                }
                            }
                        }
                        TabButton {
                            id: ioParametersTab
                            text: "IO参数"
                            font.pixelSize: 13
                            font.family: HyPrototypeTheme.bodyFont
                            contentItem: Text {
                                text: ioParametersTab.text
                                font: ioParametersTab.font
                                color: ioParametersTab.checked ? HyPrototypeTheme.primaryBlue : HyPrototypeTheme.textSecondary
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                            }
                            background: Rectangle {
                                color: "transparent"
                                Rectangle {
                                    anchors.bottom: parent.bottom
                                    width: parent.width
                                    height: 2
                                    color: ioParametersTab.checked ? HyPrototypeTheme.primaryBlue : "transparent"
                                }
                            }
                        }
                        TabButton {
                            id: registersTab
                            text: "寄存器"
                            font.pixelSize: 13
                            font.family: HyPrototypeTheme.bodyFont
                            contentItem: Text {
                                text: registersTab.text
                                font: registersTab.font
                                color: registersTab.checked ? HyPrototypeTheme.primaryBlue : HyPrototypeTheme.textSecondary
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                            }
                            background: Rectangle {
                                color: "transparent"
                                Rectangle {
                                    anchors.bottom: parent.bottom
                                    width: parent.width
                                    height: 2
                                    color: registersTab.checked ? HyPrototypeTheme.primaryBlue : "transparent"
                                }
                            }
                        }
                        TabButton {
                            id: controlCommandsTab
                            text: "控制命令"
                            font.pixelSize: 13
                            font.family: HyPrototypeTheme.bodyFont
                            contentItem: Text {
                                text: controlCommandsTab.text
                                font: controlCommandsTab.font
                                color: controlCommandsTab.checked ? HyPrototypeTheme.primaryBlue : HyPrototypeTheme.textSecondary
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                            }
                            background: Rectangle {
                                color: "transparent"
                                Rectangle {
                                    anchors.bottom: parent.bottom
                                    width: parent.width
                                    height: 2
                                    color: controlCommandsTab.checked ? HyPrototypeTheme.primaryBlue : "transparent"
                                }
                            }
                        }
                        TabButton {
                            id: variableMappingTab
                            text: "变量映射"
                            font.pixelSize: 13
                            font.family: HyPrototypeTheme.bodyFont
                            contentItem: Text {
                                text: variableMappingTab.text
                                font: variableMappingTab.font
                                color: variableMappingTab.checked ? HyPrototypeTheme.primaryBlue : HyPrototypeTheme.textSecondary
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                            }
                            background: Rectangle {
                                color: "transparent"
                                Rectangle {
                                    anchors.bottom: parent.bottom
                                    width: parent.width
                                    height: 2
                                    color: variableMappingTab.checked ? HyPrototypeTheme.primaryBlue : "transparent"
                                }
                            }
                        }
                        TabButton {
                            id: alarmRulesTab
                            text: "告警规则"
                            font.pixelSize: 13
                            font.family: HyPrototypeTheme.bodyFont
                            contentItem: Text {
                                text: alarmRulesTab.text
                                font: alarmRulesTab.font
                                color: alarmRulesTab.checked ? HyPrototypeTheme.primaryBlue : HyPrototypeTheme.textSecondary
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                            }
                            background: Rectangle {
                                color: "transparent"
                                Rectangle {
                                    anchors.bottom: parent.bottom
                                    width: parent.width
                                    height: 2
                                    color: alarmRulesTab.checked ? HyPrototypeTheme.primaryBlue : "transparent"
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

                        // ── Tab 0：基本信息 ──
                        ColumnLayout {
                            spacing: 10

                            FormRow { label: "设备名称"; value: "主皮带机" }
                            FormComboRow { label: "设备类型"; model: ["控制器", "传感器", "执行器", "仪表"]; currentIndex: 0 }
                            FormComboRow { label: "厂商品牌"; model: ["西门子", "ABB", "施耐德", "罗克韦尔"]; currentIndex: 0 }
                            FormComboRow { label: "通信协议"; model: ["Modbus TCP", "EtherNet/IP", "PROFINET", "OPC UA"]; currentIndex: 0 }

                            Item { Layout.fillHeight: true }
                        }

                        // ── Tab 1：IO参数 ──
                        ColumnLayout {
                            spacing: 8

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
                                    TableHeaderCell { Layout.preferredWidth: 110; text: "名称" }
                                    TableHeaderCell { Layout.preferredWidth: 72; text: "地址" }
                                    TableHeaderCell { Layout.preferredWidth: 80; text: "数据类型" }
                                    TableHeaderCell { Layout.preferredWidth: 60; text: "访问" }
                                    TableHeaderCell { Layout.fillWidth: true; text: "描述" }
                                }
                            }

                            // 表体
                            ListView {
                                id: ioTable
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                clip: true
                                spacing: 0
                                model: ListModel {
                                    ListElement { ioName: "电机运行状态"; ioAddr: "40001"; ioType: "BOOL"; ioAccess: "R"; ioDesc: "主电机运行反馈" }
                                    ListElement { ioName: "皮带速度"; ioAddr: "40002"; ioType: "FLOAT"; ioAccess: "R"; ioDesc: "皮带实时速度 (m/s)" }
                                    ListElement { ioName: "电机电流"; ioAddr: "40004"; ioType: "FLOAT"; ioAccess: "R"; ioDesc: "主电机工作电流 (A)" }
                                    ListElement { ioName: "温度1"; ioAddr: "40006"; ioType: "FLOAT"; ioAccess: "R"; ioDesc: "滚筒轴承温度 (°C)" }
                                    ListElement { ioName: "急停信号"; ioAddr: "00001"; ioType: "BOOL"; ioAccess: "R"; ioDesc: "紧急停止按钮状态" }
                                    ListElement { ioName: "启停控制"; ioAddr: "00010"; ioType: "BOOL"; ioAccess: "RW"; ioDesc: "远程启动/停止控制" }
                                    ListElement { ioName: "速度设定"; ioAddr: "40010"; ioType: "FLOAT"; ioAccess: "RW"; ioDesc: "变频器频率给定" }
                                }

                                delegate: Rectangle {
                                    id: ioRowBg
                                    required property string ioName
                                    required property string ioAddr
                                    required property string ioType
                                    required property string ioAccess
                                    required property string ioDesc

                                    width: ioTable.width
                                    implicitHeight: 34
                                    color: {
                                        if (ioRowHover.hovered) return HyPrototypeTheme.tableRowHover
                                        if (index % 2 === 1) return HyPrototypeTheme.panelLight
                                        return HyPrototypeTheme.bgLight
                                    }
                                    HoverHandler { id: ioRowHover }

                                    RowLayout {
                                        anchors.fill: parent
                                        anchors.leftMargin: 8
                                        anchors.rightMargin: 8
                                        spacing: 0
                                        TableCell { Layout.preferredWidth: 110; text: ioName; bold: true }
                                        TableCell { Layout.preferredWidth: 72; text: ioAddr; color: HyPrototypeTheme.monoFont !== undefined ? HyPrototypeTheme.textSecondary : HyPrototypeTheme.textSecondary }
                                        TableCell { Layout.preferredWidth: 80; text: ioType; color: HyPrototypeTheme.primaryBlue }
                                        TableCell { Layout.preferredWidth: 60; text: ioAccess; color: HyPrototypeTheme.textSecondary }
                                        TableCell { Layout.fillWidth: true; text: ioDesc; color: HyPrototypeTheme.textSecondary }
                                    }
                                }
                            }
                        }

                        // ── Tab 2：寄存器 ──
                        ColumnLayout {
                            spacing: 10

                            FormRow { label: "寄存器地址"; value: "40001" }
                            FormComboRow { label: "数据类型"; model: ["BOOL", "INT16", "UINT16", "INT32", "FLOAT32", "STRING"]; currentIndex: 4 }
                            FormComboRow { label: "功能码"; model: ["01 线圈", "02 离散", "03 保持", "04 输入"]; currentIndex: 2 }
                            FormRow { label: "读取长度"; value: "10" }

                            Rectangle { Layout.preferredHeight: 1; Layout.fillWidth: true; color: HyPrototypeTheme.borderLight }

                            FormRow { label: "采集周期"; value: "1000 ms" }
                            FormRow { label: "重试次数"; value: "3" }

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
                                    id: deviceEnabledRadio
                                    text: "启用"
                                    checked: true
                                    ButtonGroup.group: enableGroup
                                    font.pixelSize: 12
                                    font.family: HyPrototypeTheme.bodyFont
                                    contentItem: Text {
                                        text: deviceEnabledRadio.text
                                        font: deviceEnabledRadio.font
                                        color: deviceEnabledRadio.checked ? HyPrototypeTheme.textPrimary : HyPrototypeTheme.textSecondary
                                        verticalAlignment: Text.AlignVCenter
                                        leftPadding: deviceEnabledRadio.indicator.width + deviceEnabledRadio.spacing
                                    }
                                    indicator: Rectangle {
                                        implicitWidth: 16; implicitHeight: 16
                                        x: deviceEnabledRadio.leftPadding
                                        y: parent.height / 2 - height / 2
                                        radius: 8
                                        border.width: 1.5
                                        border.color: deviceEnabledRadio.checked ? HyPrototypeTheme.primaryBlue : HyPrototypeTheme.borderLight
                                        color: "transparent"
                                        Rectangle {
                                            anchors.centerIn: parent
                                            width: 8; height: 8
                                            radius: 4
                                            color: deviceEnabledRadio.checked ? HyPrototypeTheme.primaryBlue : "transparent"
                                        }
                                    }
                                }
                                RadioButton {
                                    id: deviceDisabledRadio
                                    text: "禁用"
                                    ButtonGroup.group: enableGroup
                                    font.pixelSize: 12
                                    font.family: HyPrototypeTheme.bodyFont
                                    contentItem: Text {
                                        text: deviceDisabledRadio.text
                                        font: deviceDisabledRadio.font
                                        color: deviceDisabledRadio.checked ? HyPrototypeTheme.textPrimary : HyPrototypeTheme.textSecondary
                                        verticalAlignment: Text.AlignVCenter
                                        leftPadding: deviceDisabledRadio.indicator.width + deviceDisabledRadio.spacing
                                    }
                                    indicator: Rectangle {
                                        implicitWidth: 16; implicitHeight: 16
                                        x: deviceDisabledRadio.leftPadding
                                        y: parent.height / 2 - height / 2
                                        radius: 8
                                        border.width: 1.5
                                        border.color: deviceDisabledRadio.checked ? HyPrototypeTheme.primaryBlue : HyPrototypeTheme.borderLight
                                        color: "transparent"
                                        Rectangle {
                                            anchors.centerIn: parent
                                            width: 8; height: 8
                                            radius: 4
                                            color: deviceDisabledRadio.checked ? HyPrototypeTheme.primaryBlue : "transparent"
                                        }
                                    }
                                }
                            }

                            Item { Layout.fillHeight: true }
                        }

                        // ── Tab 3：控制命令 ──
                        ColumnLayout {
                            spacing: 10

                            FormRow { label: "命令名"; value: "启动命令" }
                            FormRow { label: "命令码"; value: "0x0001" }
                            FormRow { label: "目标地址"; value: "192.168.1.100:502" }

                            Rectangle { Layout.preferredHeight: 1; Layout.fillWidth: true; color: HyPrototypeTheme.borderLight }

                            FormRow { label: "命令名"; value: "停止命令" }
                            FormRow { label: "命令码"; value: "0x0002" }
                            FormRow { label: "目标地址"; value: "192.168.1.100:502" }

                            Rectangle { Layout.preferredHeight: 1; Layout.fillWidth: true; color: HyPrototypeTheme.borderLight }

                            FormRow { label: "命令名"; value: "急停" }
                            FormRow { label: "命令码"; value: "0x0003" }
                            FormRow { label: "目标地址"; value: "192.168.1.100:502" }

                            Item { Layout.fillHeight: true }
                        }

                        // ── Tab 4：变量映射 ──
                        ColumnLayout {
                            spacing: 10

                            FormRow { label: "变量名"; value: "motor_speed" }
                            FormRow { label: "映射地址"; value: "40002" }
                            FormComboRow { label: "数据类型"; model: ["FLOAT32", "INT16", "UINT16", "BOOL"]; currentIndex: 0 }

                            Rectangle { Layout.preferredHeight: 1; Layout.fillWidth: true; color: HyPrototypeTheme.borderLight }

                            FormRow { label: "变量名"; value: "motor_current" }
                            FormRow { label: "映射地址"; value: "40004" }
                            FormComboRow { label: "数据类型"; model: ["FLOAT32", "INT16", "UINT16", "BOOL"]; currentIndex: 0 }

                            Rectangle { Layout.preferredHeight: 1; Layout.fillWidth: true; color: HyPrototypeTheme.borderLight }

                            FormRow { label: "变量名"; value: "running_status" }
                            FormRow { label: "映射地址"; value: "40001" }
                            FormComboRow { label: "数据类型"; model: ["FLOAT32", "INT16", "UINT16", "BOOL"]; currentIndex: 3 }

                            Item { Layout.fillHeight: true }
                        }

                        // ── Tab 5：告警规则 ──
                        ColumnLayout {
                            spacing: 10

                            FormRow { label: "告警名"; value: "电机过载保护" }
                            FormRow { label: "触发条件"; value: "motor_current > 120.0" }
                            FormComboRow { label: "严重级别"; model: ["紧急", "严重", "警告", "提示"]; currentIndex: 0 }

                            Rectangle { Layout.preferredHeight: 1; Layout.fillWidth: true; color: HyPrototypeTheme.borderLight }

                            FormRow { label: "告警名"; value: "高温预警" }
                            FormRow { label: "触发条件"; value: "temp_sensor1 > 75.0" }
                            FormComboRow { label: "严重级别"; model: ["紧急", "严重", "警告", "提示"]; currentIndex: 2 }

                            Rectangle { Layout.preferredHeight: 1; Layout.fillWidth: true; color: HyPrototypeTheme.borderLight }

                            FormRow { label: "告警名"; value: "皮带打滑" }
                            FormRow { label: "触发条件"; value: "belt_speed < 0.5 AND running = 1" }
                            FormComboRow { label: "严重级别"; model: ["紧急", "严重", "警告", "提示"]; currentIndex: 1 }

                            Rectangle { Layout.preferredHeight: 1; Layout.fillWidth: true; color: HyPrototypeTheme.borderLight }

                            FormRow { label: "告警名"; value: "通信中断" }
                            FormRow { label: "触发条件"; value: "heartbeat_timeout > 5000" }
                            FormComboRow { label: "严重级别"; model: ["紧急", "严重", "警告", "提示"]; currentIndex: 0 }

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
                            color: cancelBtnHover.hovered ? HyPrototypeTheme.borderLight : tokens.pageTextPrimary
                            border.width: 1
                            border.color: HyPrototypeTheme.borderLight
                            HoverHandler { id: cancelBtnHover }
                            Text {
                                anchors.centerIn: parent
                                text: "取消"
                                color: HyPrototypeTheme.textSecondary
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
                                color: HyPrototypeTheme.onAccentText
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
        id: formRow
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
                text: formRow.value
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

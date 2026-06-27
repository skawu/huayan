pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../prototype"

Item {
    id: root

    // ── Mock device data ──
    readonly property var categories: [
        { name: "全部", badge: "18" },
        { name: "驱动设备", badge: "6" },
        { name: "传感器", badge: "4" },
        { name: "阀门/执行器", badge: "3" },
        { name: "监控设备", badge: "5" }
    ]

    readonly property var devices: [
        { name: "ABB ACS880 变频器", cat: "驱动设备", type: "变频器", icon: "⚡", color: HyPrototypeTheme.warning, rating: "75kW / 400V", tag: "DRV-001" },
        { name: "西门子 1LE0 三相电机", cat: "驱动设备", type: "电机", icon: "⚙", color: HyPrototypeTheme.info, rating: "55kW / 1480rpm", tag: "MTR-001" },
        { name: "SEW SA57 减速电机", cat: "驱动设备", type: "减速电机", icon: "⊙", color: HyPrototypeTheme.accent, rating: "7.5kW / 145rpm", tag: "MTR-002" },
        { name: "ABB M3BP 防爆电机", cat: "驱动设备", type: "防爆电机", icon: "▲", color: HyPrototypeTheme.danger, rating: "90kW / 2970rpm", tag: "MTR-003" },
        { name: "丹佛斯 VLT 软启动器", cat: "驱动设备", type: "软启动器", icon: "▷", color: HyPrototypeTheme.info, rating: "110kW / 400V", tag: "SS-001" },
        { name: "西门子 SINAMICS G120", cat: "驱动设备", type: "变频器", icon: "⚡", color: HyPrototypeTheme.warning, rating: "37kW / 400V", tag: "DRV-002" },

        { name: "E+H Promag 电磁流量计", cat: "传感器", type: "流量计", icon: "≋", color: HyPrototypeTheme.highlight, rating: "DN100 / 4-20mA", tag: "FT-001" },
        { name: "罗斯蒙特 3051 压力变送器", cat: "传感器", type: "压力变送器", icon: "⊘", color: HyPrototypeTheme.accent, rating: "0-25MPa / HART", tag: "PT-001" },
        { name: "E+H Thermowell 温度计", cat: "传感器", type: "温度计", icon: "🌡", color: HyPrototypeTheme.danger, rating: "0-200°C / Pt100", tag: "TT-001" },
        { name: "SICK Dx35 激光测距", cat: "传感器", type: "激光测距", icon: "◎", color: HyPrototypeTheme.highlight, rating: "0.2-35m / IO-Link", tag: "LT-001" },

        { name: "费斯托 VUVG 电磁阀", cat: "阀门/执行器", type: "电磁阀", icon: "⊞", color: HyPrototypeTheme.info, rating: "24VDC / G1/4", tag: "SV-001" },
        { name: "AUMA SA 电动执行器", cat: "阀门/执行器", type: "电动执行器", icon: "◐", color: HyPrototypeTheme.warning, rating: "30Nm / Modbus", tag: "AV-001" },
        { name: "宝帝 0330 比例阀", cat: "阀门/执行器", type: "比例阀", icon: "⊡", color: HyPrototypeTheme.accent, rating: "0-10V / DN15", tag: "PV-001" },

        { name: "海康 DS-2CD 网络摄像头", cat: "监控设备", type: "摄像头", icon: "📹", color: HyPrototypeTheme.highlight, rating: "4MP / ONVIF / PoE", tag: "CAM-001" },
        { name: "华为 AR550 工业路由器", cat: "监控设备", type: "路由器", icon: "◎", color: HyPrototypeTheme.accent, rating: "4G / VPN / NAT", tag: "RT-001" },
        { name: "MOXA EDS-408A 交换机", cat: "监控设备", type: "交换机", icon: "⫸", color: HyPrototypeTheme.info, rating: "8口 / 100Mbps", tag: "SW-001" },
        { name: "西门子 S7-1200 PLC", cat: "监控设备", type: "PLC", icon: "⊡", color: HyPrototypeTheme.warning, rating: "1214C DC/DC/DC", tag: "PLC-001" },
        { name: "ABB AC500 PLC", cat: "监控设备", type: "PLC", icon: "⊡", color: HyPrototypeTheme.success, rating: "PM583 / EtherNet/IP", tag: "PLC-002" }
    ]

    // ── Internal state ──
    property int currentCategory: 0
    property string searchText: ""
    property int currentPage: 1
    readonly property int pageSize: 8

    function filteredDevices() {
        var result = []
        var catName = currentCategory > 0 ? categories[currentCategory - 1].name : ""
        for (var i = 0; i < devices.length; i++) {
            var d = devices[i]
            if (catName !== "" && d.cat !== catName) continue
            if (searchText !== "" && d.name.indexOf(searchText) < 0 && d.type.indexOf(searchText) < 0 && d.tag.indexOf(searchText) < 0) continue
            result.push({ index: i, data: d })
        }
        return result
    }

    function totalPages() {
        return Math.max(1, Math.ceil(filteredDevices().length / pageSize))
    }

    function pagedDevices() {
        var all = filteredDevices()
        var start = (currentPage - 1) * pageSize
        return all.slice(start, start + pageSize)
    }

    function selectCategory(idx) {
        currentCategory = idx
        currentPage = 1
    }

    // ═══════════════════════════════════════════════
    // BACKGROUND
    // ═══════════════════════════════════════════════
    Rectangle {
        anchors.fill: parent
        color: HyPrototypeTheme.bgDarker
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: HyPrototypeTheme.spacingLg
        spacing: HyPrototypeTheme.spacingMd

        // ═══════════════════════════════════════════════
        // TOP BAR — Category tabs + search
        // ═══════════════════════════════════════════════
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 70
            radius: HyPrototypeTheme.radiusMd
            color: HyPrototypeTheme.panel
            border.width: 1
            border.color: HyPrototypeTheme.border

            RowLayout {
                anchors.fill: parent
                anchors.margins: 12
                spacing: 10

                // Category tabs
                RowLayout {
                    spacing: 4

                    Repeater {
                        model: categories
                        delegate: CategoryTab {
                            text: modelData.name + " (" + modelData.badge + ")"
                            active: currentCategory === index
                            onClicked: selectCategory(index)
                        }
                    }
                }

                Item { Layout.fillWidth: true }

                // Search input
                Rectangle {
                    implicitWidth: 220
                    implicitHeight: 34
                    radius: 6
                    color: HyPrototypeTheme.bgDarker
                    border.width: 1
                    border.color: devSearchInput.activeFocus ? HyPrototypeTheme.highlight : HyPrototypeTheme.border

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 10
                        anchors.rightMargin: 8
                        spacing: 6

                        Text {
                            text: "🔍"
                            color: HyPrototypeTheme.muted
                            font.pixelSize: 13
                        }

                        TextInput {
                            id: devSearchInput
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            verticalAlignment: TextInput.AlignVCenter
                            color: HyPrototypeTheme.ink
                            font.pixelSize: 13
                            font.family: HyPrototypeTheme.bodyFont

                            Text {
                                anchors.fill: parent
                                verticalAlignment: Text.AlignVCenter
                                text: "搜索设备名称/类型/标签..."
                                color: HyPrototypeTheme.muted
                                font.pixelSize: 13
                                font.family: HyPrototypeTheme.bodyFont
                                visible: !devSearchInput.activeFocus && devSearchInput.text === ""
                            }

                            onTextChanged: {
                                searchText = text
                                currentPage = 1
                            }
                        }
                    }
                }
            }
        }

        // ═══════════════════════════════════════════════
        // CONTENT — Device card grid
        // ═══════════════════════════════════════════════
        ScrollView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            ScrollBar.vertical.policy: ScrollBar.AsNeeded

            GridLayout {
                width: parent.width
                columns: Math.max(1, Math.floor(width / 280))
                columnSpacing: 12
                rowSpacing: 12
                anchors.left: parent.left
                anchors.leftMargin: 4

                Repeater {
                    model: pagedDevices()
                    delegate: DeviceCard {
                        Layout.preferredWidth: 260
                        Layout.preferredHeight: 180
                        deviceName: modelData.data.name
                        deviceType: modelData.data.type
                        deviceCategory: modelData.data.cat
                        deviceIcon: modelData.data.icon
                        accentColor: modelData.data.color
                        deviceRating: modelData.data.rating
                        deviceTag: modelData.data.tag
                    }
                }

                Item {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 1
                }
            }
        }

        // ═══════════════════════════════════════════════
        // BOTTOM — Pagination
        // ═══════════════════════════════════════════════
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 44
            radius: HyPrototypeTheme.radiusMd
            color: HyPrototypeTheme.panel
            border.width: 1
            border.color: HyPrototypeTheme.border

            RowLayout {
                anchors.centerIn: parent
                spacing: 4

                Rectangle {
                    implicitWidth: 32; implicitHeight: 28
                    radius: 4
                    color: currentPage <= 1 ? "transparent" : (prevHover.hovered ? HyPrototypeTheme.panelSoft : "transparent")
                    Text {
                        anchors.centerIn: parent
                        text: "◀"; color: currentPage <= 1 ? HyPrototypeTheme.border : HyPrototypeTheme.muted
                        font.pixelSize: 12
                    }
                    MouseArea {
                        anchors.fill: parent
                        cursorShape: currentPage <= 1 ? Qt.ArrowCursor : Qt.PointingHandCursor
                        enabled: currentPage > 1
                        onClicked: if (currentPage > 1) currentPage--
                        HoverHandler { id: prevHover; enabled: currentPage > 1 }
                    }
                }

                Repeater {
                    model: totalPages()
                    delegate: Rectangle {
                        implicitWidth: 28; implicitHeight: 28
                        radius: 4
                        color: (index + 1 === currentPage) ? HyPrototypeTheme.highlight : "transparent"
                        Text {
                            anchors.centerIn: parent
                            text: index + 1
                            color: (index + 1 === currentPage) ? "#FFFFFF" : HyPrototypeTheme.muted
                            font.pixelSize: 13
                            font.bold: index + 1 === currentPage
                            font.family: HyPrototypeTheme.bodyFont
                        }
                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: currentPage = index + 1
                        }
                    }
                }

                Rectangle {
                    implicitWidth: 32; implicitHeight: 28
                    radius: 4
                    color: currentPage >= totalPages() ? "transparent" : (nextHover.hovered ? HyPrototypeTheme.panelSoft : "transparent")
                    Text {
                        anchors.centerIn: parent
                        text: "▶"; color: currentPage >= totalPages() ? HyPrototypeTheme.border : HyPrototypeTheme.muted
                        font.pixelSize: 12
                    }
                    MouseArea {
                        anchors.fill: parent
                        cursorShape: currentPage >= totalPages() ? Qt.ArrowCursor : Qt.PointingHandCursor
                        enabled: currentPage < totalPages()
                        onClicked: if (currentPage < totalPages()) currentPage++
                        HoverHandler { id: nextHover; enabled: currentPage < totalPages() }
                    }
                }

                Text {
                    text: "共 " + filteredDevices().length + " 个设备"
                    color: HyPrototypeTheme.muted
                    font.pixelSize: 12
                    font.family: HyPrototypeTheme.bodyFont
                    leftPadding: 12
                }
            }
        }
    }

    // ═══════════════════════════════════════════════
    // INLINE COMPONENTS
    // ═══════════════════════════════════════════════

    component CategoryTab: Rectangle {
        property string text: ""
        property bool active: false
        signal clicked()

        implicitWidth: tabLabel.implicitWidth + 20
        implicitHeight: 32
        radius: 6
        color: active ? HyPrototypeTheme.highlight
               : (catHover.hovered ? HyPrototypeTheme.panelSoft : "transparent")

        Behavior on color { ColorAnimation { duration: 120 } }

        Text {
            id: tabLabel
            anchors.centerIn: parent
            text: parent.text
            color: active ? "#FFFFFF" : HyPrototypeTheme.muted
            font.pixelSize: 13
            font.bold: active
            font.family: HyPrototypeTheme.bodyFont
        }

        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onClicked: parent.clicked()
            HoverHandler { id: catHover }
        }
    }

    component DeviceCard: Rectangle {
        property string deviceName: ""
        property string deviceType: ""
        property string deviceCategory: ""
        property string deviceIcon: "⚙"
        property color accentColor: HyPrototypeTheme.highlight
        property string deviceRating: ""
        property string deviceTag: ""

        radius: HyPrototypeTheme.radiusLg
        color: HyPrototypeTheme.panel
        border.width: 1
        border.color: cardHover.hovered ? accentColor : HyPrototypeTheme.border

        Behavior on border.color { ColorAnimation { duration: 150 } }

        HoverHandler { id: cardHover }

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 14
            spacing: 8

            // Top: icon + tag
            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                Rectangle {
                    implicitWidth: 44; implicitHeight: 44
                    radius: HyPrototypeTheme.radiusSm
                    color: Qt.darker(accentColor, 1.6)
                    border.width: 1
                    border.color: Qt.alpha(accentColor, 0.3)

                    Text {
                        anchors.centerIn: parent
                        text: deviceIcon
                        font.pixelSize: 22
                        color: accentColor
                    }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 2

                    Text {
                        text: deviceName
                        color: HyPrototypeTheme.ink
                        font.pixelSize: 14
                        font.bold: true
                        font.family: HyPrototypeTheme.bodyFont
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }

                    Text {
                        text: deviceType + "  ·  " + deviceCategory
                        color: HyPrototypeTheme.muted
                        font.pixelSize: 11
                        font.family: HyPrototypeTheme.bodyFont
                    }
                }
            }

            // Middle: rating
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 26
                radius: 4
                color: HyPrototypeTheme.bgDarker
                border.width: 1
                border.color: HyPrototypeTheme.border

                Text {
                    anchors.centerIn: parent
                    text: deviceRating
                    color: accentColor
                    font.pixelSize: 11
                    font.family: HyPrototypeTheme.monoFont
                }
            }

            // Bottom: tag + action
            RowLayout {
                Layout.fillWidth: true
                spacing: 6

                Rectangle {
                    implicitWidth: tagLabel.implicitWidth + 12
                    implicitHeight: 22
                    radius: 4
                    color: "#1a000000"
                    border.width: 1
                    border.color: Qt.alpha(accentColor, 0.35)

                    Text {
                        id: tagLabel
                        anchors.centerIn: parent
                        text: deviceTag
                        color: accentColor
                        font.pixelSize: 10
                        font.family: HyPrototypeTheme.monoFont
                    }
                }

                Item { Layout.fillWidth: true }

                Rectangle {
                    implicitWidth: 56; implicitHeight: 26
                    radius: 4
                    color: addHover.hovered ? accentColor : "transparent"
                    border.width: 1
                    border.color: accentColor

                    Behavior on color { ColorAnimation { duration: 100 } }

                    Text {
                        anchors.centerIn: parent
                        text: "添加"
                        color: addHover.hovered ? "#FFFFFF" : accentColor
                        font.pixelSize: 11
                        font.family: HyPrototypeTheme.bodyFont
                    }

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        HoverHandler { id: addHover }
                    }
                }
            }
        }

        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onClicked: console.log("选择设备:", deviceName)
        }
    }
}

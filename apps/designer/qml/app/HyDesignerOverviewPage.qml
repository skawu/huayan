pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../prototype"

Item {
    id: root

    // ── Color Palette ──
    readonly property color sidebarBg: "#2d2d3a"
    readonly property color sidebarBorder: "#1e1e2a"
    readonly property color sectionHeaderText: HyPrototypeTheme.textSecondary
    readonly property color canvasBg: "#f5f5f5"
    readonly property color gridLine: "#E0E0E0"
    readonly property color componentCardBg: "#f0f0f0"
    readonly property color componentCardBorder: "#d9d9d9"

    RowLayout {
        anchors.fill: parent
        spacing: 0

        // ═══════════════════════════════════════════════
        // LEFT PANEL — Component Library (260px)
        // ═══════════════════════════════════════════════
        Rectangle {
            id: leftPanel
            Layout.preferredWidth: 260
            Layout.minimumWidth: 200
            Layout.fillHeight: true
            color: sidebarBg

            // Right border
            Rectangle {
                anchors { top: parent.top; right: parent.right; bottom: parent.bottom }
                width: 1
                color: sidebarBorder
            }

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 8
                spacing: 2

                // Header
                Label {
                    Layout.fillWidth: true
                    Layout.leftMargin: 8
                    Layout.topMargin: 4
                    text: "组件库"
                    color: HyPrototypeTheme.ink
                    font.pixelSize: 14
                    font.bold: true
                    font.family: HyPrototypeTheme.bodyFont
                }

                Item { Layout.preferredHeight: 4 }

                // Search mock
                Rectangle {
                    Layout.fillWidth: true
                    Layout.leftMargin: 8
                    Layout.rightMargin: 8
                    implicitHeight: 28
                    radius: 4
                    color: "#1e1e2a"
                    Label {
                        anchors { verticalCenter: parent.verticalCenter; left: parent.left; leftMargin: 8 }
                        text: "搜索组件..."
                        color: HyPrototypeTheme.muted
                        font.pixelSize: 12
                        font.family: HyPrototypeTheme.bodyFont
                    }
                }

                Item { Layout.preferredHeight: 6 }

                // Scrollable section list
                ScrollView {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    ScrollBar.vertical.policy: ScrollBar.AsNeeded

                    ColumnLayout {
                        width: leftPanel.width - 16
                        spacing: 6

                        // ── Section: 显示 ──
                        ComponentSection {
                            title: "显示"
                            collapsed: false
                            items: [
                                { label: "文本", icon: "T" },
                                { label: "数字", icon: "#" },
                                { label: "指示灯", icon: "●" },
                                { label: "图片", icon: "□" }
                            ]
                        }

                        // ── Section: 控制 ──
                        ComponentSection {
                            title: "控制"
                            collapsed: false
                            items: [
                                { label: "按钮", icon: "▶" },
                                { label: "开关", icon: "⇄" },
                                { label: "滑块", icon: "—" },
                                { label: "输入框", icon: "⌨" }
                            ]
                        }

                        // ── Section: 工艺 ──
                        ComponentSection {
                            title: "工艺"
                            collapsed: false
                            items: [
                                { label: "泵", icon: "⊙" },
                                { label: "阀门", icon: "⊞" },
                                { label: "电机", icon: "⚙" },
                                { label: "储罐", icon: "⊟" },
                                { label: "管道", icon: "═" }
                            ]
                        }

                        // ── Section: 监控 ──
                        ComponentSection {
                            title: "监控"
                            collapsed: false
                            items: [
                                { label: "趋势图", icon: "📈" },
                                { label: "仪表", icon: "◐" },
                                { label: "报警灯", icon: "⚠" },
                                { label: "状态卡", icon: "▣" }
                            ]
                        }
                    }
                }
            }
        }

        // ═══════════════════════════════════════════════
        // CENTER — Design Canvas (flex fill)
        // ═══════════════════════════════════════════════
        Rectangle {
            id: centerCanvas
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: canvasBg

            // Grid pattern via Canvas
            Canvas {
                id: gridCanvas
                anchors.fill: parent
                onPaint: {
                    var ctx = getContext("2d")
                    ctx.clearRect(0, 0, width, height)
                    ctx.strokeStyle = "#E0E0E0"
                    ctx.lineWidth = 0.5

                    // Vertical lines every 20px
                    for (var x = 0; x < width; x += 20) {
                        ctx.beginPath()
                        ctx.moveTo(x + 0.5, 0)
                        ctx.lineTo(x + 0.5, height)
                        ctx.stroke()
                    }

                    // Horizontal lines every 20px
                    for (var y = 0; y < height; y += 20) {
                        ctx.beginPath()
                        ctx.moveTo(0, y + 0.5)
                        ctx.lineTo(width, y + 0.5)
                        ctx.stroke()
                    }
                }
                onWidthChanged: requestPaint()
                onHeightChanged: requestPaint()
            }

            // Ruler hints
            Label {
                anchors { top: parent.top; left: parent.left; leftMargin: 4; topMargin: 2 }
                text: "设计画布"
                color: "#bfbfbf"
                font.pixelSize: 10
                font.family: HyPrototypeTheme.bodyFont
            }

            // ── Sample Items on Canvas ──
            // 设备1
            Rectangle {
                x: 80; y: 80
                width: 120; height: 80
                radius: 6
                color: "#ffffff"
                border { width: 1.5; color: "#1890FF" }
                Label {
                    anchors.centerIn: parent
                    text: "设备1"
                    color: HyPrototypeTheme.textPrimary
                    font.pixelSize: 15
                    font.bold: true
                    font.family: HyPrototypeTheme.bodyFont
                }
                // Selection handle (top-left)
                Rectangle {
                    anchors { top: parent.top; left: parent.left }
                    width: 8; height: 8
                    radius: 2
                    color: "#1890FF"
                }
            }

            // 仪表1
            Rectangle {
                x: 260; y: 60
                width: 140; height: 120
                radius: 8
                color: "#ffffff"
                border { width: 1; color: "#d9d9d9" }
                ColumnLayout {
                    anchors.centerIn: parent
                    spacing: 8
                    Label {
                        Layout.alignment: Qt.AlignHCenter
                        text: "仪表1"
                        color: HyPrototypeTheme.textPrimary
                        font.pixelSize: 13
                        font.bold: true
                        font.family: HyPrototypeTheme.bodyFont
                    }
                    // Simulated gauge arc
                    Rectangle {
                        Layout.alignment: Qt.AlignHCenter
                        width: 60; height: 60
                        radius: 30
                        color: "#f0f5ff"
                        border { width: 3; color: "#1890FF" }
                        Label {
                            anchors.centerIn: parent
                            text: "72%"
                            color: "#1890FF"
                            font.pixelSize: 14
                            font.bold: true
                            font.family: HyPrototypeTheme.bodyFont
                        }
                    }
                }
                // Selection handle
                Rectangle {
                    anchors { top: parent.top; left: parent.left }
                    width: 8; height: 8
                    radius: 2
                    color: "#1890FF"
                }
            }

            // 阀门1
            Rectangle {
                x: 460; y: 100
                width: 90; height: 50
                radius: 4
                color: "#ffffff"
                border { width: 1.5; color: "#52c41a" }
                Label {
                    anchors.centerIn: parent
                    text: "阀门1"
                    color: HyPrototypeTheme.textPrimary
                    font.pixelSize: 13
                    font.family: HyPrototypeTheme.bodyFont
                }
                Rectangle {
                    anchors { top: parent.top; left: parent.left }
                    width: 8; height: 8
                    radius: 2
                    color: "#52c41a"
                }
            }

            // 管道段 (horizontal)
            Rectangle {
                x: 220; y: 220
                width: 300; height: 16
                radius: 8
                color: "#e6f7ff"
                border { width: 1; color: "#91d5ff" }
                Label {
                    anchors.centerIn: parent
                    text: "管道段 A"
                    color: "#0050b3"
                    font.pixelSize: 10
                    font.family: HyPrototypeTheme.bodyFont
                }
            }

            // Empty state hint
            Label {
                anchors { bottom: parent.bottom; right: parent.right; margins: 12 }
                text: "从左侧组件库拖拽组件到画布"
                color: "#bfbfbf"
                font.pixelSize: 11
                font.family: HyPrototypeTheme.bodyFont
            }
        }

        // ═══════════════════════════════════════════════
        // RIGHT PANEL — Properties (300px)
        // ═══════════════════════════════════════════════
        Rectangle {
            id: rightPanel
            Layout.preferredWidth: 300
            Layout.minimumWidth: 240
            Layout.fillHeight: true
            color: sidebarBg

            // Left border
            Rectangle {
                anchors { top: parent.top; left: parent.left; bottom: parent.bottom }
                width: 1
                color: sidebarBorder
            }

            ColumnLayout {
                anchors.fill: parent
                spacing: 0

                // Tab bar
                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: 36
                    color: "#262636"
                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 8
                        spacing: 0
                        Repeater {
                            model: ["属性", "事件", "样式"]
                            delegate: Rectangle {
                                Layout.preferredWidth: 64
                                Layout.fillHeight: true
                                color: index === 0 ? sidebarBg : "transparent"
                                Label {
                                    anchors.centerIn: parent
                                    text: modelData
                                    color: index === 0 ? HyPrototypeTheme.ink : HyPrototypeTheme.muted
                                    font.pixelSize: 12
                                    font.family: HyPrototypeTheme.bodyFont
                                }
                                Rectangle {
                                    anchors { bottom: parent.bottom; horizontalCenter: parent.horizontalCenter }
                                    width: 32; height: 2
                                    color: index === 0 ? "#1890FF" : "transparent"
                                }
                            }
                        }
                        Item { Layout.fillWidth: true }
                    }
                }

                // Property form scroll area
                ScrollView {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    ScrollBar.vertical.policy: ScrollBar.AsNeeded

                    ColumnLayout {
                        width: rightPanel.width - 16
                        spacing: 0

                        // Section: 基本
                        PropertySectionHeader { text: "基本" }

                        PropertyRow { label: "名称"; value: "设备1" }
                        PropertyRow { label: "类型"; value: "设备" }
                        PropertyRow { label: "ID"; value: "device-001" }

                        Item { Layout.preferredHeight: 8 }

                        // Section: 位置与尺寸
                        PropertySectionHeader { text: "位置与尺寸" }

                        PropertyRow { label: "X"; value: "80" }
                        PropertyRow { label: "Y"; value: "80" }
                        PropertyRow { label: "宽度"; value: "120" }
                        PropertyRow { label: "高度"; value: "80" }

                        Item { Layout.preferredHeight: 8 }

                        // Section: 外观
                        PropertySectionHeader { text: "外观" }

                        PropertyRow { label: "背景色"; value: "#FFFFFF" }
                        PropertyRow { label: "边框色"; value: "#1890FF" }
                        PropertyRow { label: "边框宽"; value: "1.5" }
                        PropertyRow { label: "圆角"; value: "6" }
                        PropertyRow { label: "可见"; value: "true"; valueColor: HyPrototypeTheme.accent }

                        Item { Layout.preferredHeight: 8 }

                        // Section: 文本
                        PropertySectionHeader { text: "文本" }
                        PropertyRow { label: "字体大小"; value: "15" }
                        PropertyRow { label: "加粗"; value: "是" }

                        Item { Layout.preferredHeight: 8 }

                        // Section: 数据绑定 (disabled mock)
                        PropertySectionHeader { text: "数据绑定" }
                        Rectangle {
                            Layout.fillWidth: true
                            Layout.leftMargin: 12
                            Layout.rightMargin: 12
                            implicitHeight: 24
                            radius: 4
                            color: "#1e1e2a"
                            Label {
                                anchors { verticalCenter: parent.verticalCenter; left: parent.left; leftMargin: 8 }
                                text: "选择 Tag..."
                                color: HyPrototypeTheme.muted
                                font.pixelSize: 11
                                font.family: HyPrototypeTheme.bodyFont
                            }
                        }
                    }
                }
            }
        }
    }

    // ═══════════════════════════════════════════════
    // INLINE COMPONENTS
    // ═══════════════════════════════════════════════

    // Collapsible section with component items
    component ComponentSection: ColumnLayout {
        property string title: ""
        property bool collapsed: false
        property var items: []

        spacing: 2

        // Section header (clickable to toggle collapse)
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 26
            radius: 4
            color: "#1e1e2a"

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 8
                anchors.rightMargin: 8
                spacing: 6

                // Collapse arrow
                Label {
                    text: collapsed ? "▶" : "▼"
                    color: HyPrototypeTheme.muted
                    font.pixelSize: 9
                }

                Label {
                    text: title
                    color: sectionHeaderText
                    font.pixelSize: 11
                    font.bold: true
                    font.family: HyPrototypeTheme.bodyFont
                }

                Item { Layout.fillWidth: true }

                Label {
                    text: items.length
                    color: HyPrototypeTheme.muted
                    font.pixelSize: 10
                    font.family: HyPrototypeTheme.bodyFont
                }
            }

            MouseArea {
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                // onClicked: collapsed = !collapsed  (static prototype)
            }
        }

        // Component items grid (2 columns)
        Flow {
            Layout.fillWidth: true
            Layout.leftMargin: 4
            spacing: 4
            visible: !collapsed

            Repeater {
                model: items
                delegate: Rectangle {
                    width: (leftPanel.width - 32) / 2 - 2
                    height: 32
                    radius: 4
                    color: "#383848"
                    border { width: 1; color: "#4a4a5a" }

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 8
                        anchors.rightMargin: 8
                        spacing: 6

                        Label {
                            text: modelData.icon
                            color: HyPrototypeTheme.accent
                            font.pixelSize: 12
                            font.family: HyPrototypeTheme.bodyFont
                        }

                        Label {
                            text: modelData.label
                            color: HyPrototypeTheme.ink
                            font.pixelSize: 12
                            font.family: HyPrototypeTheme.bodyFont
                            Layout.fillWidth: true
                        }
                    }

                    MouseArea {
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        property bool hovered: false
                        onEntered: hovered = true
                        onExited: hovered = false
                        Rectangle {
                            anchors.fill: parent
                            radius: 4
                            color: "#1890FF"
                            opacity: parent.hovered ? 0.15 : 0
                        }
                    }
                }
            }
        }
    }

    // Property section header
    component PropertySectionHeader: Rectangle {
        property string text: ""
        Layout.fillWidth: true
        implicitHeight: 28
        color: "transparent"

        Label {
            anchors { left: parent.left; leftMargin: 12; verticalCenter: parent.verticalCenter }
            text: parent.text
            color: HyPrototypeTheme.muted
            font.pixelSize: 11
            font.bold: true
            font.family: HyPrototypeTheme.bodyFont
        }

        Rectangle {
            anchors { left: parent.left; right: parent.right; bottom: parent.bottom; leftMargin: 12; rightMargin: 12 }
            height: 1
            color: "#3a3a4a"
        }
    }

    // Property row (label + value)
    component PropertyRow: Rectangle {
        property string label: ""
        property string value: ""
        property color valueColor: HyPrototypeTheme.ink

        Layout.fillWidth: true
        implicitHeight: 28
        color: "transparent"

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 16
            anchors.rightMargin: 12
            spacing: 8

            Label {
                text: label
                color: HyPrototypeTheme.muted
                font.pixelSize: 11
                font.family: HyPrototypeTheme.bodyFont
                Layout.preferredWidth: 56
            }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 22
                radius: 3
                color: "#1e1e2a"
                border { width: 1; color: "#3a3a4a" }

                Label {
                    anchors { verticalCenter: parent.verticalCenter; left: parent.left; leftMargin: 6 }
                    text: value
                    color: valueColor
                    font.pixelSize: 11
                    font.family: HyPrototypeTheme.monoFont
                }
            }
        }
    }
}

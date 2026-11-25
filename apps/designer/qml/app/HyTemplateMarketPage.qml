pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"
import "../prototype/template-market/components"

import "../../../common/qml/theme" as SharedTokens
Item {
    property var tokens: SharedTokens.HySharedDesignTokens
    id: root
    anchors.fill: parent

    // ── Mock data model ──
    readonly property var categories: [
        { name: "工业监控", badge: "8" },
        { name: "设备管理", badge: "6" },
        { name: "报表", badge: "5" },
        { name: "报警", badge: "4" },
        { name: "控制面板", badge: "7" }
    ]

    readonly property var templates: [
        { title: "皮带机总览", desc: "单条皮带运行状态、速度、电流综合监控", cat: "工业监控", icon: "▣", color: HyDesignerPageTheme.highlight },
        { title: "泵站监控", desc: "多泵联动启停、流量压力综合界面", cat: "工业监控", icon: "⊙", color: HyDesignerPageTheme.accent },
        { title: "通风系统", desc: "风量、风压、风机状态实时看板", cat: "工业监控", icon: "♒", color: HyDesignerPageTheme.info },
        { title: "破碎站监控", desc: "破碎机运行参数与进料出料监控", cat: "工业监控", icon: "◆", color: HyDesignerPageTheme.warning },
        { title: "设备台账", desc: "设备型号、编号、安装日期一览表", cat: "设备管理", icon: "☰", color: HyDesignerPageTheme.accent },
        { title: "维护计划", desc: "定期维护日历与提醒推送", cat: "设备管理", icon: "◷", color: HyDesignerPageTheme.success },
        { title: "运行日志", desc: "设备启停、故障记录自动归档", cat: "设备管理", icon: "📋", color: HyDesignerPageTheme.highlight },
        { title: "备件管理", desc: "备件库存预警与采购建议", cat: "设备管理", icon: "⚙", color: HyDesignerPageTheme.warning },
        { title: "日报表", desc: "当日产量、能耗、运行时间汇总", cat: "报表", icon: "📊", color: HyDesignerPageTheme.success },
        { title: "月报表", desc: "月度产量趋势、对比分析", cat: "报表", icon: "📈", color: HyDesignerPageTheme.highlight },
        { title: "报警统计", desc: "报警次数、类型分布可视化", cat: "报表", icon: "⚠", color: HyDesignerPageTheme.danger },
        { title: "能效分析", desc: "吨耗电量、水耗趋势曲线", cat: "报表", icon: "⚡", color: HyDesignerPageTheme.accent },
        { title: "实时报警", desc: "当前活动报警列表与快速确认", cat: "报警", icon: "🔔", color: HyDesignerPageTheme.danger },
        { title: "报警分级", desc: "按严重等级分类报警管理面板", cat: "报警", icon: "🟢", color: HyDesignerPageTheme.warning },
        { title: "历史查询", desc: "报警历史检索、导出与趋势分析", cat: "报警", icon: "🔍", color: HyDesignerPageTheme.highlight },
        { title: "生产线看板", desc: "完整产线 OEE、节拍、良率看板", cat: "控制面板", icon: "◈", color: HyDesignerPageTheme.accent },
        { title: "能源管理", desc: "水电气消耗实时仪表盘", cat: "控制面板", icon: "⚡", color: HyDesignerPageTheme.warning },
        { title: "环境监测", desc: "温湿度、粉尘、噪声综合面板", cat: "控制面板", icon: "🌡", color: HyDesignerPageTheme.success },
        { title: "视频联动", desc: "设备状态与视频画面联动监控", cat: "控制面板", icon: "📹", color: HyDesignerPageTheme.highlight },
        { title: "移动端首页", desc: "适配移动端的核心指标轻量面板", cat: "控制面板", icon: "📱", color: HyDesignerPageTheme.info }
    ]

    // ── Internal state ──
    property int currentCategory: 0   // 0 = all
    property string searchText: ""
    property int currentPage: 1
    readonly property int pageSize: 8
    property int selectedTemplateIndex: -1

    function filteredTemplates() {
        var result = []
        var catName = currentCategory > 0 ? categories[currentCategory - 1].name : ""
        for (var i = 0; i < templates.length; i++) {
            var t = templates[i]
            if (catName !== "" && t.cat !== catName) continue
            if (searchText !== "" && t.title.indexOf(searchText) < 0 && t.desc.indexOf(searchText) < 0) continue
            result.push({ index: i, data: t })
        }
        return result
    }

    function totalPages() {
        return Math.max(1, Math.ceil(filteredTemplates().length / pageSize))
    }

    function pagedTemplates() {
        var all = filteredTemplates()
        var start = (currentPage - 1) * pageSize
        return all.slice(start, start + pageSize)
    }

    function selectCategory(idx) {
        currentCategory = idx
        currentPage = 1
    }

    function openDetail(idx) {
        selectedTemplateIndex = idx
        detailPopup.open()
    }

    // ═══════════════════════════════════════════════
    // BACKGROUND
    // ═══════════════════════════════════════════════
    Rectangle {
        anchors.fill: parent
        color: HyDesignerPageTheme.bgDarker
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: HyDesignerPageTheme.spacingLg
        spacing: HyDesignerPageTheme.spacingMd

        // ═══════════════════════════════════════════════
        // TOP BAR — Category tabs + search + filter
        // ═══════════════════════════════════════════════
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 80
            radius: HyDesignerPageTheme.radiusMd
            color: HyDesignerPageTheme.panel
            border.width: 1
            border.color: HyDesignerPageTheme.border

            RowLayout {
                anchors.fill: parent
                anchors.margins: 12
                spacing: 10

                // ── Category tabs ──
                RowLayout {
                    spacing: 4

                    // "全部" tab
                    TabButton {
                        text: "全部"
                        active: currentCategory === 0
                        onClicked: selectCategory(0)
                    }

                    Repeater {
                        model: categories
                        delegate: TabButton {
                            text: modelData.name + " (" + modelData.badge + ")"
                            active: currentCategory === index + 1
                            onClicked: selectCategory(index + 1)
                        }
                    }
                }

                Item { Layout.fillWidth: true }

                // ── Search input ──
                Rectangle {
                    implicitWidth: 200
                    implicitHeight: 32
                    radius: 6
                    color: HyDesignerPageTheme.bgDarker
                    border.width: 1
                    border.color: searchArea.activeFocus ? HyDesignerPageTheme.highlight : HyDesignerPageTheme.border

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 10
                        anchors.rightMargin: 8
                        spacing: 6

                        Text {
                            text: "🔍"
                            color: HyDesignerPageTheme.muted
                            font.pixelSize: 13
                        }

                        TextInput {
                            id: searchArea
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            verticalAlignment: TextInput.AlignVCenter
                            color: HyDesignerPageTheme.ink
                            font.pixelSize: 13
                            font.family: HyDesignerPageTheme.bodyFont

                            Text {
                                anchors.fill: parent
                                verticalAlignment: Text.AlignVCenter
                                text: "搜索模板名称..."
                                color: HyDesignerPageTheme.muted
                                font.pixelSize: 13
                                font.family: HyDesignerPageTheme.bodyFont
                                visible: !searchArea.activeFocus && searchArea.text === ""
                            }

                            onTextChanged: {
                                searchText = text
                                currentPage = 1
                            }
                        }
                    }
                }

                // ── Filter dropdown ──
                Rectangle {
                    implicitWidth: 100
                    implicitHeight: 32
                    radius: 6
                    color: HyDesignerPageTheme.bgDarker
                    border.width: 1
                    border.color: HyDesignerPageTheme.border

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 10
                        anchors.rightMargin: 10
                        spacing: 6

                        Text {
                            text: "最新"
                            color: HyDesignerPageTheme.ink
                            font.pixelSize: 13
                            font.family: HyDesignerPageTheme.bodyFont
                        }

                        Item { Layout.fillWidth: true }

                        Text {
                            text: "▼"
                            color: HyDesignerPageTheme.muted
                            font.pixelSize: 10
                        }
                    }

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                    }
                }
            }
        }

        // ═══════════════════════════════════════════════
        // CONTENT — Template card grid
        // ═══════════════════════════════════════════════
        ScrollView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            ScrollBar.vertical.policy: ScrollBar.AsNeeded

            GridLayout {
                id: cardGrid
                width: parent.width
                columns: Math.max(1, Math.floor(width / 280))
                columnSpacing: 12
                rowSpacing: 12
                anchors.left: parent.left
                anchors.leftMargin: 4

                Repeater {
                    model: pagedTemplates()
                    delegate: HyTemplateCard {
                        Layout.preferredWidth: 260
                        Layout.preferredHeight: 280
                        templateTitle: modelData.data.title
                        templateDesc: modelData.data.desc
                        templateCategory: modelData.data.cat
                        previewIcon: modelData.data.icon
                        previewColor: modelData.data.color

                        onCardClicked: root.openDetail(modelData.index)
                        onInstallClicked: console.log("安装模板:", modelData.data.title)
                    }
                }

                // Fill remaining space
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
            radius: HyDesignerPageTheme.radiusMd
            color: HyDesignerPageTheme.panel
            border.width: 1
            border.color: HyDesignerPageTheme.border

            RowLayout {
                anchors.centerIn: parent
                spacing: 4

                // Prev page
                Rectangle {
                    implicitWidth: 32
                    implicitHeight: 28
                    radius: 4
                    color: currentPage <= 1 ? "transparent" : (prevHover.hovered ? HyDesignerPageTheme.panelSoft : "transparent")

                    Text {
                        anchors.centerIn: parent
                        text: "◀"
                        color: currentPage <= 1 ? HyDesignerPageTheme.border : HyDesignerPageTheme.muted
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

                // Page indicators
                Repeater {
                    model: totalPages()
                    delegate: Rectangle {
                        implicitWidth: 28
                        implicitHeight: 28
                        radius: 4
                        color: (index + 1 === currentPage) ? HyDesignerPageTheme.highlight : "transparent"

                        Text {
                            anchors.centerIn: parent
                            text: index + 1
                            color: (index + 1 === currentPage) ? HyDesignerPageTheme.onAccentText : HyDesignerPageTheme.muted
                            font.pixelSize: 13
                            font.bold: index + 1 === currentPage
                            font.family: HyDesignerPageTheme.bodyFont
                        }

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: currentPage = index + 1
                        }
                    }
                }

                // Next page
                Rectangle {
                    implicitWidth: 32
                    implicitHeight: 28
                    radius: 4
                    color: currentPage >= totalPages() ? "transparent" : (nextHover.hovered ? HyDesignerPageTheme.panelSoft : "transparent")

                    Text {
                        anchors.centerIn: parent
                        text: "▶"
                        color: currentPage >= totalPages() ? HyDesignerPageTheme.border : HyDesignerPageTheme.muted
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

                // Result count
                Text {
                    text: "共 " + filteredTemplates().length + " 个模板"
                    color: HyDesignerPageTheme.muted
                    font.pixelSize: 12
                    font.family: HyDesignerPageTheme.bodyFont
                    leftPadding: 12
                }
            }
        }
    }

    // ═══════════════════════════════════════════════
    // DETAIL POPUP (Modal)
    // ═══════════════════════════════════════════════
    Popup {
        id: detailPopup
        modal: true
        dim: true
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
        anchors.centerIn: parent
        width: 620
        height: 480
        padding: 0
        background: Rectangle {
            radius: HyDesignerPageTheme.radiusXl
            color: HyDesignerPageTheme.panel
            border.width: 1
            border.color: HyDesignerPageTheme.border
        }

        // Backdrop dim
        Overlay.modal: Rectangle {
            color: "#80000000"
            Behavior on opacity { NumberAnimation { duration: 200 } }
        }

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 24
            spacing: 12

            // ── Header row ──
            RowLayout {
                Layout.fillWidth: true
                spacing: 10

                Text {
                    text: selectedTemplateIndex >= 0 ? templates[selectedTemplateIndex].title : ""
                    color: HyDesignerPageTheme.ink
                    font.pixelSize: 22
                    font.bold: true
                    font.family: HyDesignerPageTheme.headingFont
                }

                Item { Layout.fillWidth: true }

                // Close button
                Rectangle {
                    implicitWidth: 28
                    implicitHeight: 28
                    radius: 14
                    color: closeHover.hovered ? tokens.shadowColorBase : "transparent"

                    Text {
                        anchors.centerIn: parent
                        text: "✕"
                        color: HyDesignerPageTheme.danger
                        font.pixelSize: 14
                    }

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: detailPopup.close()
                        HoverHandler { id: closeHover }
                    }
                }
            }

            // ── Preview area ──
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 220
                radius: HyDesignerPageTheme.radiusLg
                color: selectedTemplateIndex >= 0
                    ? Qt.darker(templates[selectedTemplateIndex].color, 1.6)
                    : HyDesignerPageTheme.bgDarker

                Text {
                    anchors.centerIn: parent
                    text: selectedTemplateIndex >= 0 ? templates[selectedTemplateIndex].icon : ""
                    color: selectedTemplateIndex >= 0 ? templates[selectedTemplateIndex].color : HyDesignerPageTheme.muted
                    font.pixelSize: 80
                    font.family: HyDesignerPageTheme.bodyFont
                    opacity: 0.6
                }

                // Category label
                Rectangle {
                    anchors { top: parent.top; left: parent.left; margins: 12 }
                    implicitWidth: catText.implicitWidth + 16
                    implicitHeight: 26
                    radius: 4
                    color: "#1a000000"
                    border.width: 1
                    border.color: selectedTemplateIndex >= 0
                        ? Qt.alpha(templates[selectedTemplateIndex].color, 0.4)
                        : HyDesignerPageTheme.border

                    Text {
                        id: catText
                        anchors.centerIn: parent
                        text: selectedTemplateIndex >= 0 ? templates[selectedTemplateIndex].cat : ""
                        color: selectedTemplateIndex >= 0 ? templates[selectedTemplateIndex].color : HyDesignerPageTheme.muted
                        font.pixelSize: 11
                        font.family: HyDesignerPageTheme.bodyFont
                    }
                }
            }

            // ── Description ──
            Text {
                Layout.fillWidth: true
                text: selectedTemplateIndex >= 0 ? templates[selectedTemplateIndex].desc : ""
                color: HyDesignerPageTheme.muted
                font.pixelSize: 14
                font.family: HyDesignerPageTheme.bodyFont
                wrapMode: Text.WordWrap
            }

            // ── Version info ──
            Text {
                text: "版本 1.0.0  ·  作者 Huayan  ·  安装 128 次"
                color: HyDesignerPageTheme.border
                font.pixelSize: 12
                font.family: HyDesignerPageTheme.bodyFont
            }

            Item { Layout.fillHeight: true }

            // ── Action buttons ──
            RowLayout {
                Layout.fillWidth: true
                spacing: 10

                Item { Layout.fillWidth: true }

                // Cancel
                Rectangle {
                    implicitWidth: 80
                    implicitHeight: 36
                    radius: 6
                    color: cancelBtnHover.hovered ? HyDesignerPageTheme.panelSoft : "transparent"
                    border.width: 1
                    border.color: HyDesignerPageTheme.border

                    Text {
                        anchors.centerIn: parent
                        text: "取消"
                        color: HyDesignerPageTheme.muted
                        font.pixelSize: 13
                        font.family: HyDesignerPageTheme.bodyFont
                    }

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: detailPopup.close()
                        HoverHandler { id: cancelBtnHover }
                    }
                }

                // Install button
                Rectangle {
                    implicitWidth: 110
                    implicitHeight: 36
                    radius: 6
                    color: installDetailHover.hovered ? tokens.colorAccent : HyDesignerPageTheme.highlight

                    Behavior on color { ColorAnimation { duration: 120 } }

                    Text {
                        anchors.centerIn: parent
                        text: "安装模板"
                        color: HyDesignerPageTheme.onAccentText
                        font.pixelSize: 13
                        font.bold: true
                        font.family: HyDesignerPageTheme.bodyFont
                    }

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            if (selectedTemplateIndex >= 0) {
                                console.log("安装模板:", templates[selectedTemplateIndex].title)
                                detailPopup.close()
                            }
                        }
                        HoverHandler { id: installDetailHover }
                    }
                }
            }
        }
    }

    // ═══════════════════════════════════════════════
    // INLINE COMPONENT — TabButton
    // ═══════════════════════════════════════════════
    component TabButton: Rectangle {
        property string text: ""
        property bool active: false
        signal clicked()

        implicitWidth: label.implicitWidth + 20
        implicitHeight: 30
        radius: 6
        color: active ? HyDesignerPageTheme.highlight
               : (tabHover.hovered ? HyDesignerPageTheme.panelSoft : "transparent")

        Behavior on color { ColorAnimation { duration: 120 } }

        Text {
            id: label
            anchors.centerIn: parent
            text: parent.text
            color: active ? HyDesignerPageTheme.onAccentText : HyDesignerPageTheme.muted
            font.pixelSize: 13
            font.bold: active
            font.family: HyDesignerPageTheme.bodyFont
        }

        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onClicked: parent.clicked()
            HoverHandler { id: tabHover }
        }
    }
}

pragma ComponentBehavior: Bound

// P10 页面管理（#1177 第一阶段：目的建设页面）
// 职责：创建、组织和选择页面及其导航关系（IA 基线任务）。
// 交互：新建/选择/重命名/复制/删除页面卡片；搜索过滤；网格/列表视图；
//       选中页面的导航关系（上级/下一页）编辑。
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../prototype"

Rectangle {
    id: root
    color: HyPrototypeTheme.bgLight

    property var pages: [
        { id: "pg-overview", name: "总览画面", kind: "dashboard", modified: "2026-10-20", start: true },
        { id: "pg-pumproom", name: "泵房监控画面", kind: "monitor", modified: "2026-10-21", start: false },
        { id: "pg-alarm", name: "告警画面", kind: "alarm", modified: "2026-10-19", start: false },
        { id: "pg-trend", name: "趋势画面", kind: "trend", modified: "2026-10-18", start: false },
        { id: "pg-report", name: "报表画面", kind: "report", modified: "2026-10-15", start: false }
    ]
    property string selectedId: "pg-pumproom"
    property string searchText: ""
    property bool gridView: true
    property string renameBuffer: ""

    readonly property var kindLabel: ({
        "dashboard": "总览", "monitor": "监控", "alarm": "告警", "trend": "趋势", "report": "报表"
    })

    function visiblePages() {
        const t = root.searchText.trimmed()
        if (!t) return root.pages
        return root.pages.filter(function (p) { return p.name.indexOf(t) >= 0 })
    }
    function selectedPage() {
        for (let i = 0; i < root.pages.length; ++i) if (root.pages[i].id === root.selectedId) return root.pages[i]
        return null
    }
    function patchSelected(fields) {
        const next = root.pages.slice()
        for (let i = 0; i < next.length; ++i) {
            if (next[i].id === root.selectedId) { next[i] = Object.assign({}, next[i], fields); break }
        }
        root.pages = next
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: HyPrototypeTheme.marginPage + 6
        spacing: HyPrototypeTheme.spacingMd

        RowLayout {
            Layout.fillWidth: true
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2
                Text {
                    text: "P10 · 页面管理"
                    color: HyPrototypeTheme.textPrimary
                    font.family: HyPrototypeTheme.headingFont
                    font.pixelSize: 18
                    font.bold: true
                }
                Text {
                    text: "创建、组织和选择页面及其导航关系；页面身份稳定，跨工作区保持选择上下文。"
                    color: HyPrototypeTheme.textSecondary
                    font.family: HyPrototypeTheme.bodyFont
                    font.pixelSize: 12
                }
            }
        }

        // ── 工具条 ──────────────────────────────────────────────────────
        RowLayout {
            Layout.fillWidth: true
            spacing: HyPrototypeTheme.spacingSm

            Rectangle {
                implicitWidth: newBtnText.implicitWidth + 24
                implicitHeight: 30
                radius: HyPrototypeTheme.radiusSm
                color: HyPrototypeTheme.primaryBlue
                Text {
                    id: newBtnText
                    anchors.centerIn: parent
                    text: "＋ 新建页面"
                    color: HyPrototypeTheme.onAccentText
                    font.family: HyPrototypeTheme.bodyFont
                    font.pixelSize: 12
                }
                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        const n = root.pages.length + 1
                        const p = { id: "pg-new-" + n, name: "新页面 " + n, kind: "monitor", modified: "2026-10-22", start: false }
                        root.pages = root.pages.concat([p])
                        root.selectedId = p.id
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.maximumWidth: 280
                implicitHeight: 30
                radius: HyPrototypeTheme.radiusSm
                color: HyPrototypeTheme.bgLight
                border.color: HyPrototypeTheme.borderLight
                border.width: 1
                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 8
                    anchors.rightMargin: 8
                    spacing: 6
                    Text { text: "⌕"; color: HyPrototypeTheme.textSecondary; font.pixelSize: 13 }
                    TextInput {
                        Layout.fillWidth: true
                        text: root.searchText
                        color: HyPrototypeTheme.textPrimary
                        font.family: HyPrototypeTheme.bodyFont
                        font.pixelSize: 12
                        selectByMouse: true
                        onTextEdited: root.searchText = text
                    }
                }
            }

            Item { Layout.fillWidth: true }

            Rectangle {
                implicitWidth: viewBtnText.implicitWidth + 24
                implicitHeight: 30
                radius: HyPrototypeTheme.radiusSm
                color: HyPrototypeTheme.bgLight
                border.color: HyPrototypeTheme.borderLight
                border.width: 1
                Text {
                    id: viewBtnText
                    anchors.centerIn: parent
                    text: root.gridView ? "切换为列表" : "切换为网格"
                    color: HyPrototypeTheme.textPrimary
                    font.family: HyPrototypeTheme.bodyFont
                    font.pixelSize: 12
                }
                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: root.gridView = !root.gridView
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: HyPrototypeTheme.spacingMd

            // ── 页面网格 / 列表 ─────────────────────────────────────────
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                radius: HyPrototypeTheme.radiusLg
                color: HyPrototypeTheme.panelLight
                border.color: HyPrototypeTheme.borderLight
                border.width: 1

                ScrollView {
                    id: pageScroll
                    anchors.fill: parent
                    anchors.margins: HyPrototypeTheme.spacingMd
                    clip: true

                    GridLayout {
                        visible: root.gridView
                        width: pageScroll.width
                        columns: Math.max(2, Math.floor(width / 260))
                        columnSpacing: HyPrototypeTheme.spacingSm
                        rowSpacing: HyPrototypeTheme.spacingSm

                        Repeater {
                            model: root.visiblePages()
                            delegate: Rectangle {
                                required property var modelData
                                Layout.fillWidth: true
                                Layout.preferredHeight: 108
                                radius: HyPrototypeTheme.radiusMd
                                color: modelData.id === root.selectedId ? HyPrototypeTheme.tableRowHover : HyPrototypeTheme.bgLight
                                border.color: modelData.id === root.selectedId ? HyPrototypeTheme.primaryBlue : HyPrototypeTheme.borderLight
                                border.width: 1
                                ColumnLayout {
                                    anchors.fill: parent
                                    anchors.margins: 10
                                    spacing: 6
                                    RowLayout {
                                        Layout.fillWidth: true
                                        spacing: 6
                                        Rectangle {
                                            implicitWidth: kindText.implicitWidth + 12
                                            implicitHeight: 20
                                            radius: 10
                                            color: HyPrototypeTheme.primaryBlue
                                            Text {
                                                id: kindText
                                                anchors.centerIn: parent
                                                text: root.kindLabel[modelData.kind] || modelData.kind
                                                color: HyPrototypeTheme.onAccentText
                                                font.family: HyPrototypeTheme.bodyFont
                                                font.pixelSize: 10
                                            }
                                        }
                                        Text {
                                            visible: modelData.start
                                            text: "起始页"
                                            color: HyPrototypeTheme.success
                                            font.family: HyPrototypeTheme.bodyFont
                                            font.pixelSize: 10
                                        }
                                        Item { Layout.fillWidth: true }
                                        Text {
                                            text: modelData.modified
                                            color: HyPrototypeTheme.textSecondary
                                            font.family: HyPrototypeTheme.monoFont
                                            font.pixelSize: 10
                                        }
                                    }
                                    Text {
                                        Layout.fillWidth: true
                                        text: modelData.name
                                        color: HyPrototypeTheme.textPrimary
                                        font.family: HyPrototypeTheme.bodyFont
                                        font.pixelSize: 14
                                        font.bold: true
                                        elide: Text.ElideRight
                                    }
                                    Item { Layout.fillHeight: true }
                                    RowLayout {
                                        Layout.fillWidth: true
                                        spacing: 12
                                        Text {
                                            text: "复制"
                                            color: HyPrototypeTheme.primaryBlue
                                            font.family: HyPrototypeTheme.bodyFont
                                            font.pixelSize: 11
                                            MouseArea {
                                                anchors.fill: parent
                                                cursorShape: Qt.PointingHandCursor
                                                onClicked: {
                                                    const n = root.pages.length + 1
                                                    const p = Object.assign({}, modelData, {
                                                        id: "pg-copy-" + n, name: modelData.name + " 副本", start: false
                                                    })
                                                    root.pages = root.pages.concat([p])
                                                }
                                            }
                                        }
                                        Text {
                                            text: "删除"
                                            color: HyPrototypeTheme.dangerRed
                                            font.family: HyPrototypeTheme.bodyFont
                                            font.pixelSize: 11
                                            MouseArea {
                                                anchors.fill: parent
                                                cursorShape: Qt.PointingHandCursor
                                                onClicked: {
                                                    const next = []
                                                    for (let i = 0; i < root.pages.length; ++i)
                                                        if (root.pages[i].id !== modelData.id) next.push(root.pages[i])
                                                    root.pages = next
                                                    if (root.selectedId === modelData.id)
                                                        root.selectedId = next.length > 0 ? next[0].id : ""
                                                }
                                            }
                                        }
                                    }
                                }
                                MouseArea {
                                    anchors.fill: parent
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: root.selectedId = modelData.id
                                }
                            }
                        }
                    }

                    // 列表视图
                    ListView {
                        visible: !root.gridView
                        width: pageScroll.width
                        model: root.visiblePages()
                        spacing: 4
                        delegate: Rectangle {
                            required property var modelData
                            width: ListView.view.width
                            implicitHeight: 40
                            radius: HyPrototypeTheme.radiusSm
                            color: modelData.id === root.selectedId ? HyPrototypeTheme.tableRowHover : HyPrototypeTheme.bgLight
                            border.color: modelData.id === root.selectedId ? HyPrototypeTheme.primaryBlue : HyPrototypeTheme.borderLight
                            border.width: 1
                            RowLayout {
                                anchors.fill: parent
                                anchors.margins: 8
                                spacing: 10
                                Text {
                                    Layout.fillWidth: true
                                    text: modelData.name + (modelData.start ? "（起始页）" : "")
                                    color: HyPrototypeTheme.textPrimary
                                    font.family: HyPrototypeTheme.bodyFont
                                    font.pixelSize: 12
                                    elide: Text.ElideRight
                                }
                                Text {
                                    text: root.kindLabel[modelData.kind] || modelData.kind
                                    color: HyPrototypeTheme.textSecondary
                                    font.family: HyPrototypeTheme.bodyFont
                                    font.pixelSize: 11
                                }
                                Text {
                                    text: modelData.modified
                                    color: HyPrototypeTheme.textSecondary
                                    font.family: HyPrototypeTheme.monoFont
                                    font.pixelSize: 11
                                }
                            }
                            MouseArea {
                                anchors.fill: parent
                                cursorShape: Qt.PointingHandCursor
                                onClicked: root.selectedId = modelData.id
                            }
                        }
                    }

                    Text {
                        visible: root.visiblePages().length === 0
                        text: root.pages.length === 0 ? "暂无页面，点击「新建页面」开始。" : "没有匹配「" + root.searchText + "」的页面。"
                        color: HyPrototypeTheme.textSecondary
                        font.family: HyPrototypeTheme.bodyFont
                        font.pixelSize: 12
                        horizontalAlignment: Text.AlignHCenter
                    }
                }
            }

            // ── 右：选中页面属性与导航 ──────────────────────────────────
            Rectangle {
                Layout.preferredWidth: 300
                Layout.fillHeight: true
                radius: HyPrototypeTheme.radiusLg
                color: HyPrototypeTheme.panelLight
                border.color: HyPrototypeTheme.borderLight
                border.width: 1
                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: HyPrototypeTheme.spacingMd
                    spacing: HyPrototypeTheme.spacingSm

                    Text {
                        text: "页面属性"
                        color: HyPrototypeTheme.textPrimary
                        font.family: HyPrototypeTheme.bodyFont
                        font.pixelSize: 13
                        font.bold: true
                    }

                    Text {
                        text: "名称"
                        color: HyPrototypeTheme.textSecondary
                        font.family: HyPrototypeTheme.bodyFont
                        font.pixelSize: 11
                    }
                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 30
                        radius: HyPrototypeTheme.radiusSm
                        color: HyPrototypeTheme.bgLight
                        border.color: HyPrototypeTheme.borderLight
                        border.width: 1
                        TextInput {
                            id: nameInput
                            anchors.fill: parent
                            anchors.margins: 8
                            text: root.selectedPage() ? root.selectedPage().name : ""
                            color: HyPrototypeTheme.textPrimary
                            font.family: HyPrototypeTheme.bodyFont
                            font.pixelSize: 12
                            selectByMouse: true
                            onTextEdited: root.patchSelected({ name: text })
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 30
                        radius: HyPrototypeTheme.radiusSm
                        color: (root.selectedPage() && root.selectedPage().start) ? HyPrototypeTheme.borderLight : HyPrototypeTheme.primaryBlue
                        Text {
                            anchors.centerIn: parent
                            text: (root.selectedPage() && root.selectedPage().start) ? "✓ 起始页面" : "设为起始页面"
                            color: HyPrototypeTheme.onAccentText
                            font.family: HyPrototypeTheme.bodyFont
                            font.pixelSize: 12
                        }
                        MouseArea {
                            anchors.fill: parent
                            enabled: !!(root.selectedPage() && !root.selectedPage().start)
                            cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                            onClicked: {
                                const next = root.pages.slice()
                                for (let i = 0; i < next.length; ++i)
                                    next[i] = Object.assign({}, next[i], { start: next[i].id === root.selectedId })
                                root.pages = next
                            }
                        }
                    }

                    Text {
                        Layout.topMargin: HyPrototypeTheme.spacingSm
                        text: "导航关系"
                        color: HyPrototypeTheme.textPrimary
                        font.family: HyPrototypeTheme.bodyFont
                        font.pixelSize: 12
                        font.bold: true
                    }
                    Repeater {
                        model: [
                            { role: "上级", hint: "泵房监控画面 → 总览画面" },
                            { role: "下一页", hint: "泵房监控画面 → 告警画面" }
                        ]
                        delegate: Rectangle {
                            required property var modelData
                            Layout.fillWidth: true
                            implicitHeight: 46
                            radius: HyPrototypeTheme.radiusSm
                            color: HyPrototypeTheme.bgLight
                            border.color: HyPrototypeTheme.borderLight
                            border.width: 1
                            RowLayout {
                                anchors.fill: parent
                                anchors.margins: 8
                                Text {
                                    Layout.preferredWidth: 48
                                    text: modelData.role
                                    color: HyPrototypeTheme.textSecondary
                                    font.family: HyPrototypeTheme.bodyFont
                                    font.pixelSize: 11
                                }
                                Text {
                                    Layout.fillWidth: true
                                    text: modelData.hint
                                    color: HyPrototypeTheme.textPrimary
                                    font.family: HyPrototypeTheme.bodyFont
                                    font.pixelSize: 11
                                    wrapMode: Text.WordWrap
                                }
                            }
                        }
                    }
                    Text {
                        Layout.fillWidth: true
                        text: "导航关系在 P05 工程结构与导航配置中维护；此处只读展示。"
                        color: HyPrototypeTheme.textSecondary
                        font.family: HyPrototypeTheme.bodyFont
                        font.pixelSize: 10
                        wrapMode: Text.WordWrap
                    }
                    Item { Layout.fillHeight: true }
                }
            }
        }
    }
}

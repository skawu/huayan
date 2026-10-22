pragma ComponentBehavior: Bound

// P05 工程结构与导航配置（#1177 第一阶段：目的建设页面）
// 职责：管理工程结构和导航关系，不建立第二工程事实源（IA 基线任务）。
// 交互：结构树选择节点 → 右侧配置该节点的导航目标（增/删/排序）→ 起始页设置。
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../prototype"

Rectangle {
    id: root
    color: HyPrototypeTheme.bgLight

    // 结构树：北翼中央泵房监控工程（mock）
    property var tree: [
        { id: "n-root", label: "北翼中央泵房监控工程", kind: "project", depth: 0, children: [
            { id: "n-ws-project", label: "项目工作区", kind: "workspace", depth: 1, children: [] },
            { id: "n-ws-model", label: "模型工作区", kind: "workspace", depth: 1, children: [
                { id: "n-m-pump", label: "PumpUnit（模型定义）", kind: "model", depth: 2, children: [] },
                { id: "n-m-tank", label: "TankUnit（模型定义）", kind: "model", depth: 2, children: [] }
            ]},
            { id: "n-ws-screen", label: "画面工作区", kind: "workspace", depth: 1, children: [
                { id: "n-p-overview", label: "总览画面", kind: "page", depth: 2, children: [] },
                { id: "n-p-pumproom", label: "泵房监控画面", kind: "page", depth: 2, children: [] },
                { id: "n-p-alarm", label: "告警画面", kind: "page", depth: 2, children: [] }
            ]},
            { id: "n-ws-data", label: "数据工作区", kind: "workspace", depth: 1, children: [] }
        ]}
    ]
    property string selectedId: "n-p-pumproom"
    property string startPageId: "n-p-overview"
    // 选中节点的导航目标（页面 id 列表，有序）
    property var navTargets: ["n-p-overview", "n-p-alarm"]

    readonly property var kindMeta: ({
        "project": { label: "工程", color: HyPrototypeTheme.primaryBlue },
        "workspace": { label: "工作区", color: HyPrototypeTheme.primaryBlueDark },
        "model": { label: "模型", color: HyPrototypeTheme.success },
        "page": { label: "画面", color: HyPrototypeTheme.warning }
    })

    function flatten(nodes, out) {
        for (let i = 0; i < nodes.length; ++i) {
            out.push(nodes[i])
            flatten(nodes[i].children, out)
        }
        return out
    }
    function allNodes() { return flatten(root.tree, []) }
    function nodeById(id) {
        const nodes = allNodes()
        for (let i = 0; i < nodes.length; ++i) if (nodes[i].id === id) return nodes[i]
        return null
    }
    function selectedNode() { return nodeById(root.selectedId) }
    function labelOf(id) { const n = nodeById(id); return n ? n.label : id }
    function pageNodes() {
        return allNodes().filter(function (n) { return n.kind === "page" })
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
                    text: "P05 · 工程结构与导航配置"
                    color: HyPrototypeTheme.textPrimary
                    font.family: HyPrototypeTheme.headingFont
                    font.pixelSize: 18
                    font.bold: true
                }
                Text {
                    text: "管理工程结构和导航关系；结构与画面的事实源唯一，本页只配置导航投影。"
                    color: HyPrototypeTheme.textSecondary
                    font.family: HyPrototypeTheme.bodyFont
                    font.pixelSize: 12
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: HyPrototypeTheme.spacingMd

            // ── 左：结构树 ──────────────────────────────────────────────
            Rectangle {
                Layout.preferredWidth: 400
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
                        text: "工程结构"
                        color: HyPrototypeTheme.textPrimary
                        font.family: HyPrototypeTheme.bodyFont
                        font.pixelSize: 13
                        font.bold: true
                    }
                    ScrollView {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        ListView {
                            id: treeView
                            model: root.allNodes()
                            spacing: 2
                            delegate: Rectangle {
                                required property var modelData
                                property int indent: modelData.depth * 18
                                x: indent
                                width: treeView.width - indent
                                implicitHeight: 32
                                radius: HyPrototypeTheme.radiusSm
                                color: modelData.id === root.selectedId
                                    ? HyPrototypeTheme.tableRowHover : "transparent"
                                border.color: modelData.id === root.selectedId ? HyPrototypeTheme.primaryBlue : "transparent"
                                border.width: 1
                                RowLayout {
                                    anchors.fill: parent
                                    anchors.leftMargin: 8
                                    anchors.rightMargin: 8
                                    spacing: 8
                                    Rectangle {
                                        Layout.alignment: Qt.AlignVCenter
                                        width: 8; height: 8; radius: 4
                                        color: root.kindMeta[modelData.kind] ? root.kindMeta[modelData.kind].color : HyPrototypeTheme.textSecondary
                                    }
                                    Text {
                                        Layout.fillWidth: true
                                        text: modelData.label
                                        color: HyPrototypeTheme.textPrimary
                                        font.family: HyPrototypeTheme.bodyFont
                                        font.pixelSize: 12
                                        elide: Text.ElideRight
                                    }
                                    Text {
                                        text: root.kindMeta[modelData.kind] ? root.kindMeta[modelData.kind].label : ""
                                        color: HyPrototypeTheme.textSecondary
                                        font.family: HyPrototypeTheme.bodyFont
                                        font.pixelSize: 10
                                    }
                                    Text {
                                        visible: modelData.id === root.startPageId
                                        text: "起始"
                                        color: HyPrototypeTheme.success
                                        font.family: HyPrototypeTheme.bodyFont
                                        font.pixelSize: 10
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
                }
            }

            // ── 右：导航关系配置 ────────────────────────────────────────
            Rectangle {
                Layout.fillWidth: true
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
                        text: "导航关系 · " + (root.selectedNode() ? root.selectedNode().label : "未选择")
                        color: HyPrototypeTheme.textPrimary
                        font.family: HyPrototypeTheme.bodyFont
                        font.pixelSize: 13
                        font.bold: true
                    }
                    Text {
                        Layout.fillWidth: true
                        visible: !root.selectedNode() || root.selectedNode().kind !== "page"
                        text: "选择左侧的「画面」节点配置其导航目标；工程/工作区/模型节点使用默认层级导航。"
                        color: HyPrototypeTheme.textSecondary
                        font.family: HyPrototypeTheme.bodyFont
                        font.pixelSize: 12
                        wrapMode: Text.WordWrap
                    }

                    // 导航目标列表（仅画面节点）
                    ListView {
                        visible: !!root.selectedNode() && root.selectedNode().kind === "page"
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        spacing: 6
                        model: root.navTargets
                        delegate: Rectangle {
                            required property var modelData
                            required property int index
                            width: ListView.view.width
                            implicitHeight: 36
                            radius: HyPrototypeTheme.radiusSm
                            color: HyPrototypeTheme.bgLight
                            border.color: HyPrototypeTheme.borderLight
                            border.width: 1
                            RowLayout {
                                anchors.fill: parent
                                anchors.margins: 8
                                spacing: 6
                                Text {
                                    text: (index + 1) + "."
                                    color: HyPrototypeTheme.textSecondary
                                    font.family: HyPrototypeTheme.monoFont
                                    font.pixelSize: 11
                                }
                                Text {
                                    Layout.fillWidth: true
                                    text: root.labelOf(modelData)
                                    color: HyPrototypeTheme.textPrimary
                                    font.family: HyPrototypeTheme.bodyFont
                                    font.pixelSize: 12
                                    elide: Text.ElideRight
                                }
                                Text {
                                    text: "↑"
                                    color: index > 0 ? HyPrototypeTheme.primaryBlue : HyPrototypeTheme.borderLight
                                    font.family: HyPrototypeTheme.bodyFont
                                    font.pixelSize: 13
                                    MouseArea {
                                        anchors.fill: parent
                                        enabled: index > 0
                                        cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                                        onClicked: {
                                            const next = root.navTargets.slice()
                                            const tmp = next[index - 1]
                                            next[index - 1] = next[index]
                                            next[index] = tmp
                                            root.navTargets = next
                                        }
                                    }
                                }
                                Text {
                                    text: "↓"
                                    color: index < root.navTargets.length - 1 ? HyPrototypeTheme.primaryBlue : HyPrototypeTheme.borderLight
                                    font.family: HyPrototypeTheme.bodyFont
                                    font.pixelSize: 13
                                    MouseArea {
                                        anchors.fill: parent
                                        enabled: index < root.navTargets.length - 1
                                        cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                                        onClicked: {
                                            const next = root.navTargets.slice()
                                            const tmp = next[index + 1]
                                            next[index + 1] = next[index]
                                            next[index] = tmp
                                            root.navTargets = next
                                        }
                                    }
                                }
                                Text {
                                    text: "移除"
                                    color: HyPrototypeTheme.dangerRed
                                    font.family: HyPrototypeTheme.bodyFont
                                    font.pixelSize: 11
                                    MouseArea {
                                        anchors.fill: parent
                                        cursorShape: Qt.PointingHandCursor
                                        onClicked: {
                                            const next = []
                                            for (let i = 0; i < root.navTargets.length; ++i)
                                                if (i !== index) next.push(root.navTargets[i])
                                            root.navTargets = next
                                        }
                                    }
                                }
                            }
                        }
                        Text {
                            visible: root.navTargets.length === 0
                            text: "暂无导航目标。"
                            color: HyPrototypeTheme.textSecondary
                            font.family: HyPrototypeTheme.bodyFont
                            font.pixelSize: 12
                            horizontalAlignment: Text.AlignHCenter
                        }
                    }

                    // 添加导航目标
                    RowLayout {
                        visible: !!root.selectedNode() && root.selectedNode().kind === "page"
                        Layout.fillWidth: true
                        spacing: 8
                        ComboBox {
                            id: targetCombo
                            Layout.fillWidth: true
                            implicitHeight: 30
                            model: root.pageNodes().filter(function (n) {
                                return n.id !== root.selectedId && root.navTargets.indexOf(n.id) < 0
                            }).map(function (n) { return n.label })
                            property var chosenId: ""
                            onActivated: {
                                const pages = root.pageNodes().filter(function (n) {
                                    return n.id !== root.selectedId && root.navTargets.indexOf(n.id) < 0
                                })
                                chosenId = pages[currentIndex] ? pages[currentIndex].id : ""
                            }
                        }
                        Rectangle {
                            implicitWidth: 56
                            implicitHeight: 30
                            radius: HyPrototypeTheme.radiusSm
                            color: targetCombo.chosenId ? HyPrototypeTheme.primaryBlue : HyPrototypeTheme.borderLight
                            Text {
                                anchors.centerIn: parent
                                text: "添加"
                                color: HyPrototypeTheme.onAccentText
                                font.family: HyPrototypeTheme.bodyFont
                                font.pixelSize: 12
                            }
                            MouseArea {
                                anchors.fill: parent
                                enabled: targetCombo.chosenId !== ""
                                cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                                onClicked: {
                                    root.navTargets = root.navTargets.concat([targetCombo.chosenId])
                                    targetCombo.chosenId = ""
                                }
                            }
                        }
                    }

                    // 起始页
                    RowLayout {
                        Layout.fillWidth: true
                        Layout.topMargin: HyPrototypeTheme.spacingSm
                        spacing: 8
                        Text {
                            text: "起始画面"
                            color: HyPrototypeTheme.textSecondary
                            font.family: HyPrototypeTheme.bodyFont
                            font.pixelSize: 12
                        }
                        ComboBox {
                            Layout.fillWidth: true
                            implicitHeight: 30
                            model: root.pageNodes().map(function (n) { return n.label })
                            currentIndex: {
                                const pages = root.pageNodes()
                                for (let i = 0; i < pages.length; ++i) if (pages[i].id === root.startPageId) return i
                                return 0
                            }
                            onActivated: {
                                const pages = root.pageNodes()
                                if (pages[currentIndex]) root.startPageId = pages[currentIndex].id
                            }
                        }
                    }
                }
            }
        }
    }
}

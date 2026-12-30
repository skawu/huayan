pragma ComponentBehavior: Bound

// 工程结构只读投影，不提供未接入权威工程的数据编辑。
// 起始画面由画面管理器统一维护；导航关系未具备持久化能力前不展示猜测值。
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Huayan.DesignSystem 1.0

Rectangle {
    id: root
    color: HyTokens.surfacePanel

    // 结构树：由真实工程注入（projectName / realPages），不缓存固定演示工程。
    property string projectName: ""
    property var realPages: []
    readonly property var tree: [
        {
            id: "root",
            label: root.projectName || "未打开工程",
            kind: "project",
            depth: 0,
            children: [
                {
                    id: "ws-pages",
                    label: "画面工作区",
                    kind: "workspace",
                    depth: 1,
                    children: root.realPages.map(function (p) {
                        return { id: p.id, label: p.label, kind: "page", depth: 2, children: [] }
                    })
                }
            ]
        }
    ]
    property string selectedId: root.realPages.length > 0 ? root.realPages[0].id : ""
    property string startPageId: ""
    signal openPageManagerRequested()

    readonly property var kindMeta: ({
        "project": { label: "工程", color: HyTokens.brandPrimary },
        "workspace": { label: "工作区", color: HyTokens.brandPrimaryDark },
        "model": { label: "模型", color: HyTokens.stateGood },
        "page": { label: "画面", color: HyTokens.stateWarning }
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
        anchors.margins: HyTokens.spaceMd + 6
        spacing: HyTokens.spaceMd

        RowLayout {
            Layout.fillWidth: true
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2
                Text {
                    text: "工程结构"
                    color: HyTokens.textPrimary
                    font.family: HyTokens.fontFamily
                    font.pixelSize: 18
                    font.bold: true
                }
                Text {
                    text: "查看工程画面及真实起始画面；在画面管理中修改画面设置。"
                    color: HyTokens.textSecondary
                    font.family: HyTokens.fontFamily
                    font.pixelSize: 12
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: HyTokens.spaceMd

            // ── 左：结构树 ──────────────────────────────────────────────
            Rectangle {
                Layout.preferredWidth: 400
                Layout.fillHeight: true
                radius: HyTokens.radiusLg
                color: HyTokens.surfacePanelLight
                border.color: HyTokens.borderSubtleLight
                border.width: 1
                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: HyTokens.spaceMd
                    spacing: HyTokens.spaceSm
                    Text {
                        text: "工程结构"
                        color: HyTokens.textPrimary
                        font.family: HyTokens.fontFamily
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
                                radius: HyTokens.radiusSm
                                color: modelData.id === root.selectedId
                                    ? HyTokens.selectionBackground : "transparent"
                                border.color: modelData.id === root.selectedId ? HyTokens.brandPrimary : "transparent"
                                border.width: 1
                                RowLayout {
                                    anchors.fill: parent
                                    anchors.leftMargin: 8
                                    anchors.rightMargin: 8
                                    spacing: 8
                                    Rectangle {
                                        Layout.alignment: Qt.AlignVCenter
                                        width: 8; height: 8; radius: 4
                                        color: HyTokens.selectedForeground(modelData.id === root.selectedId, root.kindMeta[modelData.kind] ? root.kindMeta[modelData.kind].color : HyTokens.textSecondary)
                                    }
                                    Text {
                                        Layout.fillWidth: true
                                        text: modelData.label
                                        color: HyTokens.selectedForeground(modelData.id === root.selectedId, HyTokens.textPrimary)
                                        font.family: HyTokens.fontFamily
                                        font.pixelSize: 12
                                        elide: Text.ElideRight
                                    }
                                    Text {
                                        text: root.kindMeta[modelData.kind] ? root.kindMeta[modelData.kind].label : ""
                                        color: HyTokens.selectedForeground(modelData.id === root.selectedId, HyTokens.textSecondary)
                                        font.family: HyTokens.fontFamily
                                        font.pixelSize: 10
                                    }
                                    Text {
                                        visible: modelData.id === root.startPageId
                                        text: "起始"
                                        color: HyTokens.selectedForeground(modelData.id === root.selectedId, HyTokens.stateGood)
                                        font.family: HyTokens.fontFamily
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

            // 只显示权威工程事实，不推断和编辑尚未持久化的导航关系。
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                radius: HyTokens.radiusLg
                color: HyTokens.surfacePanelLight
                border.color: HyTokens.borderSubtleLight
                border.width: 1
                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: HyTokens.spaceMd
                    spacing: HyTokens.spaceSm
                    Text {
                        Layout.fillWidth: true
                        text: "画面设置"
                        color: HyTokens.textPrimary
                        font.family: HyTokens.fontFamily
                        font.pixelSize: 13
                        font.bold: true
                    }
                    Text {
                        Layout.fillWidth: true
                        objectName: "projectStructureEntryPage"
                        text: "起始画面：" + (root.startPageId && root.nodeById(root.startPageId)
                            ? root.labelOf(root.startPageId) : "未设置或不可用")
                        color: HyTokens.textPrimary
                        font.family: HyTokens.fontFamily
                        wrapMode: Text.WordWrap
                    }
                    Text {
                        Layout.fillWidth: true
                        text: "画面之间的导航关系暂不支持配置。可在画面管理中设置起始画面、增删和组织现有画面。"
                        color: HyTokens.textSecondary
                        font.family: HyTokens.fontFamily
                        font.pixelSize: 12
                        wrapMode: Text.WordWrap
                    }
                    Button {
                        objectName: "projectStructureOpenPageManager"
                        text: "打开画面管理"
                        enabled: root.projectName.length > 0
                        Accessible.name: text
                        onClicked: root.openPageManagerRequested()
                    }
                    Item { Layout.fillHeight: true }
                }
            }
        }
    }
}

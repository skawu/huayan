pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Huayan.DesignSystem 1.0
import "../workspaces" as Workspaces

ApplicationWindow {
    id: root
    objectName: "HyDesignerShell"

    width: 1920
    height: 1080
    minimumWidth: 1280
    minimumHeight: 720
    visible: true
    title: "Huayan Designer"
    color: HyTokens.surfaceCanvas

    readonly property int workspaceCount: 7
    readonly property int pageCount: 23
    readonly property int activityBarWidth: 72
    readonly property int contextTreeWidth: 248
    readonly property int inspectorWidth: 320
    readonly property int problemsHeight: 156

    property string activeWorkspaceId: "project"
    property string activePageId: "P04"
    property string activeInspectorTab: "properties"
    property string selectedObjectId: ""
    property string selectedProblemId: ""
    property var lastPageByWorkspace: ({ "project": "P04" })
    property var openTabs: ["P04"]
    property bool problemsVisible: true

    readonly property var workspaceCatalog: [
        {
            id: "project",
            label: "项目",
            shortLabel: "项",
            pages: [
                { id: "P01", title: "启动与项目选择", state: "empty" },
                { id: "P02", title: "新建工程向导", state: "blocked" },
                { id: "P03", title: "工程导入与迁移", state: "blocked" },
                { id: "P04", title: "项目驾驶舱", state: "empty" },
                { id: "P05", title: "工程结构与导航配置", state: "blocked" },
                { id: "P06", title: "项目设置", state: "read-only" }
            ]
        },
        {
            id: "model",
            label: "模型",
            shortLabel: "模",
            pages: [
                { id: "P07", title: "模型浏览器", state: "empty" },
                { id: "P08", title: "模型定义编辑器", state: "blocked" },
                { id: "P09", title: "模型实例配置", state: "blocked" }
            ]
        },
        {
            id: "screen",
            label: "画面",
            shortLabel: "画",
            pages: [
                { id: "P10", title: "页面管理", state: "empty" },
                { id: "P11", title: "画面画布编辑器", state: "blocked" },
                { id: "P12", title: "组件与图元资产浏览", state: "blocked" }
            ]
        },
        {
            id: "data",
            label: "数据",
            shortLabel: "数",
            pages: [
                { id: "P13", title: "数据源管理", state: "blocked" },
                { id: "P14", title: "Tag 与点位映射", state: "blocked" },
                { id: "P15", title: "Binding 编辑器", state: "blocked" }
            ]
        },
        {
            id: "logic",
            label: "逻辑",
            shortLabel: "逻",
            pages: [
                { id: "P16", title: "逻辑与动作编辑器", state: "blocked" },
                { id: "P17", title: "告警规则编辑器", state: "blocked" },
                { id: "P18", title: "历史策略与趋势编辑器", state: "blocked" }
            ]
        },
        {
            id: "run",
            label: "运行配置",
            shortLabel: "运",
            pages: [
                { id: "P19", title: "校验与问题中心", state: "empty" },
                { id: "P20", title: "预览与仿真", state: "disabled" },
                { id: "P21", title: "在线诊断", state: "read-only" }
            ]
        },
        {
            id: "publish",
            label: "发布",
            shortLabel: "发",
            pages: [
                { id: "P22", title: "部署目标与发布配置", state: "blocked" },
                { id: "P23", title: "构建、发布与证据", state: "disabled" }
            ]
        }
    ]

    readonly property var activeWorkspace: workspaceById(activeWorkspaceId)
    readonly property var activePages: activeWorkspace ? activeWorkspace.pages : []
    readonly property var activePage: pageById(activePageId)

    function workspaceById(workspaceId) {
        for (let i = 0; i < workspaceCatalog.length; ++i) {
            if (workspaceCatalog[i].id === workspaceId)
                return workspaceCatalog[i]
        }
        return null
    }

    function pageById(pageId) {
        for (let i = 0; i < workspaceCatalog.length; ++i) {
            const pages = workspaceCatalog[i].pages
            for (let j = 0; j < pages.length; ++j) {
                if (pages[j].id === pageId)
                    return pages[j]
            }
        }
        return null
    }

    function workspaceIdForPage(pageId) {
        for (let i = 0; i < workspaceCatalog.length; ++i) {
            const pages = workspaceCatalog[i].pages
            for (let j = 0; j < pages.length; ++j) {
                if (pages[j].id === pageId)
                    return workspaceCatalog[i].id
            }
        }
        return ""
    }

    function workspaceIds() {
        const ids = []
        for (let i = 0; i < workspaceCatalog.length; ++i)
            ids.push(workspaceCatalog[i].id)
        return ids
    }

    function pageIds() {
        const ids = []
        for (let i = 0; i < workspaceCatalog.length; ++i) {
            const pages = workspaceCatalog[i].pages
            for (let j = 0; j < pages.length; ++j)
                ids.push(pages[j].id)
        }
        return ids
    }

    function activateWorkspace(workspaceId) {
        const workspace = workspaceById(workspaceId)
        if (!workspace)
            return false

        const nextLastPages = Object.assign({}, lastPageByWorkspace)
        nextLastPages[activeWorkspaceId] = activePageId
        const rememberedPage = nextLastPages[workspaceId]
        activeWorkspaceId = workspaceId
        lastPageByWorkspace = nextLastPages
        return activatePage(rememberedPage || workspace.pages[0].id)
    }

    function activatePage(pageId) {
        const page = pageById(pageId)
        if (!page)
            return false

        const workspaceId = workspaceIdForPage(pageId)
        const nextLastPages = Object.assign({}, lastPageByWorkspace)

        // 页签路由可直接跳到其它工作区的页面。跳转前必须先记录被离开工作区的
        // 当前页，否则该工作区的上下文会退回到过期的历史页。
        if (activeWorkspaceId.length > 0 && activePageId.length > 0)
            nextLastPages[activeWorkspaceId] = activePageId

        if (workspaceId.length > 0)
            activeWorkspaceId = workspaceId
        activePageId = pageId

        nextLastPages[activeWorkspaceId] = pageId
        lastPageByWorkspace = nextLastPages

        if (openTabs.indexOf(pageId) === -1)
            openTabs = openTabs.concat([pageId])
        return true
    }

    header: Rectangle {
        implicitHeight: 56
        color: HyTokens.surfacePanel
        border.color: HyTokens.borderSubtle
        border.width: HyTokens.borderWidthDefault

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: HyTokens.spaceLg
            anchors.rightMargin: HyTokens.spaceLg
            spacing: HyTokens.spaceMd

            Rectangle {
                width: 32
                height: 32
                radius: HyTokens.radiusMd
                color: HyTokens.brandPrimary

                Text {
                    anchors.centerIn: parent
                    text: "H"
                    color: HyTokens.textOnAccent
                    font.family: HyTokens.fontFamily
                    font.pixelSize: HyTokens.fontSizePanelTitle
                    font.weight: HyTokens.fontWeightTitle
                }
            }

            ColumnLayout {
                spacing: 0

                Text {
                    text: "Huayan Designer"
                    color: HyTokens.textPrimary
                    font.family: HyTokens.fontFamily
                    font.pixelSize: HyTokens.fontSizePanelTitle
                    font.weight: HyTokens.fontWeightTitle
                }

                Text {
                    text: "模型驱动工业应用工程 IDE"
                    color: HyTokens.textSecondary
                    font.family: HyTokens.fontFamily
                    font.pixelSize: HyTokens.fontSizeCaption
                }
            }

            Rectangle {
                Layout.leftMargin: HyTokens.spaceMd
                width: 1
                height: 28
                color: HyTokens.borderSubtle
            }

            Text {
                Layout.fillWidth: true
                text: "未打开工程"
                color: HyTokens.textSecondary
                font.family: HyTokens.fontFamily
                font.pixelSize: HyTokens.fontSizeBody
            }

            Repeater {
                model: ["新建", "打开", "保存", "校验", "预览", "发布"]

                delegate: HyToolButton {
                    required property string modelData
                    text: modelData
                    enabled: false
                    opacity: 0.72
                }
            }
        }
    }

    footer: Rectangle {
        implicitHeight: 28
        color: HyTokens.surfacePanel
        border.color: HyTokens.borderSubtle
        border.width: HyTokens.borderWidthDefault

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: HyTokens.spaceMd
            anchors.rightMargin: HyTokens.spaceMd
            spacing: HyTokens.spaceLg

            Text {
                text: "离线"
                color: HyTokens.stateOffline
                font.family: HyTokens.fontFamily
                font.pixelSize: HyTokens.fontSizeCaption
                font.weight: HyTokens.fontWeightControl
            }

            Text {
                text: root.activeWorkspace.label + " / " + root.activePageId
                color: HyTokens.textSecondary
                font.family: HyTokens.fontFamily
                font.pixelSize: HyTokens.fontSizeCaption
            }

            Text {
                Layout.fillWidth: true
                text: "静态壳基线 · 不包含业务实现"
                color: HyTokens.textDisabled
                font.family: HyTokens.fontFamily
                font.pixelSize: HyTokens.fontSizeCaption
                horizontalAlignment: Text.AlignHCenter
            }

            Text {
                text: "1920 × 1080"
                color: HyTokens.textSecondary
                font.family: HyTokens.fontCodeFamily
                font.pixelSize: HyTokens.fontSizeCaption
            }
        }
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        Rectangle {
            Layout.preferredWidth: root.activityBarWidth
            Layout.fillHeight: true
            color: HyTokens.surfacePanel
            border.color: HyTokens.borderSubtle
            border.width: HyTokens.borderWidthDefault

            ColumnLayout {
                anchors.fill: parent
                anchors.topMargin: HyTokens.spaceSm
                anchors.bottomMargin: HyTokens.spaceSm
                spacing: HyTokens.spaceSm

                Repeater {
                    model: root.workspaceCatalog

                    delegate: Item {
                        required property var modelData
                        Layout.fillWidth: true
                        Layout.preferredHeight: 56

                        Rectangle {
                            id: activityButton
                            anchors.centerIn: parent
                            width: 56
                            height: 48
                            radius: HyTokens.radiusMd
                            color: root.activeWorkspaceId === parent.modelData.id
                                   ? HyTokens.selectionBackground
                                   : activityHover.hovered
                                     ? HyTokens.surfacePanelAlt
                                     : "transparent"
                            border.color: root.activeWorkspaceId === parent.modelData.id
                                          ? HyTokens.brandPrimary
                                          : "transparent"
                            border.width: HyTokens.borderWidthDefault

                            Text {
                                anchors.centerIn: parent
                                text: activityButton.parent.modelData.shortLabel
                                color: root.activeWorkspaceId === activityButton.parent.modelData.id
                                       ? HyTokens.brandPrimary
                                       : HyTokens.textSecondary
                                font.family: HyTokens.fontFamily
                                font.pixelSize: HyTokens.fontSizePanelTitle
                                font.weight: root.activeWorkspaceId === activityButton.parent.modelData.id
                                             ? HyTokens.fontWeightTitle
                                             : HyTokens.fontWeightControl
                            }

                            TapHandler {
                                onTapped: root.activateWorkspace(activityButton.parent.modelData.id)
                            }

                            HoverHandler { id: activityHover }
                        }

                        ToolTip.visible: activityHover.hovered
                        ToolTip.text: modelData.label
                        ToolTip.delay: 500
                    }
                }

                Item { Layout.fillHeight: true }
            }
        }

        Rectangle {
            Layout.preferredWidth: root.contextTreeWidth
            Layout.fillHeight: true
            color: HyTokens.surfacePanel
            border.color: HyTokens.borderSubtle
            border.width: HyTokens.borderWidthDefault

            ColumnLayout {
                anchors.fill: parent
                spacing: 0

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 48
                    color: HyTokens.surfacePanel

                    Text {
                        anchors.left: parent.left
                        anchors.leftMargin: HyTokens.spaceLg
                        anchors.verticalCenter: parent.verticalCenter
                        text: root.activeWorkspace.label
                        color: HyTokens.textPrimary
                        font.family: HyTokens.fontFamily
                        font.pixelSize: HyTokens.fontSizePanelTitle
                        font.weight: HyTokens.fontWeightTitle
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    height: 1
                    color: HyTokens.borderSubtle
                }

                ListView {
                    id: pageList
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    model: root.activePages
                    currentIndex: {
                        for (let i = 0; i < root.activePages.length; ++i) {
                            if (root.activePages[i].id === root.activePageId)
                                return i
                        }
                        return -1
                    }

                    delegate: HyListItemDelegate {
                        required property var modelData
                        width: pageList.width
                        text: modelData.id + "  " + modelData.title
                        selected: modelData.id === root.activePageId
                        onClicked: root.activatePage(modelData.id)
                    }
                }
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: HyTokens.controlHeightLg
                color: HyTokens.surfacePanel
                border.color: HyTokens.borderSubtle
                border.width: HyTokens.borderWidthDefault

                RowLayout {
                    anchors.fill: parent
                    spacing: 0

                    Repeater {
                        model: root.openTabs

                        delegate: HyTabItem {
                            required property string modelData
                            text: {
                                const page = root.pageById(modelData)
                                return page ? modelData + " " + page.title : modelData
                            }
                            selected: modelData === root.activePageId
                            onClicked: root.activatePage(modelData)
                        }
                    }

                    Item { Layout.fillWidth: true }
                }
            }

            Workspaces.HyWorkspacePage {
                Layout.fillWidth: true
                Layout.fillHeight: true
                pageId: root.activePage ? root.activePage.id : "P00"
                pageTitle: root.activePage ? root.activePage.title : "未选择页面"
                workspaceTitle: root.activeWorkspace ? root.activeWorkspace.label : ""
                pageState: root.activePage ? root.activePage.state : "empty"
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: root.problemsVisible ? root.problemsHeight : 32
                color: HyTokens.surfacePanel
                border.color: HyTokens.borderSubtle
                border.width: HyTokens.borderWidthDefault

                ColumnLayout {
                    anchors.fill: parent
                    spacing: 0

                    RowLayout {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 32
                        Layout.leftMargin: HyTokens.spaceMd
                        Layout.rightMargin: HyTokens.spaceMd

                        Text {
                            text: "问题"
                            color: HyTokens.textPrimary
                            font.family: HyTokens.fontFamily
                            font.pixelSize: HyTokens.fontSizeControl
                            font.weight: HyTokens.fontWeightControl
                        }

                        Text {
                            text: "0"
                            color: HyTokens.textSecondary
                            font.family: HyTokens.fontCodeFamily
                            font.pixelSize: HyTokens.fontSizeCaption
                        }

                        Item { Layout.fillWidth: true }

                        HyToolButton {
                            text: root.problemsVisible ? "收起" : "展开"
                            onClicked: root.problemsVisible = !root.problemsVisible
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        height: 1
                        color: HyTokens.borderSubtle
                        visible: root.problemsVisible
                    }

                    Text {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.margins: HyTokens.spaceMd
                        visible: root.problemsVisible
                        text: "AT-02 仅建立问题面板容器；Schema、引用、资产和发布校验将在后续任务接入。"
                        color: HyTokens.textSecondary
                        font.family: HyTokens.fontFamily
                        font.pixelSize: HyTokens.fontSizeBody
                        wrapMode: Text.WordWrap
                    }
                }
            }
        }

        Rectangle {
            Layout.preferredWidth: root.inspectorWidth
            Layout.fillHeight: true
            color: HyTokens.surfacePanel
            border.color: HyTokens.borderSubtle
            border.width: HyTokens.borderWidthDefault

            ColumnLayout {
                anchors.fill: parent
                spacing: 0

                RowLayout {
                    Layout.fillWidth: true
                    Layout.preferredHeight: HyTokens.controlHeightLg
                    spacing: 0

                    Repeater {
                        model: [
                            { id: "properties", label: "属性" },
                            { id: "binding", label: "Binding" },
                            { id: "state", label: "状态" }
                        ]

                        delegate: HyTabItem {
                            required property var modelData
                            Layout.fillWidth: true
                            text: modelData.label
                            selected: root.activeInspectorTab === modelData.id
                            onClicked: root.activeInspectorTab = modelData.id
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    height: 1
                    color: HyTokens.borderSubtle
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.margins: HyTokens.spaceLg
                    spacing: HyTokens.spaceMd

                    Text {
                        Layout.fillWidth: true
                        text: root.activeInspectorTab === "properties" ? "未选择对象" :
                              root.activeInspectorTab === "binding" ? "Binding 尚未接入" :
                              "状态投影尚未接入"
                        color: HyTokens.textPrimary
                        font.family: HyTokens.fontFamily
                        font.pixelSize: HyTokens.fontSizePanelTitle
                        font.weight: HyTokens.fontWeightTitle
                    }

                    Text {
                        Layout.fillWidth: true
                        text: "检查器容器已建立。对象属性、Binding 与状态只读投影由后续纵向切片接入。"
                        color: HyTokens.textSecondary
                        font.family: HyTokens.fontFamily
                        font.pixelSize: HyTokens.fontSizeBody
                        wrapMode: Text.WordWrap
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 96
                        radius: HyTokens.radiusMd
                        color: HyTokens.fillReadOnly
                        border.color: HyTokens.borderSubtle
                        border.width: HyTokens.borderWidthDefault

                        Text {
                            anchors.centerIn: parent
                            width: parent.width - HyTokens.spaceLg * 2
                            text: "read-only / empty"
                            horizontalAlignment: Text.AlignHCenter
                            color: HyTokens.textDisabled
                            font.family: HyTokens.fontCodeFamily
                            font.pixelSize: HyTokens.fontSizeCaption
                        }
                    }

                    Item { Layout.fillHeight: true }
                }
            }
        }
    }
}

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../app/DesignerAssetProjectCreator.js" as DesignerAssetProjectCreator
import "../app/DesignerAssetTemplateFactory.js" as DesignerAssetTemplateFactory

import "../../../common/qml/theme" as SharedTokens
Popup {
    property var tokens: SharedTokens.HySharedDesignTokens
    id: dialog

    property color panelColor: tokens.pageSurfaceDeep
    property color panelAltColor: tokens.pageSurfaceRaised
    property color borderColor: tokens.pageSurfacePanelRaised
    property color highlightColor: tokens.pageAccentPrimary
    property color accentColor: tokens.pageAccentStrong
    property color inkColor: tokens.pageTextPrimary
    property color mutedInkColor: tokens.pageTextSecondary
    property string headingFontFamily: "Segoe UI"
    property string bodyFontFamily: "Segoe UI"

    // Explicit host injection point. The parent fallback keeps standalone validation usable.
    property var designerHost: (parent && parent.createNewProject) ? parent : null

    // Asset catalog injection point: expected shape is { templates, kits, components }.
    // Also supports provider objects with a snapshot() method.
    property var assetCatalog: ({ templates: [], kits: [], components: [] })

    function resolveCatalog() {
        // ②-1 / B3.1b-2：优先使用 C++ 单一事实源（projectDocumentController.assetCatalog()，
        // 懒加载、始终最新）；缺失时回落到注入的 assetCatalog，再回落到内联静态列表（安全网）。
        if (typeof projectDocumentController !== "undefined" && projectDocumentController)
            return projectDocumentController.assetCatalog()
        if (typeof assetCatalog.snapshot === "function")
            return assetCatalog.snapshot()
        return assetCatalog
    }

    property var fallbackAssetTemplates: [
        {
            id: "template.pump-station.overview",
            key: "pump-station-overview",
            name: "泵站监控总览模板",
            label: "泵站监控总览模板",
            industry: "煤矿",
            scenario: "泵站监控",
            description: "包含泵设备、压力/流量指标、告警和趋势入口的工业模板。",
            requiredKits: ["kit.pump-station.monitoring"]
        },
        {
            id: "template.industrial.overview-p0",
            key: "overview-p0",
            name: "工业集控总览模板",
            label: "工业集控总览模板",
            industry: "通用工业",
            scenario: "集控总览",
            description: "适合生产总览、KPI、设备状态和告警摘要的 P0 页面。",
            requiredKits: ["kit.alarm.basic", "kit.trend.basic"]
        },
        {
            id: "template.industrial.process-p0",
            key: "process-p0",
            name: "主运输工艺模板",
            label: "主运输工艺模板",
            industry: "煤矿",
            scenario: "主运输",
            description: "适合皮带、转载、破碎、料仓等流程设备状态展示。",
            requiredKits: ["kit.conveyor.monitoring"]
        },
        {
            id: "template.industrial.video-p0",
            key: "video-p0",
            name: "视频联动监控模板",
            label: "视频联动监控模板",
            industry: "通用工业",
            scenario: "视频联动",
            description: "适合视频墙、告警联动、设备状态侧栏和操作确认。",
            requiredKits: ["kit.video.linkage"]
        }
    ]

    property var fallbackAssetKits: [
        {
            id: "kit.pump-station.monitoring",
            name: "泵站监控套件",
            scenario: "泵站监控",
            description: "泵、指标卡片、运行/故障/压力/流量变量模板。"
        },
        {
            id: "kit.conveyor.monitoring",
            name: "主运输监控套件",
            scenario: "主运输",
            description: "皮带、驱动、速度、电流、跑偏、联锁和告警能力。"
        },
        {
            id: "kit.video.linkage",
            name: "视频联动套件",
            scenario: "视频联动",
            description: "视频画面、事件队列、告警确认和设备联动入口。"
        }
    ]

    readonly property var effectiveTemplates: {
        var cat = resolveCatalog()
        cat && cat.templates && cat.templates.length > 0 ? cat.templates : fallbackAssetTemplates
    }
    readonly property var effectiveKits: {
        var cat = resolveCatalog()
        cat && cat.kits && cat.kits.length > 0 ? cat.kits : fallbackAssetKits
    }

    // Legacy compatibility signal. Existing HyDesignerWindow handlers can still consume this.
    signal projectCreated(string name, string author, string description, string version, string templateKey)

    // Preferred asset-aware signal. Hosts can handle this and ignore the controller fallback if desired.
    signal assetProjectRequested(var request)
    /// Emitted when dialog is dismissed without creating a project.
    signal rejected()

    property bool _projectHandled: false

    onProjectCreated: function(name, author, description, version, templateKey) {
        _projectHandled = true
    }
    onAssetProjectRequested: function(request) {
        _projectHandled = true
    }
    onClosed: {
        if (!_projectHandled) rejected()
    }

    function templateLabel(templateItem) {
        return templateItem.label || templateItem.name || templateItem.id || "未命名模板"
    }

    function templateDescription(templateItem) {
        return templateItem.description || "暂无模板说明"
    }

    function templateKey(templateItem) {
        return templateItem.key || templateItem.templateType || templateItem.id || "overview-p0"
    }

    function templateAssetId(templateItem) {
        return templateItem.id || templateItem.assetId || templateKey(templateItem)
    }

    function templateScenario(templateItem) {
        var industry = templateItem.industry || "工业"
        var scenario = templateItem.scenario || "通用场景"
        return industry + " / " + scenario
    }

    function selectedTemplate() {
        if (!effectiveTemplates || effectiveTemplates.length === 0)
            return ({ key: "overview-p0", id: "template.industrial.overview-p0", name: "工业集控总览模板" })
        if (templateListView.currentIndex < 0 || templateListView.currentIndex >= effectiveTemplates.length)
            return effectiveTemplates[0]
        return effectiveTemplates[templateListView.currentIndex]
    }

    function createRequest() {
        var templateItem = dialog.selectedTemplate()
        var key = dialog.templateKey(templateItem)
        var assetId = dialog.templateAssetId(templateItem)
        var enabledKits = templateItem.requiredKits || []
        return {
            name: nameField.text.length > 0 ? nameField.text : "矿用生产集控原型",
            author: authorField.text,
            description: descField.text,
            version: versionField.text.length > 0 ? versionField.text : "0.4.0-assets",
            templateKey: key,
            templateAssetId: assetId,
            enabledKits: enabledKits,
            template: templateItem
        }
    }

    function createProject() {
        var request = dialog.createRequest()
        dialog.assetProjectRequested(request)

        if (DesignerAssetProjectCreator.createWithHost(dialog.designerHost, request, DesignerAssetTemplateFactory)) {
            dialog.close()
            return
        }

        dialog.projectCreated(request.name,
                              request.author,
                              request.description,
                              request.version,
                              request.templateKey)
        dialog.close()
    }

    modal: true
    dim: true
    x: parent ? Math.round((parent.width - width) / 2) : 0
    y: parent ? Math.round((parent.height - height) / 2) : 0
    width: 720
    height: 620
    padding: 0

    background: Rectangle {
        radius: 18
        color: dialog.panelColor
        border.width: 1
        border.color: dialog.borderColor
    }

    contentItem: ColumnLayout {
        anchors.fill: parent
        spacing: 0

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 68
            radius: 18
            color: dialog.panelAltColor

            ColumnLayout {
                anchors.left: parent.left
                anchors.leftMargin: 22
                anchors.right: parent.right
                anchors.rightMargin: 22
                anchors.verticalCenter: parent.verticalCenter
                spacing: 2

                Label {
                    text: "新建工业工程"
                    color: dialog.inkColor
                    font.pixelSize: 18
                    font.bold: true
                    font.family: dialog.headingFontFamily
                }

                Label {
                    text: "基于模板、套件、组件资产快速生成可运行的 Designer / Runtime 工程骨架"
                    color: dialog.mutedInkColor
                    font.pixelSize: 11
                    font.family: dialog.bodyFontFamily
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.margins: 20
            spacing: 18

            ColumnLayout {
                Layout.preferredWidth: 290
                Layout.fillHeight: true
                spacing: 10

                Label {
                    text: "工程信息"
                    color: dialog.inkColor
                    font.pixelSize: 13
                    font.bold: true
                    font.family: dialog.bodyFontFamily
                }

                Label {
                    text: "工程名称"
                    color: dialog.mutedInkColor
                    font.pixelSize: 11
                    font.family: dialog.bodyFontFamily
                }

                TextField {
                    id: nameField
                    Layout.fillWidth: true
                    text: "矿用生产集控原型"
                    color: dialog.inkColor
                    selectedTextColor: tokens.pageSurfaceDeep
                    selectionColor: dialog.highlightColor
                    background: Rectangle {
                        radius: 10
                        color: tokens.colorBgBase
                        border.width: 1
                        border.color: dialog.borderColor
                    }
                    onAccepted: createBtn.forceActiveFocus()
                }

                Label {
                    text: "负责人 / 作者"
                    color: dialog.mutedInkColor
                    font.pixelSize: 11
                    font.family: dialog.bodyFontFamily
                }

                TextField {
                    id: authorField
                    Layout.fillWidth: true
                    placeholderText: "可选"
                    placeholderTextColor: Qt.lighter(dialog.mutedInkColor, 1.2)
                    color: dialog.inkColor
                    selectedTextColor: tokens.pageSurfaceDeep
                    selectionColor: dialog.highlightColor
                    background: Rectangle {
                        radius: 10
                        color: tokens.colorBgBase
                        border.width: 1
                        border.color: dialog.borderColor
                    }
                }

                Label {
                    text: "工程说明"
                    color: dialog.mutedInkColor
                    font.pixelSize: 11
                    font.family: dialog.bodyFontFamily
                }

                TextArea {
                    id: descField
                    Layout.fillWidth: true
                    Layout.preferredHeight: 96
                    text: "Designer / Runtime 工业化原型工程：模板、套件、组件、变量绑定和运行画面最小闭环。"
                    color: dialog.inkColor
                    selectedTextColor: tokens.pageSurfaceDeep
                    selectionColor: dialog.highlightColor
                    wrapMode: Text.WordWrap
                    background: Rectangle {
                        radius: 10
                        color: tokens.colorBgBase
                        border.width: 1
                        border.color: dialog.borderColor
                    }
                }

                Label {
                    text: "版本"
                    color: dialog.mutedInkColor
                    font.pixelSize: 11
                    font.family: dialog.bodyFontFamily
                }

                TextField {
                    id: versionField
                    Layout.fillWidth: true
                    text: "0.4.0-assets"
                    color: dialog.inkColor
                    selectedTextColor: tokens.pageSurfaceDeep
                    selectionColor: dialog.highlightColor
                    background: Rectangle {
                        radius: 10
                        color: tokens.colorBgBase
                        border.width: 1
                        border.color: dialog.borderColor
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    radius: 12
                    color: tokens.colorBgBase
                    border.width: 1
                    border.color: dialog.borderColor

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 12
                        spacing: 6

                        Label {
                            text: "已启用资产体系"
                            color: dialog.accentColor
                            font.pixelSize: 12
                            font.bold: true
                        }

                        Label {
                            Layout.fillWidth: true
                            text: "模板决定起点，套件组织业务能力，组件承载工业语义，后续由绑定系统接入变量、动作、告警和趋势。"
                            color: dialog.mutedInkColor
                            font.pixelSize: 11
                            wrapMode: Text.WordWrap
                        }
                    }
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 10

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8

                    Label {
                        Layout.fillWidth: true
                        text: "选择工程模板"
                        color: dialog.inkColor
                        font.pixelSize: 13
                        font.bold: true
                        font.family: dialog.bodyFontFamily
                    }

                    Label {
                        text: dialog.effectiveTemplates.length + " 个模板"
                        color: dialog.highlightColor
                        font.pixelSize: 11
                    }
                }

                ListView {
                    id: templateListView
                    Layout.fillWidth: true
                    Layout.preferredHeight: 260
                    clip: true
                    spacing: 8
                    model: dialog.effectiveTemplates

                    delegate: Rectangle {
                        required property int index
                        required property var modelData

                        width: ListView.view.width
                        height: 76
                        radius: 12
                        color: templateListView.currentIndex === index ? Qt.rgba(0.12, 0.45, 0.70, 0.24) : tokens.colorBgBase
                        border.width: 1
                        border.color: templateListView.currentIndex === index ? dialog.highlightColor : dialog.borderColor

                        RowLayout {
                            anchors.fill: parent
                            anchors.margins: 12
                            spacing: 10

                            Rectangle {
                                Layout.preferredWidth: 36
                                Layout.preferredHeight: 36
                                radius: 8
                                color: templateListView.currentIndex === index ? dialog.highlightColor : tokens.pageSurfaceRaised

                                Text {
                                    anchors.centerIn: parent
                                    text: templateListView.currentIndex === index ? "✓" : "模"
                                    color: templateListView.currentIndex === index ? tokens.pageSurfaceDeep : dialog.mutedInkColor
                                    font.bold: true
                                }
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 2

                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 6

                                    Text {
                                        Layout.fillWidth: true
                                        text: dialog.templateLabel(modelData)
                                        color: dialog.inkColor
                                        font.pixelSize: 13
                                        font.bold: true
                                        elide: Text.ElideRight
                                    }

                                    Text {
                                        text: dialog.templateScenario(modelData)
                                        color: dialog.accentColor
                                        font.pixelSize: 10
                                        elide: Text.ElideRight
                                    }
                                }

                                Text {
                                    Layout.fillWidth: true
                                    text: dialog.templateDescription(modelData)
                                    color: dialog.mutedInkColor
                                    font.pixelSize: 11
                                    wrapMode: Text.WordWrap
                                    maximumLineCount: 2
                                    elide: Text.ElideRight
                                }
                            }
                        }

                        MouseArea {
                            anchors.fill: parent
                            onClicked: templateListView.currentIndex = index
                        }
                    }

                    Component.onCompleted: currentIndex = 0
                }

                Label {
                    text: "可用业务套件"
                    color: dialog.inkColor
                    font.pixelSize: 13
                    font.bold: true
                    font.family: dialog.bodyFontFamily
                }

                GridView {
                    id: kitGrid
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    cellWidth: Math.max(150, width / 2)
                    cellHeight: 86
                    model: dialog.effectiveKits

                    delegate: Rectangle {
                        required property var modelData
                        width: kitGrid.cellWidth - 8
                        height: 76
                        radius: 12
                        color: tokens.colorBgBase
                        border.width: 1
                        border.color: dialog.borderColor

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 10
                            spacing: 3

                            Text {
                                Layout.fillWidth: true
                                text: modelData.name || modelData.id || "未命名套件"
                                color: dialog.inkColor
                                font.pixelSize: 12
                                font.bold: true
                                elide: Text.ElideRight
                            }

                            Text {
                                Layout.fillWidth: true
                                text: modelData.description || modelData.scenario || "业务能力包"
                                color: dialog.mutedInkColor
                                font.pixelSize: 10
                                maximumLineCount: 2
                                wrapMode: Text.WordWrap
                                elide: Text.ElideRight
                            }
                        }
                    }
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 60
            radius: 18
            color: dialog.panelAltColor

            RowLayout {
                anchors.right: parent.right
                anchors.rightMargin: 18
                anchors.verticalCenter: parent.verticalCenter
                spacing: 10

                Button {
                    id: cancelBtn
                    text: "取消"
                    implicitWidth: 86
                    implicitHeight: 36
                    onClicked: {
                        dialog.rejected()
                        dialog.close()
                    }

                    contentItem: Text {
                        text: cancelBtn.text
                        color: dialog.mutedInkColor
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        font.pixelSize: 12
                        font.family: dialog.bodyFontFamily
                    }

                    background: Rectangle {
                        radius: 10
                        color: cancelBtn.down ? Qt.lighter(dialog.panelColor, 1.2) : dialog.panelColor
                        border.width: 1
                        border.color: dialog.borderColor
                    }
                }

                Button {
                    id: createBtn
                    text: "创建工程"
                    implicitWidth: 112
                    implicitHeight: 36
                    onClicked: dialog.createProject()

                    contentItem: Text {
                        text: createBtn.text
                        color: tokens.pageSurfaceDeep
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        font.pixelSize: 12
                        font.bold: true
                        font.family: dialog.bodyFontFamily
                    }

                    background: Rectangle {
                        radius: 10
                        color: createBtn.down ? Qt.lighter(dialog.highlightColor, 1.15) : dialog.highlightColor
                    }
                }
            }
        }
    }
}

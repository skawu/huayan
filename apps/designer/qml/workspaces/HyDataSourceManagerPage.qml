pragma ComponentBehavior: Bound

// dataSources 数据源管理（#1177 第一阶段：目的建设页面）
// 职责：配置外部数据源连接定义——Designer 不直接控制现场设备（IA 基线）。
// 交互：真实工程数据源的新增、编辑、删除，保存后重开可恢复。
// 显式只读诊断由 Adapter 取得一次连接结果；不持有现场会话或设备凭据。
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Huayan.DesignSystem 1.0
import "../components"

Rectangle {
    id: root
    color: HyTokens.surfacePanel

    // Display projection of the active ProjectDocument editing authority.
    // Mutations are dispatched to the shell; this page owns no durable source list.
    property var hostShell: null
    property var projectDataSources: []
    property string feedback: ""
    property string pendingDeleteSourceId: ""
    readonly property bool hasProject: !!(hostShell && hostShell.projectReady)
    readonly property bool canEdit: hasProject && !readOnly
    property var sources: []
    readonly property var normalizedSources: (root.projectDataSources || []).map(function (d) {
        const cfg = (d && d.config) || {}
        const protoLabel = {
            mock: "模拟", static: "静态", modbusTcp: "Modbus TCP",
            modbusRtu: "Modbus RTU", mqtt: "MQTT", opcua: "OPC UA"
        }
        const type = d ? d.type : ""
        return {
            id: (d && d.id) || "",
            name: (d && d.label) || (d && d.id) || "数据源",
            protocol: protoLabel[type] || (type || "未知"),
            host: (cfg.host !== undefined ? cfg.host : (cfg.endpoint !== undefined ? cfg.endpoint : "")),
            port: (typeof cfg.port === "number") ? cfg.port : 0,
            credential: "由 Adapter 安全管理",
            // #1177 U4 边界：enabled 仅表示数据源已启用，不等于已建立真实连接；
            // 真实连接态须由 Adapter 验证后才可标“已连接”，原型不模拟连接测试。
            status: (d && d.enabled) ? "enabled" : "disabled",
            description: (d && d.tagMappings && d.tagMappings.length)
                ? ("绑定 " + d.tagMappings.length + " 个 tag 映射") : "无 tag 映射"
        }
    })
    onProjectDataSourcesChanged: { root.sources = root.normalizedSources; root.syncInspector() }
    Component.onCompleted: {
        root.sources = root.normalizedSources
        root.syncInspector()
        if (root.hostShell) root.hostShell.consumeConnectionFocus(root)
    }
    property string selectedId: sources.length > 0 ? sources[0].id : ""
    // 数据工作区三类配置集中入口：数据源 / 工程点位 / 成员连接（真实编辑入口，不制造假配置）。
    property string dataSection: "sources"
    Connections {
        target: root.hostShell
        enabled: !!root.hostShell
        function onPendingConnectionFocusChanged() { root.hostShell.consumeConnectionFocus(root) }
    }

    // 把数据工作区当前选择的真实工程事实投影到 Shell 全局上下文检查器（第四层）。
    function syncInspector() {
        if (!hostShell || typeof hostShell.setContextSelection !== "function") return
        if (root.dataSection === "sources") {
            const s = root.selectedSource()
            if (s) {
                hostShell.setContextSelection(s.name, [
                    { label: "协议", value: s.protocol },
                    { label: "主机 / 端口", value: String(s.host || "") + (s.port ? (":" + s.port) : "") },
                    { label: "定义状态", value: root.statusLabel(s.status) },
                    { label: "映射", value: s.description }
                ])
                return
            }
            // 无数据源选择时清空失效上下文，禁止落入其它分区的错误标题。
            hostShell.clearContextSelection()
            return
        }
        // 分区说明不是对象事实：点位/连接段没有具体选择时一律清空上下文，第四层收起。
        hostShell.clearContextSelection()
    }
    onSelectedIdChanged: root.syncInspector()
    onDataSectionChanged: root.syncInspector()
    property bool readOnly: false
    property bool simulationPreviewEnabled: true
    function protocolType(value) {
        const mapping = {
            "MQTT": "mqtt", "Modbus TCP": "modbusTcp",
            "Modbus RTU": "modbusRtu", "OPC UA": "opcua",
            "模拟": "mock", "静态": "static"
        }
        return mapping[String(value).trim()] || String(value).trim()
    }
    function updateField(id, field, value) {
        if (!canEdit || !hostShell) return false
        const ok = hostShell.updateProjectDataSource(id, field, value)
        feedback = ok ? "数据源已修改，请保存工程" : (hostShell.statusMessage || "数据源修改被拒绝")
        return ok
    }

    // 只表达 Designer 权威已知状态；连接/质量/新鲜度属于 Adapter/Runtime，
    // 本工作区绝不显示"已连接/未连接/错误"等未验证的运行态。
    readonly property var statusMeta: ({
        "enabled": { label: "已启用（连接定义）", color: HyTokens.textSecondary },
        "disabled": { label: "未启用", color: HyTokens.textSecondary }
    })

    function sourceDiagnosis(sourceId) {
        const results = (typeof projectDocumentController !== "undefined" && projectDocumentController)
            ? projectDocumentController.mqttDiagnosisResults : {}
        return (results || {})["source:" + sourceId] || ({})
    }
    function sourceDiagnosisLabel(result) {
        switch (result.status) {
        case "testing": return "正在进行真实 MQTT 握手测试…"
        case "connection_verified":
            return "Broker 握手通过 · " + Qt.formatDateTime(new Date(result.observedAt * 1000), "HH:mm:ss")
                + " · 仅本次连接验证，未证明现场点位在线"
        case "connect_failed": return "连接测试失败：Broker 不可达、拒绝或超时"
        case "diagnosis_timeout": return "连接诊断超时：未确认"
        case "diagnosis_failed": return "连接诊断失败：未确认"
        default: return "未执行真实连接测试；启用定义不代表设备在线。"
        }
    }
    function startSourceDiagnosis() {
        const s = root.selectedSource()
        if (!s || !root.canEdit || typeof projectDocumentController === "undefined" || !projectDocumentController) return
        if (!projectDocumentController.startEditingMqttSourceDiagnosis(s.id, projectDocumentController.editingRevision))
            root.feedback = projectDocumentController.lastError || "无法发起连接诊断"
        else
            root.feedback = "已发起一次只读 MQTT 连接诊断。"
    }

    function selectedSource() {
        for (let i = 0; i < sources.length; ++i) {
            if (sources[i].id === selectedId) return sources[i]
        }
        return null
    }
    function addSource() {
        if (!canEdit || !hostShell) return ""
        const source = hostShell.createProjectDataSource()
        if (source && source.id) {
            selectedId = source.id
            feedback = "已新增连接定义，请配置后保存工程"
            return source.id
        }
        feedback = hostShell.statusMessage || "新增数据源失败"
        return ""
    }
    function removeSource(sourceId) {
        if (!canEdit || !hostShell) return false
        const removed = hostShell.deleteProjectDataSource(sourceId)
        feedback = removed ? "已删除连接定义，请保存工程"
            : (hostShell.statusMessage || "删除数据源失败")
        if (removed && selectedId === sourceId)
            selectedId = sources.length ? sources[0].id : ""
        return removed
    }
    function statusLabel(s) { return statusMeta[s] ? statusMeta[s].label : s }
    function statusColor(s) { return statusMeta[s] ? statusMeta[s].color : HyTokens.textSecondary }

    function refreshConnectionEditor() {
        if (memberConnectionEditor && typeof memberConnectionEditor.refreshConnections === "function")
            memberConnectionEditor.refreshConnections()
    }
    function focusConnection(connectionId, objectId) {
        root.dataSection = "connections"
        if (objectId && hostShell) hostShell.selectedIndustrialObjectId = objectId
        if (memberConnectionEditor)
            Qt.callLater(function () { memberConnectionEditor.focusObject(objectId, connectionId) })
    }
    function connectionRows() {
        const rows = []
        const doc = (typeof projectDocumentController !== "undefined" && projectDocumentController)
            ? (projectDocumentController.editingDocument || {}) : {}
        const tags = ((doc.project || {}).tags) || []
        const conns = (typeof projectDocumentController !== "undefined" && projectDocumentController)
            ? projectDocumentController.editingMeasurementConnections() : []
        for (const c of conns) {
            const src = c.source || {}
            let pointName = src.pointId || ""
            for (const t of tags) if (t.id === src.pointId) { pointName = t.name || pointName; break }
            rows.push({ id: c.id || "", pointName: pointName, tagPath: src.tagPath || "",
                        dataSourceId: src.dataSourceId || "" })
        }
        return rows
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: HyTokens.spaceMd + 6
        spacing: HyTokens.spaceMd

        // ── 页头 ────────────────────────────────────────────────────────
        RowLayout {
            Layout.fillWidth: true
            spacing: HyTokens.spaceMd

            Button { text: "数据源"; highlighted: root.dataSection === "sources"; onClicked: root.dataSection = "sources" }
            Button { text: "工程点位"; highlighted: root.dataSection === "tags"; onClicked: root.dataSection = "tags" }
            Button { text: "成员连接"; highlighted: root.dataSection === "connections"; onClicked: root.dataSection = "connections" }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2
                Text {
                    text: "数据源管理"
                    color: HyTokens.textPrimary
                    font.family: HyTokens.fontFamily
                    font.pixelSize: 18
                    font.bold: true
                }
                Text {
                    text: "配置外部数据源连接定义；Designer 不直接控制现场设备，连接语义由 Adapter 独占。"
                    color: HyTokens.textSecondary
                    font.family: HyTokens.fontFamily
                    font.pixelSize: 12
                }
            }

            Rectangle {
                implicitWidth: stateChipText.implicitWidth + 20
                implicitHeight: 24
                radius: HyTokens.radiusMd
                color: HyTokens.surfacePanel
                border.color: HyTokens.borderSubtle
                border.width: 1
                Text {
                    id: stateChipText
                    anchors.centerIn: parent
                    text: !root.hasProject ? "未打开工程" : (root.readOnly ? "只读" : "可编辑")
                    color: !root.canEdit ? HyTokens.textSecondary : HyTokens.brandPrimary
                    font.family: HyTokens.fontFamily
                    font.pixelSize: 12
                }
            }
        }

        Text {
            Layout.fillWidth: true
            visible: root.feedback.length > 0
            text: root.feedback
            color: HyTokens.textSecondary
            wrapMode: Text.WordWrap
            font.pixelSize: 12
        }
        RowLayout {
            objectName: "dataSectionSources"
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: root.dataSection === "sources"
            spacing: HyTokens.spaceMd

            // ── 左：数据源列表 ──────────────────────────────────────────
            Rectangle {
                Layout.preferredWidth: 380
                Layout.fillHeight: true
                radius: HyTokens.radiusLg
                color: HyTokens.fillReadOnly
                border.color: HyTokens.borderSubtle
                border.width: 1

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: HyTokens.spaceMd
                    spacing: HyTokens.spaceSm

                    RowLayout {
                        Layout.fillWidth: true
                        Text {
                            Layout.fillWidth: true
                            text: "数据源（" + root.sources.length + "）"
                            color: HyTokens.textPrimary
                            font.family: HyTokens.fontFamily
                            font.pixelSize: 13
                            font.bold: true
                        }
                        Rectangle {
                            implicitWidth: 64
                            implicitHeight: 26
                            radius: HyTokens.radiusSm
                            color: !root.canEdit ? HyTokens.borderSubtle : HyTokens.brandPrimary
                            Text {
                                anchors.centerIn: parent
                                text: "新增"
                                color: HyTokens.textOnAccent
                                font.family: HyTokens.fontFamily
                                font.pixelSize: 12
                            }
                            MouseArea {
                                anchors.fill: parent
                                enabled: root.canEdit
                                cursorShape: root.canEdit ? Qt.PointingHandCursor : Qt.ArrowCursor
                                onClicked: root.addSource()
                            }
                        }
                    }

                    ListView {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        model: root.sources
                        spacing: 6
                        delegate: Rectangle {
                            required property var modelData
                            required property int index
                            width: ListView.view.width
                            height: 64
                            radius: HyTokens.radiusMd
                            color: modelData.id === root.selectedId
                                ? HyTokens.selectionBackground
                                : (index % 2 === 0 ? HyTokens.surfacePanel : HyTokens.fillReadOnly)
                            border.color: modelData.id === root.selectedId
                                ? HyTokens.brandPrimary : HyTokens.borderSubtle
                            border.width: 1

                            // Row selection is behind its Delete control, not over it.
                            MouseArea {
                                anchors.fill: parent
                                onClicked: root.selectedId = modelData.id
                            }
                            RowLayout {
                                anchors.fill: parent
                                anchors.margins: 10
                                spacing: 10

                                Rectangle {
                                    Layout.alignment: Qt.AlignVCenter
                                    Layout.preferredWidth: 10
                                    Layout.preferredHeight: 10
                                    radius: 5
                                    color: root.statusColor(modelData.status)
                                }
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 2
                                    Text {
                                        text: modelData.name
                                        color: HyTokens.textPrimary
                                        font.family: HyTokens.fontFamily
                                        font.pixelSize: 13
                                        elide: Text.ElideRight
                                        Layout.fillWidth: true
                                    }
                                    Text {
                                        text: modelData.protocol + " · " + modelData.host
                                              + (modelData.port > 0 ? ":" + modelData.port : "")
                                              + " · " + root.statusLabel(modelData.status)
                                        color: HyTokens.textSecondary
                                        font.family: HyTokens.fontCodeFamily
                                        font.pixelSize: 11
                                        elide: Text.ElideRight
                                        Layout.fillWidth: true
                                    }
                                }
                                Text {
                                    visible: root.canEdit
                                    text: "删除"
                                    color: HyTokens.stateCritical
                                    font.family: HyTokens.fontFamily
                                    font.pixelSize: 12
                                    MouseArea {
                                        anchors.fill: parent
                                        cursorShape: Qt.PointingHandCursor
                                        enabled: root.canEdit
                                        onClicked: {
                                            root.pendingDeleteSourceId = modelData.id
                                            deleteSourceDialog.open()
                                        }
                                    }
                                }
                            }
                        }
                    }

                    // 空状态（#1177 目标 4：覆盖 empty）
                    Text {
                        Layout.fillWidth: true
                        Layout.topMargin: 20
                        visible: root.sources.length === 0
                        text: root.hasProject
                            ? "暂无数据源。点击「新增」创建第一个连接定义。"
                            : "请先新建或打开工程，再配置数据源。"
                        color: HyTokens.textSecondary
                        font.family: HyTokens.fontFamily
                        font.pixelSize: 12
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.WordWrap
                    }
                }
            }

            // ── 右：检查器（连接定义表单）────────────────────────────────
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                radius: HyTokens.radiusLg
                color: HyTokens.fillReadOnly
                border.color: HyTokens.borderSubtle
                border.width: 1

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: HyTokens.spaceMd
                    spacing: HyTokens.spaceSm

                    Text {
                        text: root.selectedSource() ? "连接定义 · " + root.selectedSource().name : "连接定义"
                        color: HyTokens.textPrimary
                        font.family: HyTokens.fontFamily
                        font.pixelSize: 13
                        font.bold: true
                    }

                    ScrollView {
                        id: inspectorScroll
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true

                        ColumnLayout {
                            width: inspectorScroll.width
                            spacing: HyTokens.spaceSm

                            Repeater {
                                model: root.selectedSource() ? [
                                    { key: "name", label: "名称" },
                                    { key: "protocol", label: "协议" },
                                    { key: "host", label: "主机" },
                                    { key: "port", label: "端口" },
                                    { key: "credential", label: "凭据" },
                                    { key: "description", label: "说明" }
                                ] : []
                                delegate: RowLayout {
                                    required property var modelData
                                    Layout.fillWidth: true
                                    spacing: HyTokens.spaceSm
                                    Text {
                                        Layout.preferredWidth: 64
                                        text: modelData.label
                                        color: HyTokens.textSecondary
                                        font.family: HyTokens.fontFamily
                                        font.pixelSize: 12
                                    }
                                    Rectangle {
                                        Layout.fillWidth: true
                                        implicitHeight: 30
                                        radius: HyTokens.radiusSm
                                        color: root.readOnly ? HyTokens.fillReadOnly : HyTokens.surfacePanel
                                        border.color: HyTokens.borderSubtle
                                        border.width: 1
                                        TextInput {
                                            anchors.fill: parent
                                            anchors.margins: 7
                                            text: {
                                                const src = root.selectedSource()
                                                return src ? String(src[modelData.key]) : ""
                                            }
                                            readOnly: !root.canEdit || modelData.key === "credential"
                                                || modelData.key === "description"
                                            color: HyTokens.textPrimary
                                            font.family: modelData.key === "host" || modelData.key === "port"
                                                ? HyTokens.fontCodeFamily : HyTokens.fontFamily
                                            font.pixelSize: 12
                                            selectByMouse: true
                                            property string editingSourceId: ""
                                            onActiveFocusChanged: {
                                                if (activeFocus) editingSourceId = root.selectedId
                                            }
                                            onEditingFinished: {
                                                const src = root.sources.find(function(d) {
                                                    return d.id === editingSourceId
                                                })
                                                if (!src || !root.canEdit) return
                                                const key = modelData.key
                                                const field = key === "name" ? "label"
                                                    : key === "host" ? "config.host"
                                                    : key === "port" ? "config.port"
                                                    : key === "protocol" ? "type" : ""
                                                if (!field) return
                                                const value = key === "protocol" ? root.protocolType(text) : text
                                                if (!root.updateField(src.id, field, value))
                                                    text = String(src[key])
                                            }
                                        }
                                    }
                                }
                            }

                            // 状态与操作
                            RowLayout {
                                Layout.fillWidth: true
                                Layout.topMargin: HyTokens.spaceSm
                                spacing: HyTokens.spaceSm

                                Rectangle {
                                    implicitWidth: enabledText.implicitWidth + 24
                                    implicitHeight: 30
                                    radius: HyTokens.radiusSm
                                    color: root.canEdit && root.selectedSource()
                                        ? HyTokens.brandPrimary : HyTokens.borderSubtle
                                    Text {
                                        id: enabledText
                                        anchors.centerIn: parent
                                        text: root.selectedSource() && root.selectedSource().status === "enabled"
                                            ? "停用定义" : "启用定义"
                                        color: HyTokens.textOnAccent
                                        font.family: HyTokens.fontFamily
                                        font.pixelSize: 12
                                    }
                                    MouseArea {
                                        anchors.fill: parent
                                        enabled: root.canEdit && !!root.selectedSource()
                                        onClicked: {
                                            const src = root.selectedSource()
                                            if (src) root.updateField(src.id, "enabled", src.status !== "enabled")
                                        }
                                    }
                                }

                                Rectangle {
                                    implicitWidth: roBtnText.implicitWidth + 24
                                    implicitHeight: 30
                                    radius: HyTokens.radiusSm
                                    color: HyTokens.surfacePanel
                                    border.color: HyTokens.borderSubtle
                                    border.width: 1
                                    Text {
                                        id: roBtnText
                                        anchors.centerIn: parent
                                        text: root.readOnly ? "切换为可编辑" : "切换为只读"
                                        color: HyTokens.textPrimary
                                        font.family: HyTokens.fontFamily
                                        font.pixelSize: 12
                                    }
                                    MouseArea {
                                        anchors.fill: parent
                                        cursorShape: Qt.PointingHandCursor
                                        onClicked: root.readOnly = !root.readOnly
                                    }
                                }

                                Text {
                                    Layout.fillWidth: true
                                    text: "仅保存连接定义；实际连接与凭据由 Runtime Adapter 管理。"
                                    color: HyTokens.textSecondary
                                    font.family: HyTokens.fontFamily
                                    font.pixelSize: 12
                                    wrapMode: Text.WordWrap
                                }
                            }

                            Button {
                                objectName: "diagnoseMqttSourceButton"
                                text: root.sourceDiagnosis(root.selectedId).status === "testing" ? "连接诊断中" : "测试 MQTT 连接"
                                enabled: root.canEdit && !!root.selectedSource() &&
                                    root.selectedSource().protocol === "MQTT" && root.selectedSource().status === "enabled" &&
                                    root.sourceDiagnosis(root.selectedId).status !== "testing"
                                onClicked: root.startSourceDiagnosis()
                            }
                            Text {
                                Layout.fillWidth: true
                                visible: true
                                text: root.sourceDiagnosisLabel(root.sourceDiagnosis(root.selectedId))
                                color: HyTokens.textSecondary
                                font.family: HyTokens.fontFamily
                                font.pixelSize: 11
                                wrapMode: Text.WordWrap
                            }

                        }
                    }
                }
            }
        }

        // ── 工程点位：集中呈现本工程点位，真实编辑在点位页完成 ──
        Rectangle {
            objectName: "dataSectionTags"
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: root.dataSection === "tags"
            radius: HyTokens.radiusLg
            color: HyTokens.surfacePanel
            border.width: 1; border.color: HyTokens.borderSubtle
            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 14
                spacing: 8
                RowLayout {
                    Layout.fillWidth: true
                    Label { text: "工程点位（设计期定义）"; color: HyTokens.textPrimary; font.pixelSize: 16; font.bold: true }
                    Item { Layout.fillWidth: true }
                    Button { text: "前往点位页编辑"; onClicked: { if (root.hostShell) root.hostShell.activatePage("tags") } }
                }
                ListView {
                    Layout.fillWidth: true; Layout.fillHeight: true; clip: true
                    model: (root.hostShell && root.hostShell.projectTags) || []
                    delegate: ItemDelegate {
                        required property var modelData
                        width: ListView.view.width
                        text: (modelData.name || "") + "  [" + (modelData.dataType || "未指定") + "]"
                        font.family: HyTokens.fontFamily
                    }
                }
            }
        }

        // ── 成员连接：数据工作区直接创建/配置/删除，模型工作区只摘要与定位 ──
        Rectangle {
            objectName: "dataSectionConnections"
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: root.dataSection === "connections"
            radius: HyTokens.radiusLg
            color: HyTokens.surfacePanel
            border.width: 1; border.color: HyTokens.borderSubtle
            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 14
                spacing: 8
                RowLayout {
                    Layout.fillWidth: true
                    Label { text: "成员连接采集端点"; color: HyTokens.textPrimary; font.pixelSize: 16; font.bold: true }
                    Item { Layout.fillWidth: true }
                    Label {
                        text: "选择对象与测量成员后建立连接；配置真实 MQTT 来源与路径。"
                        color: HyTokens.textSecondary; font.pixelSize: 11; font.family: HyTokens.fontFamily
                    }
                }
                HyMemberConnectionEditor {
                    id: memberConnectionEditor
                    objectName: "memberConnectionEditor"
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    shellRoot: root.hostShell
                    canEdit: root.canEdit
                    industrialObjects: projectDocumentController ? projectDocumentController.editingObjectInstances() : []
                    industrialObjectTypes: projectDocumentController ? projectDocumentController.editingObjectTypes() : []
                    applications: projectDocumentController ? projectDocumentController.editingApplicationInstances() : []
                    measurementConnections: projectDocumentController ? projectDocumentController.editingMeasurementConnections() : []
                    selectedObjectId: root.hostShell ? root.hostShell.selectedIndustrialObjectId || "" : ""
                    selectedApplicationId: root.hostShell ? root.hostShell.selectedApplicationId || "" : ""
                    onSelectedObjectIdChanged: { if (root.hostShell) root.hostShell.selectedIndustrialObjectId = selectedObjectId }
                    onSelectedApplicationIdChanged: { if (root.hostShell) root.hostShell.selectedApplicationId = selectedApplicationId }
                    Component.onCompleted: root.refreshConnectionEditor()
                }
            }
        }
    }

    Dialog {
        id: deleteSourceDialog
        title: "确认删除数据源"
        modal: true
        anchors.centerIn: parent
        standardButtons: Dialog.Yes | Dialog.No
        Text {
            text: {
                let affected = 0
                const all = root.sources || []
                for (let i = 0; i < all.length; ++i) {
                    if (all[i] && all[i].id === root.pendingDeleteSourceId)
                        affected = (all[i].tagMappings || []).length
                }
                return affected > 0
                    ? ("删除当前连接定义？该源配置了 " + affected + " 个 tag 映射；"
                       + "若有图元绑定依赖这些点位，删除将被拒绝并提示先解除绑定。"
                       + "保存工程后才会写入文件。")
                    : "删除当前连接定义？保存工程后才会写入文件。"
            }
            color: HyTokens.textPrimary
            wrapMode: Text.WordWrap
        }
        onAccepted: {
            const id = root.pendingDeleteSourceId
            root.pendingDeleteSourceId = ""
            if (id.length > 0) root.removeSource(id)
        }
        onRejected: root.pendingDeleteSourceId = ""
    }
}

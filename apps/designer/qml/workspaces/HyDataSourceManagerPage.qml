pragma ComponentBehavior: Bound

// Formal data engineering workbench. Drafts are session-local; the existing
// ProjectDocumentController batch preview/commit is the only mutation authority.
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Huayan.DesignSystem 1.0
import "../components"

Rectangle {
    id: root
    color: HyTokens.surfacePanel
    objectName: "dataEngineeringWorkbench"
    property var hostShell: null
    property var projectDataSources: []
    property bool readOnly: false
    property bool simulationPreviewEnabled: false
    readonly property bool hasProject: !!(hostShell && hostShell.projectReady)
    readonly property bool canEdit: hasProject && !readOnly
    property string selectedId: ""
    property string dataSection: "sources"
    property string feedback: ""
    property string filterText: ""
    onFilterTextChanged: root.remember()
    property var stagedChanges: []
    property var batchPreview: ({})
    property var previewContext: ({})
    property bool reviewingBatch: false
    property bool restoringState: false
    property string sourceFormId: ""
    property bool sourceFormNewDefinition: false
    property var sourceFormContext: ({})
    readonly property string sessionIdentity: hostShell ? hostShell.dataWorkbenchIdentity() : ""
    readonly property var protocols: [
        {key:"mqtt", label:"MQTT"}, {key:"modbusTcp", label:"Modbus TCP"},
        {key:"modbusRtu", label:"Modbus RTU"}, {key:"opcua", label:"OPC UA"},
        {key:"mock", label:"模拟"}, {key:"static", label:"静态"}
    ]
    function protocolLabel(type) {
        const r = protocols.find(function(p) { return p.key === type })
        return r ? r.label : "未识别"
    }
    readonly property bool compactTable: root.width <= 565
    function sourceColumn(kind) {
        const w = Math.max(0, sourceList.width - 16)
        const flex = Math.max(0, w - 298)
        return kind === "name" ? flex*0.48 : kind === "host" ? flex*0.52
            : kind === "protocol" ? 90 : kind === "state" ? 136 : 72
    }
    function sourceName(id) {
        const row = sourceById(id)
        return row ? String(row.label || "未命名数据源") : "未解析的数据源"
    }
    function sourceById(id) {
        if (!id) return null
        const rows = (root.projectDataSources || []).filter(function(s) { return String(s.id || "") === id })
        return rows.length === 1 ? rows[0] : null
    }
    function selectedSource() { return root.sourceById(root.selectedId) }
    readonly property var sources: (root.projectDataSources || []).filter(function (d) {
        const q = root.filterText.trim().toLowerCase()
        return !q || [d.label, root.protocolLabel(d.type), (d.config || {}).host]
            .some(function(v) { return String(v || "").toLowerCase().indexOf(q) >= 0 })
    })
    readonly property var previewImpacts: (root.batchPreview.impacts || []).slice().sort(function(a,b) {
        const blocked=String(root.batchPreview.sourceId||"")
        return Number(b.sourceId===blocked)-Number(a.sourceId===blocked)
    })
    readonly property bool previewCurrent: hasProject && !!previewContext.identity
        && hostShell.dataWorkbenchContextMatches(previewContext)
        && projectDocumentController.editingRevision === previewContext.revision
    function remember() {
        if (root.restoringState || !root.hostShell || !root.hasProject) return
        root.hostShell.storeSourceWorkbenchState({
            identity: root.sessionIdentity, selectedId: root.selectedId, filterText:root.filterText,
            changes: root.stagedChanges, preview: root.batchPreview,
            context: root.previewContext, reviewing: root.reviewingBatch
        })
    }
    function restoreState() {
        if (!hostShell) return
        root.restoringState = true
        const st = hostShell.sourceWorkbenchState()
        root.filterText = String(st.filterText || "")
        root.stagedChanges = st.changes || []
        root.batchPreview = st.preview || ({})
        root.previewContext = st.context || ({})
        root.reviewingBatch = !!st.reviewing
        root.selectedId = root.sourceById(String(st.selectedId || "")) ? String(st.selectedId) : ""
        root.restoringState = false
        root.syncInspector()
    }
    onSessionIdentityChanged: {
        root.sourceFormContext = ({})
        if (sourceForm.opened) sourceForm.close()
        root.restoreState()
    }
    Component.onCompleted: {
        root.restoreState()
        if (hostShell) hostShell.consumeConnectionFocus(root)
    }
    Connections {
        target: root.hostShell
        enabled: !!root.hostShell
        function onPendingConnectionFocusChanged() { root.hostShell.consumeConnectionFocus(root) }
    }
    onSelectedIdChanged: {
        if (root.selectedId && !root.sourceById(root.selectedId)) root.selectedId = ""
        if (root.selectedId) root.dataSection = "sources"
        root.syncInspector()
        if (root.selectedId) root.remember()
    }
    onProjectDataSourcesChanged: root.syncInspector()
    onDataSectionChanged: root.syncInspector()
    function syncInspector() {
        if (!hostShell || typeof hostShell.setContextSelection !== "function") return
        const s = root.selectedSource()
        if (root.dataSection !== "sources" || !s) { hostShell.clearContextSelection(); return }
        const cfg = s.config || {}
        hostShell.setContextSelection(String(s.label || "未命名数据源"), [
            {label:"协议", value:root.protocolLabel(s.type)},
            {label:"定义地址", value:String(cfg.host || cfg.endpoint || "未配置") + (cfg.port ? ":" + cfg.port : "")},
            {label:"定义状态", value:s.enabled === true ? "启用 · 未验证连接" : "未启用"},
            {label:"运行边界", value:"仅工程定义；无现场观测"}
        ])
    }
    function contextNow() { return {identity:root.sessionIdentity, revision:projectDocumentController.editingRevision} }
    function draftFor(id, field) {
        return root.stagedChanges.find(function(c) { return c.sourceId === id && c.field === field })
    }
    function rawField(source, field) {
        if (!source) return undefined
        if (field === "config.host") return (source.config || {}).host
        if (field === "config.port") return (source.config || {}).port
        return source[field]
    }
    function draftValue(source, field) {
        const row = root.draftFor(source.id, field)
        return row ? row.value : root.rawField(source, field)
    }
    function pendingRemove(id) {
        return root.stagedChanges.some(function(c) { return c.sourceId === id && c.operation === "remove" })
    }
    function stagedCount(id) { return root.stagedChanges.filter(function(c) { return c.sourceId === id }).length }
    function invalidatePreview() {
        root.batchPreview = ({})
        root.previewContext = ({})
        root.reviewingBatch = false
        root.remember()
    }
    // Stage a single allowed field without touching the engineering document.
    // Compatibility name retained for existing callers, but now explicit preview/commit is required.
    function updateField(id, field, value) {
        if (!canEdit || !root.sourceById(id) || root.pendingRemove(id)) return false
        if (["label","type","config.host","config.port","enabled"].indexOf(field) < 0) return false
        const old = root.rawField(root.sourceById(id), field)
        let edits = root.stagedChanges.filter(function(c) { return !(c.sourceId === id && c.field === field) })
        if (String(old === undefined ? "" : old) !== String(value))
            edits.push({sourceId:id, field:field, value:value})
        root.stagedChanges = edits
        root.invalidatePreview()
        root.feedback = "草稿已暂存；尚未修改工程"
        return true
    }
    function discardSelectedDraft() {
        if (!root.selectedId) return
        root.stagedChanges = root.stagedChanges.filter(function(c) { return c.sourceId !== root.selectedId })
        root.invalidatePreview()
        root.feedback = "已撤销所选数据源的未应用操作"
    }
    function removeSource(sourceId) {
        if (!root.canEdit || !root.sourceById(sourceId)) return false
        if (root.stagedCount(sourceId)) {
            root.feedback = "所选源已有未应用操作，请先撤销该源草稿，再暂存删除"
            return false
        }
        root.stagedChanges = root.stagedChanges.concat([{sourceId:sourceId, operation:"remove"}])
        root.invalidatePreview()
        root.feedback = "删除已暂存；须预览引用影响后确认，未删除实际定义"
        return true
    }
    function addSource() {
        if (!root.canEdit || !hostShell) return ""
        if (root.stagedChanges.length) {
            root.feedback = "请先应用或撤销当前批次，再新增独立未启用定义"
            return ""
        }
        const created = root.hostShell.createProjectDataSource()
        if (created && created.id) {
            root.selectSource(created.id)
            root.feedback = "已新增未启用定义；编辑配置需另行预览与应用"
            root.openSourceForm(true)
            return created.id
        }
        root.feedback = "新增数据源失败"
        return ""
    }
    function previewChanges() {
        if (!canEdit || !root.stagedChanges.length || !projectDocumentController.hasEditingSession) return false
        root.previewContext = root.contextNow()
        root.batchPreview = projectDocumentController.previewEditingDataSourceChanges(root.stagedChanges, root.previewContext.revision)
        root.reviewingBatch = true
        root.feedback = root.batchPreview.ok ? "已生成权威预览，工程未修改"
            : String(root.batchPreview.message || "预览被拒绝，工程未修改")
        root.remember()
        return !!root.batchPreview.ok
    }
    function confirmBatch() {
        if (!root.canEdit || !root.batchPreview.ok || !root.previewCurrent) {
            root.feedback = "预览已失效或被拒绝；请重新预览，工程未修改"
            return false
        }
        const result = root.hostShell.commitDataSourceWorkbench(root.stagedChanges, root.previewContext)
        if (!result.ok) {
            root.feedback = String(result.message || "批量修改被拒绝")
            root.batchPreview = result
            root.remember()
            return false
        }
        root.stagedChanges = []
        root.invalidatePreview()
        const oldId = root.selectedId
        if (!root.sourceById(oldId)) {
            if(oldId)root.hostShell.closeObjectTab(root.hostShell.objectTabKey("dataSource",oldId,"dataSources",""))
            root.selectedId = ""
        } else root.selectSource(oldId)
        root.feedback = result.changed ? "批量修改已应用；请保存工程" : "没有实际变更"
        root.remember()
        return true
    }
    function fieldName(field) {
        return ({"label":"名称","type":"协议","config.host":"主机","config.port":"端口","enabled":"定义状态"})[field] || "字段"
    }
    function previewValue(field, value) {
        if (value === undefined || value === null) return "—"
        if (field === "type") return root.protocolLabel(value)
        if (field === "enabled") return value === true ? "启用" : "未启用"
        return String(value)
    }
    function impactPointName(impact) {
        const rows = (root.hostShell.projectTags || []).filter(function(t) { return String(t.id || "") === String(impact.pointId || "") })
        return rows.length === 1 ? String(rows[0].name || "未命名点位") : "点位未解析"
    }
    function impactObjectName(impact) {
        const rows = projectDocumentController.editingObjectInstances().filter(function(o) {
            return String(o.id || "") === String(impact.objectInstanceId || "")
        })
        return rows.length === 1 ? String(rows[0].name || "未命名对象") : ""
    }
    function impactMemberName(impact) {
        const object = projectDocumentController.editingObjectInstances().find(function(o){return o.id===impact.objectInstanceId})
        if (!object) return ""
        const tr = object.typeRef || {}
        const type = projectDocumentController.editingObjectTypes().find(function(t){return t.id===tr.id && String(t.version)===String(tr.version)})
        const member = type && (type.members || []).find(function(m){return m.id===impact.memberId})
        return member ? String(member.name || "未命名成员") : ""
    }
    function impactPageName(impact) {
        const pages = root.hostShell.realProjectPages || []
        const page = pages.find(function(p) { return p.id === impact.pageId })
        return page ? String(page.label || page.name || page.title || "未命名画面") : "画面未解析"
    }
    function impactText(impact) {
        const source = root.sourceName(impact.sourceId)
        const point = root.impactPointName(impact)
        const object = root.impactObjectName(impact)
        const member = root.impactMemberName(impact)
        const screen = impact.pageId ? root.impactPageName(impact) : ""
        return [source, point, object, member, screen, impact.targetProperty || ""].filter(function(v){return !!v}).join(" · ")
    }
    function locateImpact(impact, kind) {
        if (!root.previewCurrent || !root.hostShell) return
        root.remember()
        if (kind === "point" && impact.pointId)
            root.hostShell.openDataWorkbenchPoint(impact.pointId, root.impactPointName(impact), "source", "", "")
        else if (kind === "member" && impact.connectionId && impact.objectInstanceId)
            root.hostShell.activateObjectTabWithFocus("connection", impact.connectionId, "dataSources", "", impact.objectInstanceId, true)
        else if (kind === "canvas" && impact.pageId && impact.objectId)
            root.hostShell.navigateTo("screen.canvas", {screenId:impact.pageId, widgetId:impact.objectId})
    }
    function openSourceForm(newDefinition) {
        root.sourceFormNewDefinition = newDefinition === true
        const row = root.selectedSource()
        if (!canEdit || !row || root.pendingRemove(row.id)) return
        root.sourceFormId = row.id
        root.sourceFormContext = root.contextNow()
        sourceLabel.text = String(root.draftValue(row,"label") || "")
        sourceHost.text = String(root.draftValue(row,"config.host") || "")
        sourcePort.text = String(root.draftValue(row,"config.port") || "")
        sourceProtocol.currentIndex = root.protocols.findIndex(function(p) {return p.key === root.draftValue(row,"type")})
        sourceEnabled.checked = root.draftValue(row,"enabled") === true
        sourceForm.open()
    }
    function stageForm() {
        const row = root.sourceById(root.sourceFormId)
        if (!root.canEdit || !row || !root.hostShell.dataWorkbenchContextMatches(root.sourceFormContext)
                || projectDocumentController.editingRevision !== root.sourceFormContext.revision) {
            root.feedback = "工程或连接定义已变化，请重新打开编辑"
            sourceForm.close()
            return
        }
        const fields = [
            ["label",sourceLabel.text], ["config.host",sourceHost.text],
            ["config.port",sourcePort.text], ["enabled",sourceEnabled.checked]
        ]
        if (sourceProtocol.currentIndex >= 0) fields.push(["type",root.protocols[sourceProtocol.currentIndex].key])
        for (const item of fields) root.updateField(row.id,item[0],item[1])
        sourceForm.close()
    }
    function refreshConnectionEditor() { memberConnectionEditor.refreshConnections() }
    function focusConnection(connectionId, objectId, focusOnly) {
        root.dataSection = "connections"
        if (objectId && hostShell) hostShell.selectedIndustrialObjectId = objectId
        Qt.callLater(function() { memberConnectionEditor.focusObject(objectId, connectionId, focusOnly) })
    }
    function connectionRows() { return memberConnectionEditor.connectionRows() }
    function focusDataSource(id) {
        if (!root.sourceById(id)) return false
        root.dataSection="sources"
        root.selectedId=id
        root.syncInspector()
        return true
    }
    function selectSource(id) {
        if (!root.focusDataSource(id)) return false
        if (root.hostShell)
            root.hostShell.activateObjectTabWithFocus("dataSource",id,"dataSources",root.sourceName(id),"",true)
        return true
    }
    function openSources() {
        root.dataSection = "sources"
        const st = hostShell ? hostShell.sourceWorkbenchState() : ({})
        const id = root.selectedId || String(st.selectedId || "")
        if (root.sourceById(id)) root.selectSource(id)
        else if (hostShell) hostShell.activatePageWithSession("dataSources","collection")
        root.syncInspector()
    }
    function openMemberCollection() {
        root.remember()
        if(root.hostShell)root.hostShell.activatePageWithSession("dataSources","collection")
        root.dataSection="connections"
        memberConnectionEditor.selectedConnectionId=""
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: HyTokens.spaceMd
        spacing: HyTokens.spaceSm
        RowLayout {
            Layout.fillWidth: true
            Text {
                Layout.fillWidth: true
                text: root.dataSection === "sources" ? "数据源定义" : "成员连接"
                color: HyTokens.textPrimary; font.family: HyTokens.fontFamily; font.pixelSize: 18; font.bold: true
            }
            Text { text: root.hasProject ? (root.readOnly ? "只读" : "设计期 · 无现场连接") : "未打开工程"
                color: HyTokens.textSecondary; font.pixelSize: HyTokens.fontSizeCaption }
        }
        Flow {
            Layout.fillWidth: true
            Layout.preferredHeight: implicitHeight
            spacing: 4
            HyButton { objectName:"dataSourcesSectionButton"; text:"数据源"; variant:root.dataSection==="sources"?"primary":"ghost"; onClicked:root.openSources() }
            HyButton { objectName:"dataPointsSectionButton"; text:"工程点位"; variant:"ghost"; onClicked:{ root.remember(); if(root.hostShell)root.hostShell.activatePage("tags") } }
            HyButton { objectName:"dataConnectionsSectionButton"; text:"成员连接"; variant:root.dataSection==="connections"?"primary":"ghost"; onClicked:root.openMemberCollection() }
        }
        Text { visible:root.dataSection==="sources"&&root.feedback.length>0; Layout.fillWidth:true; wrapMode:Text.WordWrap
            text:root.feedback; color:HyTokens.textSecondary; font.pixelSize:HyTokens.fontSizeBody }
        ColumnLayout {
            objectName:"dataSectionSources"
            Layout.fillWidth:true; Layout.fillHeight:true
            visible:root.dataSection==="sources"
            spacing:HyTokens.spaceSm
            Flow {
                Layout.fillWidth:true; Layout.preferredHeight:implicitHeight; spacing:6
                HyButton { objectName:"sourceAddButton"; text:"新增定义"; variant:"secondary"; enabled:root.canEdit&&!root.stagedChanges.length; onClicked:root.addSource() }
                HyButton { objectName:"sourceEditButton"; text:"编辑所选"; variant:"secondary"; enabled:root.canEdit&&!!root.selectedSource()&&!root.pendingRemove(root.selectedId); onClicked:root.openSourceForm() }
                HyButton { objectName:"sourceStageRemoveButton"; text:"暂存删除"; variant:"ghost"; enabled:root.canEdit&&!!root.selectedSource()&&!root.stagedCount(root.selectedId); onClicked:root.removeSource(root.selectedId) }
                HyButton { objectName:"sourceDiscardRowButton"; text:"撤销所选草稿"; variant:"ghost"; enabled:root.canEdit&&root.stagedCount(root.selectedId)>0; onClicked:root.discardSelectedDraft() }
            }
            Flow {
                Layout.fillWidth:true; Layout.preferredHeight:implicitHeight; spacing:6
                TextField { objectName:"sourceFilterField"; width:Math.min(240, parent.width); placeholderText:"搜索名称 / 协议 / 主机"; text:root.filterText; onTextEdited:root.filterText=text }
                HyButton { objectName:"sourcePreviewBatchButton"; text:"预览批次 ("+root.stagedChanges.length+")"; enabled:root.canEdit&&root.stagedChanges.length>0; onClicked:root.previewChanges() }
                HyButton { objectName:"sourceDiscardBatchButton"; text:"撤销全部草稿"; variant:"ghost"; enabled:root.stagedChanges.length>0; onClicked:{root.stagedChanges=[];root.invalidatePreview();root.feedback="未应用草稿已撤销"} }
            }
            RowLayout {
                Layout.fillWidth:true
                visible:root.reviewingBatch
                Text { Layout.fillWidth:true; text:root.previewCurrent ? "批次预览 · "+(root.batchPreview.ok?"可确认":"有阻断，整批不应用") : "编辑修订已变化 · 原预览失效"
                    color:root.previewCurrent&&root.batchPreview.ok?HyTokens.textPrimary:HyTokens.stateCritical
                    font.pixelSize:HyTokens.fontSizeBody; wrapMode:Text.WordWrap }
                HyButton { objectName:"sourceConfirmBatchButton"; text:"确认应用"; enabled:root.canEdit&&root.previewCurrent&&!!root.batchPreview.ok; onClicked:root.confirmBatch() }
                HyButton { text:"返回列表"; variant:"secondary"; onClicked:{root.reviewingBatch=false;root.remember()} }
            }
            ScrollView {
                id: resultScroll
                objectName:"sourceBatchPreviewPanel"
                visible:root.reviewingBatch
                Layout.fillWidth:true; Layout.fillHeight:true
                clip:true; contentWidth:availableWidth
                ColumnLayout {
                    width:resultScroll.availableWidth; spacing:4
                    Text { Layout.fillWidth:true; text:root.batchPreview.sourceId ? root.sourceName(root.batchPreview.sourceId)+"："+String(root.batchPreview.message||"批次被拒绝") : String(root.batchPreview.message || "预览不会写入工程。文本字段的审查摘要已去敏。"); color:HyTokens.textSecondary; wrapMode:Text.WordWrap; font.pixelSize:HyTokens.fontSizeBody }
                    Repeater {
                        model:root.batchPreview.changes || root.stagedChanges.map(function(c){return {sourceId:c.sourceId,field:c.field,operation:c.operation,pending:true}})
                        delegate: GridLayout {
                            required property var modelData
                            columns: root.width>600?3:2
                            Layout.fillWidth:true; Layout.maximumWidth:560; Layout.alignment:Qt.AlignLeft
                            columnSpacing:12; rowSpacing:2
                            Text { Layout.columnSpan:root.width>600?1:2; Layout.preferredWidth:220; Layout.maximumWidth:root.width>600?240:560; Layout.fillWidth:root.width<=600; text:root.sourceName(modelData.sourceId); color:HyTokens.textPrimary; font.pixelSize:HyTokens.fontSizeBody; wrapMode:Text.WordWrap }
                            Text { Layout.preferredWidth:110; text:modelData.operation==="remove"?"删除定义":root.fieldName(modelData.field); color:HyTokens.textPrimary; font.pixelSize:HyTokens.fontSizeBody; wrapMode:Text.WordWrap }
                            Text { Layout.fillWidth:true; text:modelData.pending?"待审操作":modelData.redacted?"文本差额（去敏）":(modelData.operation==="remove"?"拟删除":root.previewValue(modelData.field,modelData.before)+" → "+root.previewValue(modelData.field,modelData.after)); color:HyTokens.textSecondary; font.pixelSize:HyTokens.fontSizeBody; wrapMode:Text.WordWrap }
                        }
                    }
                    Text { Layout.fillWidth:true; text:"引用影响（"+(root.batchPreview.impacts || []).length+"）"; font.bold:true; color:HyTokens.textPrimary; font.pixelSize:HyTokens.fontSizeBody }
                    Repeater {
                        model:root.previewImpacts
                        delegate: Rectangle {
                            required property var modelData
                            required property int index
                            Layout.fillWidth:true; implicitHeight:impactBody.implicitHeight+12
                            color:index%2?HyTokens.surfacePanelAlt:HyTokens.surfacePanel
                            ColumnLayout {
                                id:impactBody; anchors.fill:parent; anchors.margins:6
                                Text { Layout.fillWidth:true; text:(modelData.sourceId===root.batchPreview.sourceId?"阻断引用 · ":"")+root.impactText(modelData); wrapMode:Text.WordWrap; color:HyTokens.textPrimary; font.pixelSize:HyTokens.fontSizeBody }
                                Flow {
                                    Layout.fillWidth:true; Layout.preferredHeight:implicitHeight; spacing:4
                                    HyButton { objectName:"sourceImpactMemberButton"; text:"定位成员"; variant:"secondary"; visible:!!modelData.connectionId&&!!modelData.objectInstanceId; enabled:root.previewCurrent; onClicked:root.locateImpact(modelData,"member") }
                                    HyButton { objectName:"sourceImpactPointButton"; text:"定位点位"; variant:"secondary"; visible:!!modelData.pointId; enabled:root.previewCurrent; onClicked:root.locateImpact(modelData,"point") }
                                    HyButton { objectName:"sourceImpactCanvasButton"; text:"定位画面"; variant:"secondary"; visible:!!modelData.pageId&&!!modelData.objectId; enabled:root.previewCurrent; onClicked:root.locateImpact(modelData,"canvas") }
                                }
                            }
                        }
                    }
                }
            }
            Rectangle {
                visible:!root.reviewingBatch
                Layout.fillWidth:true; Layout.fillHeight:true
                border.color:HyTokens.borderSubtle; color:HyTokens.surfacePanel; clip:true
                ColumnLayout {
                    anchors.fill:parent; anchors.margins:1; spacing:0
                    Row {
                        Layout.fillWidth:true; Layout.leftMargin:8; Layout.preferredHeight:30
                        visible:!root.compactTable
                        Cell { text:"名称"; width:root.sourceColumn("name"); height:30; heading:true }
                        Cell { text:"协议"; width:root.sourceColumn("protocol"); height:30; heading:true }
                        Cell { text:"主机 / 端口"; width:root.sourceColumn("host"); height:30; heading:true }
                        Cell { text:"定义状态"; width:root.sourceColumn("state"); height:30; heading:true }
                        Cell { text:"草稿"; width:root.sourceColumn("draft"); height:30; heading:true }
                    }
                    Cell { Layout.fillWidth:true; Layout.preferredHeight:30; visible:root.compactTable; text:"数据源 / 状态"; heading:true }
                    ListView {
                        id:sourceList
                        objectName:"sourceDefinitionTable"
                        Layout.fillWidth:true; Layout.fillHeight:true
                        model:root.sources; clip:true
                        ScrollBar.vertical:ScrollBar {}
                        delegate: ItemDelegate {
                            id:sr
                            required property var modelData
                            required property int index
                            width:ListView.view.width; height:root.compactTable?52:36
                            leftPadding:8; rightPadding:8; topPadding:0; bottomPadding:0
                            highlighted:modelData.id===root.selectedId
                            objectName:"sourceDefinitionRow"
                            onClicked:root.selectSource(modelData.id)
                            onDoubleClicked:{root.selectSource(modelData.id);root.openSourceForm()}
                            background:Rectangle { color:sr.highlighted?HyTokens.selectionBackground:sr.hovered?HyTokens.surfacePanelAlt:sr.index%2?HyTokens.surfacePanelAlt:HyTokens.surfacePanel; border.color:sr.activeFocus?HyTokens.brandPrimary:"transparent" }
                            contentItem:Item {
                                Row {
                                    anchors.fill:parent; visible:!root.compactTable
                                    Cell { text:String(sr.modelData.label || "未命名")+(root.pendingRemove(sr.modelData.id)?"（拟删）":""); width:root.sourceColumn("name"); height:parent.height; chosen:sr.highlighted }
                                    Cell { text:root.protocolLabel(sr.modelData.type); width:root.sourceColumn("protocol"); height:parent.height; chosen:sr.highlighted }
                                    Cell { text:String((sr.modelData.config||{}).host||(sr.modelData.config||{}).endpoint||"未配置")+((sr.modelData.config||{}).port?":"+sr.modelData.config.port:""); width:root.sourceColumn("host"); height:parent.height; chosen:sr.highlighted }
                                    Cell { text:sr.modelData.enabled===true?"启用 · 未验证":"未启用"; width:root.sourceColumn("state"); height:parent.height; chosen:sr.highlighted }
                                    Cell { text:root.stagedCount(sr.modelData.id)>0?root.stagedCount(sr.modelData.id)+" 项":"—"; width:root.sourceColumn("draft"); height:parent.height; chosen:sr.highlighted }
                                }
                                Column {
                                    anchors.fill:parent; anchors.topMargin:5; visible:root.compactTable; spacing:2
                                    Cell {width:parent.width; height:20; text:String(sr.modelData.label||"未命名")+(root.pendingRemove(sr.modelData.id)?"（拟删）":""); chosen:sr.highlighted}
                                    Cell {width:parent.width; height:20; text:root.protocolLabel(sr.modelData.type)+" · "+(sr.modelData.enabled===true?"启用 · 未验证":"未启用")+(root.stagedCount(sr.modelData.id)?" · "+root.stagedCount(sr.modelData.id)+"项草稿":""); chosen:sr.highlighted}
                                }
                            }
                        }
                        Label { anchors.centerIn:parent; visible:sourceList.count===0; text:root.hasProject?(root.filterText?"无匹配数据源":"暂无数据源，请新增未启用定义"):"请先打开工程"; color:HyTokens.textSecondary; font.pixelSize:HyTokens.fontSizeBody }
                    }
                }
            }
            RowLayout {
                Layout.fillWidth:true
                Text { Layout.fillWidth:true; text:root.sources.length+" 个定义 · "+root.stagedChanges.length+" 项草稿 · 实际连接由 Runtime Adapter 验证"; color:HyTokens.textSecondary; wrapMode:Text.WordWrap; font.pixelSize:HyTokens.fontSizeCaption }
                CheckBox { text:"只读"; checked:root.readOnly; onToggled:root.readOnly=checked }
            }
        }
        ColumnLayout {
            objectName:"dataSectionConnections"
            Layout.fillWidth:true; Layout.fillHeight:true
            visible:root.dataSection==="connections"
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
    Dialog {
        id:sourceForm
        objectName:"sourceDefinitionDialog"
        parent:Overlay.overlay
        anchors.centerIn:parent
        title:"编辑数据源定义"
        modal:true
        width:Math.min(520, parent.width-24)
        standardButtons:Dialog.Cancel
        ColumnLayout {
            width:parent.width; spacing:6
            Label { text:"名称"; color:HyTokens.textPrimary }
            TextField { id:sourceLabel; objectName:"sourceLabelField"; Layout.fillWidth:true }
            Label { text:"协议"; color:HyTokens.textPrimary }
            ComboBox { id:sourceProtocol; objectName:"sourceProtocolField"; Layout.fillWidth:true; model:root.protocols; textRole:"label"; valueRole:"key" }
            Label { text:"主机（不含路径、凭据）"; color:HyTokens.textPrimary }
            TextField { id:sourceHost; objectName:"sourceHostField"; Layout.fillWidth:true }
            Label { text:"端口"; color:HyTokens.textPrimary }
            TextField { id:sourcePort; objectName:"sourcePortField"; Layout.fillWidth:true; inputMethodHints:Qt.ImhDigitsOnly }
            CheckBox { id:sourceEnabled; objectName:"sourceEnabledField"; text:"启用连接定义（未执行现场连接）" }
            Text { Layout.fillWidth:true; text:root.sourceFormNewDefinition?"已创建的未启用定义将保留。取消仅放弃本次配置；暂存后再预览并确认应用。":"暂存后可选择其他数据源组成一批，再预览并确认应用。取消不会修改工程。"; color:HyTokens.textSecondary; wrapMode:Text.WordWrap; font.pixelSize:HyTokens.fontSizeBody }
            HyButton { objectName:"sourceStageFormButton"; text:"暂存修改"; Layout.alignment:Qt.AlignRight; onClicked:root.stageForm() }
        }
    }
    component Cell: Text {
        property bool heading:false
        property bool chosen:false
        color:heading?HyTokens.textSecondary:HyTokens.selectedForeground(chosen,HyTokens.textPrimary)
        font.family:HyTokens.fontFamily; font.pixelSize:HyTokens.fontSizeBody; font.bold:heading
        elide:Text.ElideRight; verticalAlignment:Text.AlignVCenter
        leftPadding:6
    }
}

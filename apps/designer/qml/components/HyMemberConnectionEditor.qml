pragma ComponentBehavior: Bound

// Designer 正式的「成员—点位采集端点」编辑器：集中承载创建/配置/删除命令与对话框。
// 由数据工作区嵌入；模型工作区只保留摘要与稳定身份定位。全部写入走 ProjectDocumentController
// 的 revision 保护与稳定 ID，组件不缓存第二份工程事实。设计期 Unresolved，不冒充现场数据。
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Huayan.DesignSystem 1.0

Item {
    id: root

    property var shellRoot: null
    // 沿用工程编辑权限：只读会话不提供创建/配置/删除命令，提交仍校验 revision。
    property bool canEdit: false
    property var industrialObjects: []
    property var industrialObjectTypes: []
    property var applications: []
    property var measurementConnections: []
    property string selectedObjectId: ""
    property string selectedApplicationId: ""
    property string statusMessage: ""
    property string selectedConnectionId: ""
    property int contentHeightHint: 0

    readonly property bool compactTable:root.width<=640
    function memberColumn(kind) {
        const w=Math.max(0,connectionList.width-16)
        const remaining=Math.max(0,w-96)
        return kind==="object"?remaining*0.31:kind==="point"?remaining*0.34:kind==="source"?remaining*0.35:96
    }
    function sessionContext() {
        return {identity: root.shellRoot ? root.shellRoot.dataWorkbenchIdentity() : "",
                expectedRevision: projectDocumentController.editingRevision}
    }
    function contextMatches(c) {
        return root.shellRoot && root.shellRoot.dataWorkbenchContextMatches(c)
            && projectDocumentController.editingRevision === c.expectedRevision
    }
    property string filterText: ""
    property string resolutionFilter: ""
    readonly property var visibleRows: root.connectionRows().filter(function(r) {
        const q = root.filterText.trim().toLowerCase()
        return (!root.selectedObjectId || r.objectId === root.selectedObjectId)
            && (!root.selectedApplicationId || r.applicationId === root.selectedApplicationId)
            && (!root.resolutionFilter || (root.resolutionFilter === "configured") === !!r.dataSourceId)
            && (!q || [r.objectName,r.memberName,r.pointName,r.tagPath,r.dataSourceLabel]
                .some(function(v){return String(v||"").toLowerCase().indexOf(q)>=0}))
    })
    onVisibleRowsChanged: {
        if (root.selectedConnectionId && !root.visibleRows.some(function(r){return r.id===root.selectedConnectionId}))
            root.selectedConnectionId=""
    }
    function currentProjectIdentity() {
        const p = root.shellRoot && root.shellRoot.currentProject ? root.shellRoot.currentProject : ({})
        return String(p.projectId || "")
    }
    function selectedObject() {
        const rows = root.industrialObjects.filter(function (o) { return root.selectedObjectId && o.id === root.selectedObjectId })
        return rows.length === 1 ? rows[0] : null
    }
    function selectedApplication() {
        const rows = root.applications.filter(function (a) { return root.selectedApplicationId && a.id === root.selectedApplicationId })
        return rows.length === 1 ? rows[0] : null
    }
    function selectedTypeFor(object) {
        if (!object) return null
        const tr = object.typeRef || {}
        return root.industrialObjectTypes.find(function (t) {
            return t.id === tr.id && String(t.version || "") === String(tr.version || "")
        }) || null
    }

    // ── 创建：选定对象 + 测量成员 → 新建独立工程点位并建立连接 ──
    property var measurementDialogContext: ({})
    property var selectedMeasurementMembers: []
    property string selectedMeasurementMemberId: ""
    property string newMeasurementPointName: ""
    property string measurementStatus: ""
    function openMeasurementDialog() {
        if (!root.canEdit) { root.statusMessage = "当前工程只读，不能新增连接"; return }
        const object = root.selectedObject()
        const app = root.selectedApplication()
        if (!object || !app) {
            root.statusMessage = "请先选择应用和具体工业对象"
            return
        }
        const type = root.selectedTypeFor(object)
        const measures = type ? (type.members || []).filter(function (m) { return m.category === "measurement" }) : []
        if (measures.length === 0) {
            root.statusMessage = "对象类型没有可用于数据映射的测量成员"
            return
        }
        root.selectedMeasurementMembers = measures
        root.measurementDialogContext = {
            projectId: root.currentProjectIdentity(),
            identity: root.shellRoot.dataWorkbenchIdentity(),
            applicationId: app.id,
            objectInstanceId: object.id,
            typeId: (object.typeRef || {}).id || "",
            typeVersion: (object.typeRef || {}).version || "",
            expectedRevision: projectDocumentController.editingRevision,
            memberIds: measures.map(function (m) { return m.id })
        }
        root.selectedMeasurementMemberId = ""
        root.newMeasurementPointName = ""
        root.measurementStatus = ""
        measurementDialog.open()
    }
    function createMeasurementConnection() {
        if (!root.canEdit) { root.measurementStatus = "当前工程只读，不能新增连接"; return }
        const c = root.measurementDialogContext
        const member = (root.selectedMeasurementMembers || []).find(function (m) {
            return m.id === root.selectedMeasurementMemberId
        })
        if (!c || !c.applicationId || !c.objectInstanceId || !member || !member.id) {
            root.measurementStatus = "关联失败：测量上下文缺失，请重新选择对象与成员"
            return
        }
        if (!root.contextMatches(c)
                || c.memberIds.indexOf(member.id) < 0) {
            root.measurementStatus = "关联失败：工程或编辑已变更，请重新打开此对话框确认上下文"
            measurementDialog.close()
            return
        }
        const result = projectDocumentController.createEditingMeasurementConnectionDraft(
            c.applicationId, c.objectInstanceId, member.id,
            root.newMeasurementPointName.trim(), c.expectedRevision)
        if (!result || !result.id) {
            root.measurementStatus = "关联失败：" + projectDocumentController.lastError
            return
        }
        root.applyCreatedConnection()
    }
    function applyCreatedConnection() {
        const doc = projectDocumentController.editingDocument || {}
        if (root.shellRoot && doc.project) {
            root.shellRoot.projectTags = doc.project.tags || []
            root.shellRoot.projectDirty = true
        }
        root.statusMessage = "已建立独立点位连接。真实采集和画面组件尚未接线，当前无现场数据。"
        root.measurementDialogContext = ({})
        root.measurementConnections = projectDocumentController.editingMeasurementConnections()
        measurementDialog.close()
    }

    function mqttSources() {
        const controls = projectDocumentController ? projectDocumentController.editingDocument || {} : {}
        return (((controls.project || {}).dataSources) || []).filter(function (s) {
            const cfg = s.config || {}
            return s.type === "mqtt" && s.enabled === true
                && String(cfg.host || "").trim().length > 0
        }).map(function (s) { return { id: s.id || "", label: s.label || s.id || "MQTT 数据源" } })
    }
    function connectionRows() {
        const rows = []
        const controls = projectDocumentController ? projectDocumentController.editingDocument || {} : {}
        const project = controls.project || {}
        const tags = project.tags || []
        const sources = {}
        for (const s of (project.dataSources || [])) sources[s.id || ""] = s.label || s.id || ""
        for (const c of (root.measurementConnections || [])) {
            const oid = ((c.target || {}).objectInstanceId) || ""
            const mid = ((c.target || {}).memberId) || ""
            const src = c.source || {}
            const pid = src.pointId || ""
            let objectName = "对象未解析", memberName = "成员未解析", pointName = "点位未解析"
            const object = root.industrialObjects.find(function (o) { return o.id === oid })
            if (object) objectName = object.name || "未命名对象"
            const type = object ? root.selectedTypeFor(object) : null
            if (type) {
                const m = (type.members || []).find(function (x) { return x.id === mid })
                if (m) memberName = m.name || "未命名成员"
            }
            const tag = tags.find(function (t) { return t.id === pid })
            if (tag) pointName = tag.name || "未命名点位"
            rows.push({
                id: c.id || "", objectName: objectName, memberName: memberName,
                pointName: pointName, pointId: pid, objectId: oid, memberId: mid,
                applicationId: c.applicationInstanceId || "", unit: tag ? String(tag.unit || "") : "",
                dataSourceId: src.dataSourceId || "",
                dataSourceLabel: src.dataSourceId ? (sources[src.dataSourceId] || "数据源未解析") : "",
                tagPath: src.tagPath || "", protocol: src.protocol || "",
                resolution: c.resolution === "Unresolved" ? "未解析" : "设计态未核验"
            })
        }
        return rows
    }

    // ── 配置 MQTT 来源身份 + 点位路径 ──
    property var connectionEditContext: ({})
    property string editingSourceId: ""
    property string editingTagPath: ""
    onEditingSourceIdChanged: root.persistConnectionEditDraft()
    onEditingTagPathChanged: root.persistConnectionEditDraft()
    function persistConnectionEditDraft() {
        const c = root.connectionEditContext || {}
        const cid = String(c.connectionId || "")
        if (!cid || !root.shellRoot
                || typeof root.shellRoot.saveConnectionEditDraft !== "function") return
        root.shellRoot.saveConnectionEditDraft(cid, c, root.editingSourceId, root.editingTagPath)
    }
    Component.onDestruction: root.persistConnectionEditDraft()
    function openConnectionEdit(row) {
        if (!root.canEdit || !row || !row.id || !root.shellRoot || !root.shellRoot.projectReady) return
        if (root.mqttSources().length === 0) {
            root.statusMessage = "请先在数据源工作区创建一个已启用的 MQTT 数据源"
            return
        }
        const draft = (typeof root.shellRoot.connectionEditDraft === "function")
            ? root.shellRoot.connectionEditDraft(row.id) : ({})
        const existing = draft && draft.context && draft.context.connectionId === row.id
            && root.shellRoot.dataWorkbenchContextMatches(draft.context)
        const stale = existing && !root.contextMatches(draft.context)
        root.connectionEditContext = {
                connectionId: row.id, projectId: root.currentProjectIdentity(),
            identity: root.shellRoot.dataWorkbenchIdentity(),
                expectedRevision: projectDocumentController.editingRevision,
                pointName: row.pointName || "", objectName:row.objectName || "", memberName:row.memberName || ""
            }
        root.editingSourceId = existing ? String(draft.sourceId || "") : (row.dataSourceId || "")
        root.editingTagPath = existing ? String(draft.tagPath || "") : (row.tagPath || "")
        root.statusMessage = stale ? "修订已变化：请核对当前连接与保留的草稿，再确认配置。" : ""
        connectionEditDialog.open()
    }
    function commitConnectionEdit() {
        if (!root.canEdit) { root.statusMessage = "当前工程只读，不能配置连接"; return }
        const c = root.connectionEditContext
        if (!c || !c.connectionId) return
        if (!root.contextMatches(c)) {
            root.statusMessage = "配置失败：工程或编辑已变更，请重新打开该连接"
            connectionEditDialog.close()
            return
        }
        const result = projectDocumentController.configureEditingConnectionSource(
            c.connectionId, root.editingSourceId, root.editingTagPath.trim(), c.expectedRevision)
        if (!result || !result.connectionId) {
            root.statusMessage = "配置失败：" + projectDocumentController.lastError
            return
        }
        if (root.shellRoot) {
            root.shellRoot.clearConnectionEditDraft(c.connectionId)
            root.shellRoot.projectDirty = true
        }
        root.statusMessage = "已配置 MQTT 来源与点位路径（设计期草稿，未连接、无现场数据）。"
        root.connectionEditContext = ({})
        root.refreshConnections()
        connectionEditDialog.close()
    }

    // ── 删除连接（共享点位与正式绑定按引用保留） ──
    property var connectionRemoveContext: ({})
    function openConnectionRemove(row) {
        if (!root.canEdit || !row || !row.id || !root.shellRoot || !root.shellRoot.projectReady) return
        root.connectionRemoveContext = {
            connectionId: row.id, projectId: root.currentProjectIdentity(),
            identity: root.shellRoot.dataWorkbenchIdentity(),
            expectedRevision: projectDocumentController.editingRevision,
            objectInstanceId: row.objectId || "",
            label: (row.objectName || "") + " · " + (row.memberName || ""),
            pointName: String(row.pointName || ""),
            pointId: String(row.pointId || ""),
            hasSource: !!(row.dataSourceId || row.tagPath || row.protocol),
            presentationCount: projectDocumentController.editingMemberPresentationRefs().filter(
                function(r) { return r.connectionId === row.id }).length
        }
        confirmPresentationDelete.checked = false
        root.statusMessage = ""
        connectionRemoveDialog.open()
    }
    function commitClearConnectionSource() {
        if (!root.canEdit) return
        const c = root.connectionRemoveContext || {}
        if (!c.connectionId || !c.hasSource) return
        if (!root.contextMatches(c)) {
            root.statusMessage = "解除失败：工程或编辑已变更，请重新选择该连接"
            connectionRemoveDialog.close()
            return
        }
        if (!projectDocumentController.clearEditingConnectionSource(c.connectionId, c.expectedRevision)) {
            root.statusMessage = "解除失败：" + projectDocumentController.lastError
            return
        }
        if (root.shellRoot) {
            root.shellRoot.projectDirty = true
            root.shellRoot.clearConnectionEditDraft(c.connectionId)
        }
        root.selectedConnectionId = c.connectionId
        root.statusMessage = "已解除采集来源；工程点位、成员连接与画面引用均保留，可重新配置来源。"
        root.connectionRemoveContext = ({})
        root.refreshConnections()
        connectionRemoveDialog.close()
    }
    function commitConnectionRemove() {
        if (!root.canEdit) { root.statusMessage = "当前工程只读，不能删除连接"; return }
        const c = root.connectionRemoveContext
        if (!c || !c.connectionId) return
        if (!root.contextMatches(c)) {
            root.statusMessage = "删除失败：工程或编辑已变更，请重新打开该连接"
            connectionRemoveDialog.close()
            return
        }
        // The controller protects persisted ordinary bindings. An unsaved
        // canvas binding overlay has not yet reached that authority; don't
        // recycle its point while the edit is still uncommitted.
        if (root.shellRoot && root.shellRoot.projectDirty) {
            const overlays = root.shellRoot.objectBindings || {}
            for (const key in overlays) {
                const arr = overlays[key]
                if (!Array.isArray(arr)) {
                    root.statusMessage = "删除被拒绝：存在未保存且无法确认的绑定，请先保存工程。"
                    connectionRemoveDialog.close()
                    return
                }
                for (const choice of arr) {
                    const value = choice && typeof choice === "object"
                        ? String(choice.sourceRef || choice.tag || "") : String(choice || "")
                    if (value && (value === c.pointName || value === c.pointId)) {
                        root.statusMessage = "删除被拒绝：该点位有未保存的绑定，请先保存，或仅解除采集来源。"
                        connectionRemoveDialog.close()
                        return
                    }
                }
            }
        }
        if (!projectDocumentController.removeEditingMeasurementConnectionDraft(
                c.connectionId, c.expectedRevision, confirmPresentationDelete.checked)) {
            root.statusMessage = projectDocumentController.lastError === "MEMBER_CONNECTION_HAS_PRESENTATION_REFERENCES"
                ? "删除被拒绝：存在画面成员引用。请解除采集来源，或明确确认永久删除引用。"
                : "删除失败：" + projectDocumentController.lastError
            return
        }
        const doc = projectDocumentController.editingDocument || {}
        if (root.shellRoot && doc.project) root.shellRoot.projectTags = doc.project.tags || []
        if (root.shellRoot) {
            root.shellRoot.projectDirty = true
            root.shellRoot.clearConnectionEditDraft(c.connectionId)
            if (typeof root.shellRoot.objectTabKey === "function"
                    && typeof root.shellRoot.closeObjectTab === "function") {
                const key = root.shellRoot.objectTabKey("connection", c.connectionId,
                    "dataSources", String(c.objectInstanceId || ""))
                root.shellRoot.closeObjectTab(key)
            }
        }
        root.selectedConnectionId = ""
        root.statusMessage = "成员连接已永久删除"
            + (c.presentationCount > 0 ? "，同时删除 " + c.presentationCount + " 个画面成员引用。" : "；未删除画面成员引用。")
            + "共享点位及其他正式绑定按引用保留。"
        root.connectionRemoveContext = ({})
        root.refreshConnections()
        connectionRemoveDialog.close()
    }
    Connections {
        target: projectDocumentController
        function onEditingDocumentChanged() { root.refreshConnections() }
    }
    function refreshConnections() {
        root.measurementConnections = projectDocumentController.editingMeasurementConnections()
    }

    function focusObject(objectId, connectionId, focusOnly) {
        if (!connectionId) {
            root.selectedObjectId = root.industrialObjects.some(function(o) { return o.id === objectId })
                ? String(objectId) : ""
            return
        }
        const connection = root.measurementConnections.find(function(c) { return c.id === connectionId })
        const oid = connection ? String((connection.target || {}).objectInstanceId || "") : ""
        const aid = connection ? String(connection.applicationInstanceId || "") : ""
        if (!connection || !oid || !aid
                || (objectId && objectId !== oid)
                || !root.industrialObjects.some(function(o) { return o.id === oid })
                || !root.applications.some(function(a) { return a.id === aid })) {
            root.selectedObjectId = ""
            root.selectedApplicationId = ""
            root.statusMessage = "连接或所属应用、对象已失效，请重新选择。"
            return
        }
        root.filterText = ""
        root.resolutionFilter = ""
        root.selectedApplicationId = aid
        root.selectedObjectId = oid
        const rows = root.visibleRows
        const index = rows.findIndex(function(r) { return r.id === connectionId })
        if (index < 0) {
            root.selectedConnectionId = ""
            root.statusMessage = "未找到该成员连接，无法定位。"
            return
        }
        root.selectedConnectionId = String(connectionId)
        connectionList.positionViewAtIndex(index, ListView.Contain)
        root.statusMessage = "已定位：" + rows[index].objectName + " · " + rows[index].memberName
        if (!focusOnly && root.canEdit) root.openConnectionEdit(rows[index])
    }

    function chooseConnection(row) {
        if (!row || !row.id || !row.objectId || !root.shellRoot) return false
        root.selectedConnectionId = row.id
        return root.shellRoot.activateObjectTabWithFocus("connection",row.id,"dataSources","",row.objectId,true)
    }
    function chooseCollection() {
        if (root.shellRoot) root.shellRoot.activatePageWithSession("dataSources","collection")
        root.selectedConnectionId=""
    }

    // Object and application filters govern the actual member table; editing is
    // a single selected row operation, with the existing stable-ID commands.
    ColumnLayout {
        anchors.fill: parent
        spacing: HyTokens.spaceSm
        Flow {
            Layout.fillWidth:true; Layout.preferredHeight:implicitHeight; spacing:6
            ComboBox {
                objectName:"memberEditorObjectCombo"
                width:Math.min(210,parent.width)
                model:[{id:"",label:"全部对象"}].concat(root.industrialObjects.map(function(o){return {id:o.id,label:o.name||"未命名对象"}}))
                textRole:"label"; valueRole:"id"
                currentIndex:Math.max(0,model.findIndex(function(o){return o.id===root.selectedObjectId}))
                onActivated:function(i){root.chooseCollection();root.selectedObjectId=model[i].id}
            }
            ComboBox {
                objectName:"memberEditorApplicationCombo"
                width:Math.min(210,parent.width)
                model:[{id:"",label:"全部应用"}].concat(root.applications.map(function(o){return {id:o.id,label:o.name||"未命名应用"}}))
                textRole:"label"; valueRole:"id"
                currentIndex:Math.max(0,model.findIndex(function(o){return o.id===root.selectedApplicationId}))
                onActivated:function(i){root.chooseCollection();root.selectedApplicationId=model[i].id}
            }
            HyButton { objectName:"memberEditorCreateButton"; text:"新建成员连接"; enabled:root.canEdit&&!!root.selectedObjectId&&!!root.selectedApplicationId; onClicked:root.openMeasurementDialog() }
        }
        Flow {
            Layout.fillWidth:true; Layout.preferredHeight:implicitHeight; spacing:6
            TextField { objectName:"memberSearchField"; width:Math.min(220,parent.width); placeholderText:"搜索对象 / 成员 / 点位"; text:root.filterText; onTextEdited:root.filterText=text }
            ComboBox {
                objectName:"memberStatusFilter"; width:Math.min(150,parent.width)
                model:[{key:"",label:"全部来源"},{key:"configured",label:"已配置定义"},{key:"unconfigured",label:"未配置来源"}]
                textRole:"label"; valueRole:"key"
                currentIndex:Math.max(0,model.findIndex(function(m){return m.key===root.resolutionFilter}))
                onActivated:function(i){root.resolutionFilter=model[i].key}
            }
            HyButton { objectName:"editConnectionButton"; text:"配置所选"; variant:"secondary"; enabled:root.canEdit&&!!root.selectedConnectionId
                onClicked:root.openConnectionEdit(root.visibleRows.find(function(r){return r.id===root.selectedConnectionId})) }
            HyButton { objectName:"removeConnectionButton"; text:"解除 / 删除"; variant:"ghost"; enabled:root.canEdit&&!!root.selectedConnectionId
                onClicked:root.openConnectionRemove(root.visibleRows.find(function(r){return r.id===root.selectedConnectionId})) }
            HyButton { objectName:"memberPointSelectionButton"; text:"定位点位"; variant:"ghost"; enabled:!!root.selectedConnectionId
                onClicked:{
                    const row=root.visibleRows.find(function(r){return r.id===root.selectedConnectionId})
                    if(row&&row.pointId)root.shellRoot.openDataWorkbenchPoint(row.pointId,row.pointName,"connection",row.id,row.objectId)
                }
            }
        }
        Text { Layout.fillWidth:true; text:root.statusMessage; visible:root.statusMessage.length>0; color:HyTokens.textSecondary; font.pixelSize:HyTokens.fontSizeBody; wrapMode:Text.WordWrap }
        Rectangle {
            Layout.fillWidth:true; Layout.fillHeight:true
            border.color:HyTokens.borderSubtle; color:HyTokens.surfacePanel; clip:true
            ColumnLayout {
                anchors.fill:parent; anchors.margins:1; spacing:0
                Row {
                    Layout.fillWidth:true; Layout.leftMargin:8; Layout.preferredHeight:32; visible:!root.compactTable
                    Cell { width:root.memberColumn("object"); height:32; text:"对象 / 成员"; heading:true }
                    Cell { width:root.memberColumn("point"); height:32; text:"工程点位"; heading:true }
                    Cell { width:root.memberColumn("source"); height:32; text:"采集定义 / 路径"; heading:true }
                    Cell { width:root.memberColumn("state"); height:32; text:"状态"; heading:true }
                }
                Cell {Layout.fillWidth:true;Layout.preferredHeight:32;visible:root.compactTable;text:"对象 · 成员 / 点位";heading:true}
                ListView {
                    id:connectionList
                    objectName:"memberEditorConnectionList"
                    Layout.fillWidth:true; Layout.fillHeight:true; clip:true
                    model:root.visibleRows; ScrollBar.vertical:ScrollBar{}
                    delegate: ItemDelegate {
                        id:cr
                        required property var modelData
                        required property int index
                        width:ListView.view.width; height:root.compactTable?64:48
                        leftPadding:8;rightPadding:8;topPadding:0;bottomPadding:0
                        objectName:"memberConnectionRow"
                        highlighted:root.selectedConnectionId===modelData.id
                        onClicked:root.chooseConnection(modelData)
                        onDoubleClicked:{root.chooseConnection(modelData);root.openConnectionEdit(modelData)}
                        background:Rectangle {
                            color:cr.highlighted?HyTokens.selectionBackground:cr.hovered||cr.index%2?HyTokens.surfacePanelAlt:HyTokens.surfacePanel
                            border.color:cr.activeFocus?HyTokens.brandPrimary:"transparent"
                        }
                        contentItem:Item {
                            Row {
                                anchors.fill:parent; visible:!root.compactTable
                                Column {
                                    width:root.memberColumn("object"); spacing:1; anchors.verticalCenter:parent.verticalCenter
                                    Cell {width:parent.width;height:20;text:cr.modelData.objectName;chosen:cr.highlighted}
                                    Cell {width:parent.width;height:20;text:cr.modelData.memberName;chosen:cr.highlighted;secondary:true}
                                }
                                Column {
                                    width:root.memberColumn("point"); spacing:1; anchors.verticalCenter:parent.verticalCenter
                                    Cell {width:parent.width;height:20;text:cr.modelData.pointName;chosen:cr.highlighted}
                                    Cell {width:parent.width;height:20;text:cr.modelData.unit||"单位未配置";chosen:cr.highlighted;secondary:true}
                                }
                                Column {
                                    width:root.memberColumn("source"); spacing:1; anchors.verticalCenter:parent.verticalCenter
                                    Cell {width:parent.width;height:20;text:cr.modelData.dataSourceLabel||"未配置";chosen:cr.highlighted}
                                    Cell {width:parent.width;height:20;text:cr.modelData.tagPath||"—";chosen:cr.highlighted;secondary:true}
                                }
                                Cell {width:root.memberColumn("state");height:parent.height;text:cr.modelData.resolution;chosen:cr.highlighted}
                            }
                            Column {
                                anchors.fill:parent;anchors.topMargin:4;spacing:1;visible:root.compactTable
                                Cell {width:parent.width;height:18;text:cr.modelData.objectName+" · "+cr.modelData.memberName;chosen:cr.highlighted}
                                Cell {width:parent.width;height:18;text:cr.modelData.pointName;chosen:cr.highlighted}
                                Cell {width:parent.width;height:18;text:(cr.modelData.dataSourceLabel||"未配置来源")+" · "+cr.modelData.resolution;chosen:cr.highlighted;secondary:true}
                            }
                        }
                    }
                    Label { anchors.centerIn:parent; visible:connectionList.count===0; text:"未找到符合条件的成员连接"; color:HyTokens.textSecondary; font.pixelSize:HyTokens.fontSizeBody }
                }
            }
        }
        Text {
            Layout.fillWidth:true; wrapMode:Text.WordWrap
            text:{
                const r=root.visibleRows.find(function(row){return row.id===root.selectedConnectionId})
                return r? r.objectName+" · "+r.memberName+" → "+r.pointName+" · "+(r.dataSourceLabel||"未配置来源")+(r.tagPath?" / "+r.tagPath:"")+" · 无现场观测"
                    : root.visibleRows.length+" 条成员连接 · 仅工程设计，未验证现场连接"
            }
            color:HyTokens.textSecondary; font.pixelSize:HyTokens.fontSizeBody
        }
    }
    component Cell: Text {
        property bool heading:false
        property bool chosen:false
        property bool secondary:false
        color:HyTokens.selectedForeground(chosen,heading||secondary?HyTokens.textSecondary:HyTokens.textPrimary)
        font.family:HyTokens.fontFamily; font.pixelSize:HyTokens.fontSizeBody; font.bold:heading
        elide:Text.ElideRight; verticalAlignment:Text.AlignVCenter; leftPadding:4
    }

    Dialog {
        id: measurementDialog
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: Math.min(510, parent.width-24); modal: true
        title: "关联工业对象测量成员"
        standardButtons: Dialog.Cancel
        ColumnLayout {
            width: parent.width; spacing: 9
            Text {
                Layout.fillWidth: true
                text: "为选中的工程对象测量成员新增独立点位。此操作只建立工程设计连接，不能证明采集已连接、已观测或实时有效。"
                wrapMode: Text.WordWrap; color: HyTokens.textPrimary
            }
            ComboBox {
                Layout.fillWidth: true
                model: root.selectedMeasurementMembers.map(function (m) {
                    return m.name + (m.unit ? "（" + m.unit + "）" : "")
                })
                currentIndex: {
                    for (let i = 0; i < root.selectedMeasurementMembers.length; ++i)
                        if (root.selectedMeasurementMembers[i].id === root.selectedMeasurementMemberId) return i
                    return -1
                }
                onActivated: function (index) {
                    const m = root.selectedMeasurementMembers[index]
                    root.selectedMeasurementMemberId = m ? m.id : ""
                }
            }
            TextField {
                Layout.fillWidth: true
                placeholderText: "新点位名称（必须与现有点位不同）"
                text: root.newMeasurementPointName
                onTextEdited: root.newMeasurementPointName = text
            }
            Text {
                Layout.fillWidth: true; text: root.measurementStatus
                visible: root.measurementStatus.length > 0
                color: HyTokens.stateCritical; wrapMode: Text.WordWrap
            }
            Button {
                objectName: "commitMeasurementConnectionButton"
                text: "新增点位并建立连接"
                enabled: root.newMeasurementPointName.trim().length > 0
                onClicked: root.createMeasurementConnection()
            }
        }
    }

    Dialog {
        id: connectionEditDialog
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: Math.min(460, parent.width-24); modal: true
        title: "配置 MQTT 数据来源"
        standardButtons: Dialog.Cancel
        onRejected: {
            const cid = String(root.connectionEditContext.connectionId || "")
            if (cid && root.shellRoot && root.shellRoot.dataWorkbenchContextMatches(root.connectionEditContext))
                root.shellRoot.clearConnectionEditDraft(cid)
            root.connectionEditContext = ({})
            root.editingSourceId = ""
            root.editingTagPath = ""
        }
        ColumnLayout {
            width: parent.width; spacing: 9
            Text {
                Layout.fillWidth: true
                text: "点位名与数据来源分别配置。选择已启用的 MQTT 数据源并填写真实点位路径"
                    + "（wire: huayan/v1/tags/<点位路径>）。配置有效不等于已连接；不影响其它泵的来源与已有绑定。"
                wrapMode: Text.WordWrap; color: HyTokens.textPrimary
            }
            Text {
                Layout.fillWidth: true
                text: [root.connectionEditContext.objectName,root.connectionEditContext.memberName,root.connectionEditContext.pointName].filter(function(v){return !!v}).join(" · ")
                color: HyTokens.textSecondary; font.pixelSize: HyTokens.fontSizeCaption
            }
            ComboBox {
                objectName: "connectionSourceCombo"
                Layout.fillWidth: true
                model: root.mqttSources(); textRole: "label"; valueRole: "id"
                currentIndex: {
                    for (let i = 0; i < model.length; ++i)
                        if (model[i].id === root.editingSourceId) return i
                    return -1
                }
                onActivated: function (index) {
                    root.editingSourceId = index >= 0 && index < model.length ? model[index].id : ""
                }
            }
            TextField {
                objectName: "connectionTagPathField"
                Layout.fillWidth: true
                placeholderText: "点位路径，如：pump1.outlet_pressure"
                text: root.editingTagPath
                onTextEdited: root.editingTagPath = text
            }
            Text { Layout.fillWidth:true; visible:root.statusMessage.length>0; text:root.statusMessage; color:HyTokens.textSecondary; wrapMode:Text.WordWrap }
            Button {
                objectName: "commitConnectionEditButton"
                text: "确认配置"
                enabled: root.canEdit && root.editingSourceId.length > 0 && root.editingTagPath.trim().length > 0
                onClicked: root.commitConnectionEdit()
            }
        }
    }

    Dialog {
        id: connectionRemoveDialog
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: Math.min(460, parent.width-24); modal: true
        title: "成员连接操作"
        standardButtons: Dialog.Cancel
        ColumnLayout {
            width: parent.width; spacing: 9
            Text {
                Layout.fillWidth: true
                text: "「" + (root.connectionRemoveContext.label || "") + "」：解除采集来源可重新配置，保留成员连接、点位及画面绑定。"
                    + " 永久删除会清除该连接的画面成员引用，重建连接不会自动还原。"
                wrapMode: Text.WordWrap; color: HyTokens.textPrimary
            }
            Button {
                objectName: "clearConnectionSourceButton"
                text: "解除采集来源（保留关联）"
                enabled: root.canEdit && !!root.connectionRemoveContext.hasSource
                onClicked: root.commitClearConnectionSource()
            }
            CheckBox {
                id: confirmPresentationDelete
                objectName: "confirmPresentationDelete"
                visible: (root.connectionRemoveContext.presentationCount || 0) > 0
                text: "同时永久删除 " + (root.connectionRemoveContext.presentationCount || 0) + " 个画面成员引用"
            }
            Button {
                objectName: "commitConnectionRemoveButton"
                text: "永久删除连接"
                enabled: root.canEdit && (!(root.connectionRemoveContext.presentationCount > 0) || confirmPresentationDelete.checked)
                onClicked: root.commitConnectionRemove()
            }
        }
    }
}

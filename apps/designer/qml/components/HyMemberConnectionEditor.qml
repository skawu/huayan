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

    function currentProjectIdentity() {
        const p = root.shellRoot && root.shellRoot.currentProject ? root.shellRoot.currentProject : ({})
        return String(p.projectId || "")
    }
    function selectedObject() {
        return root.industrialObjects.find(function (o) { return o.id === root.selectedObjectId }) || null
    }
    function selectedApplication() {
        return root.applications.find(function (a) { return a.id === root.selectedApplicationId }) || null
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
        if (root.currentProjectIdentity() !== c.projectId
                || projectDocumentController.editingRevision !== c.expectedRevision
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
            let objectName = oid, memberName = mid, pointName = pid
            const object = root.industrialObjects.find(function (o) { return o.id === oid })
            if (object) objectName = object.name || oid
            const type = object ? root.selectedTypeFor(object) : null
            if (type) {
                const m = (type.members || []).find(function (x) { return x.id === mid })
                if (m) memberName = m.name || mid
            }
            const tag = tags.find(function (t) { return t.id === pid })
            if (tag) pointName = tag.name || pid
            rows.push({
                id: c.id || "", objectName: objectName, memberName: memberName,
                pointName: pointName, pointId: pid, objectId: oid, memberId: mid,
                dataSourceId: src.dataSourceId || "",
                dataSourceLabel: src.dataSourceId ? (sources[src.dataSourceId] || src.dataSourceId) : "",
                tagPath: src.tagPath || "", protocol: src.protocol || "",
                resolution: c.resolution || "Unresolved"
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
        root.connectionEditContext = (draft && draft.context && draft.context.connectionId === row.id)
            ? Object.assign({}, draft.context)
            : {
                connectionId: row.id, projectId: root.currentProjectIdentity(),
                expectedRevision: projectDocumentController.editingRevision,
                pointName: row.pointName || ""
            }
        root.editingSourceId = draft && draft.sourceId ? String(draft.sourceId) : (row.dataSourceId || "")
        root.editingTagPath = draft && draft.tagPath ? String(draft.tagPath) : (row.tagPath || "")
        root.statusMessage = ""
        connectionEditDialog.open()
    }
    function commitConnectionEdit() {
        if (!root.canEdit) { root.statusMessage = "当前工程只读，不能配置连接"; return }
        const c = root.connectionEditContext
        if (!c || !c.connectionId) return
        if (root.currentProjectIdentity() !== c.projectId
                || projectDocumentController.editingRevision !== c.expectedRevision) {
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
        if (root.currentProjectIdentity() !== c.projectId
                || projectDocumentController.editingRevision !== c.expectedRevision) {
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
        if (root.currentProjectIdentity() !== c.projectId
                || projectDocumentController.editingRevision !== c.expectedRevision) {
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
        root.selectedApplicationId = aid
        root.selectedObjectId = oid
        const rows = root.connectionRows()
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

    // ── 编辑器主体：对象/成员选择 + 连接表 ──
    ColumnLayout {
        anchors.fill: parent
        spacing: HyTokens.spaceSm

        RowLayout {
            Layout.fillWidth: true
            spacing: HyTokens.spaceSm
            ComboBox {
                objectName: "memberEditorObjectCombo"
                Layout.preferredWidth: 240
                model: root.industrialObjects.map(function (o) { return { id: o.id, label: o.name || o.id } })
                textRole: "label"; valueRole: "id"
                currentIndex: {
                    for (let i = 0; i < model.length; ++i)
                        if (model[i].id === root.selectedObjectId) return i
                    return -1
                }
                onActivated: function (index) {
                    root.selectedObjectId = index >= 0 && index < model.length ? model[index].id : ""
                }
            }
            ComboBox {
                objectName: "memberEditorApplicationCombo"
                Layout.preferredWidth: 220
                model: root.applications.map(function (a) { return { id: a.id, label: a.name || a.id } })
                textRole: "label"; valueRole: "id"
                currentIndex: {
                    for (let i = 0; i < model.length; ++i)
                        if (model[i].id === root.selectedApplicationId) return i
                    return -1
                }
                onActivated: function (index) {
                    root.selectedApplicationId = index >= 0 && index < model.length ? model[index].id : ""
                }
            }
            Button {
                objectName: "memberEditorCreateButton"
                text: "新增点位并建立连接"
                enabled: root.canEdit
                onClicked: root.openMeasurementDialog()
            }
        }

        Text {
            Layout.fillWidth: true
            text: root.statusMessage
            visible: root.statusMessage.length > 0
            color: HyTokens.textSecondary
            font.family: HyTokens.fontFamily; font.pixelSize: HyTokens.fontSizeCaption
            wrapMode: Text.WordWrap
        }

        ListView {
            id: connectionList
            objectName: "memberEditorConnectionList"
            Layout.fillWidth: true; Layout.fillHeight: true
            clip: true
            model: root.connectionRows()
            delegate: Rectangle {
                required property var modelData
                width: ListView.view.width
                implicitHeight: 58
                radius: HyTokens.radiusSm
                color: root.selectedConnectionId === modelData.id ? HyTokens.selectionBackground : HyTokens.surfacePanelAlt
                border.width: root.selectedConnectionId === modelData.id ? HyTokens.borderWidthStrong : HyTokens.borderWidthDefault
                border.color: root.selectedConnectionId === modelData.id ? HyTokens.brandPrimary : HyTokens.borderSubtle
                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: HyTokens.spaceSm; anchors.rightMargin: HyTokens.spaceSm
                    ColumnLayout {
                        Layout.fillWidth: true; spacing: 2
                        Label {
                            Layout.fillWidth: true
                            text: modelData.objectName + " · " + modelData.memberName + "  ← 点位「" + modelData.pointName + "」"
                            color: HyTokens.selectedForeground(root.selectedConnectionId === modelData.id, HyTokens.textPrimary); font.pixelSize: HyTokens.fontSizeBody; font.bold: true
                            elide: Text.ElideRight
                        }
                        Label {
                            Layout.fillWidth: true
                            text: "设计期采集：" + (modelData.dataSourceLabel || "未配置")
                                + (modelData.tagPath ? (" / 路径 " + modelData.tagPath) : "")
                                + "  ·  " + modelData.resolution + "  ·  非运行映射"
                            color: HyTokens.selectedForeground(root.selectedConnectionId === modelData.id, HyTokens.textSecondary); font.pixelSize: HyTokens.fontSizeCaption
                            elide: Text.ElideRight
                        }
                    }
                    Button {
                        objectName: "editConnectionButton"
                        text: "配置MQTT来源"
                        font.pixelSize: 10
                        enabled: root.canEdit
                        onClicked: root.openConnectionEdit(modelData)
                    }
                    Button {
                        objectName: "removeConnectionButton"
                        text: "解除 / 删除"
                        font.pixelSize: 10
                        enabled: root.canEdit
                        onClicked: root.openConnectionRemove(modelData)
                    }
                }
            }
        }
    }

    Dialog {
        id: measurementDialog
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: 510; modal: true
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
        width: 460; modal: true
        title: "配置 MQTT 数据来源"
        standardButtons: Dialog.Cancel
        onRejected: {
            const cid = String(root.connectionEditContext.connectionId || "")
            if (cid && root.shellRoot) root.shellRoot.clearConnectionEditDraft(cid)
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
                text: "工程点位：" + (root.connectionEditContext.pointName || "")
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
        width: 460; modal: true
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

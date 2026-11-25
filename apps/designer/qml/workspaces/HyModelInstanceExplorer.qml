pragma ComponentBehavior: Bound

// 领域组件：模型实例与影响分析。
// 展示当前工程全部画面上的图元实例继承自哪个可复用类型、包含多少绑定；
// 类型定义变更后的影响由工程权威投影统计，实例定位经领域导航意图回到所属画面。
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Huayan.DesignSystem 1.0
import "../components"

Rectangle {
    id: root
    color: HyTokens.surfaceCanvas

    readonly property color panelColor: HyTokens.surfacePanel
    readonly property color panelAltColor: HyTokens.surfacePanelAlt
    readonly property color borderColor: HyTokens.borderSubtle
    readonly property color inkColor: HyTokens.textPrimary
    readonly property color mutedColor: HyTokens.textSecondary
    readonly property color accentColor: HyTokens.brandPrimary
    readonly property color successColor: HyTokens.stateGood

    // 由壳注入：用于跨页导航（去 canvas）与读取画布实例快照（lastCanvasWidgets）。
    property var shellRoot: null

    property var applications: []
    property var applicationDefinitions: []
    property var measurementConnections: []
    property var memberPresentationRefs: []   // 权威跨页成员引用投影
    property var selectedMeasurementMembers: []
    property string selectedMeasurementMemberId: ""
    property int selectedMeasurementIndex: 0
    // 稳定身份选择：业务命令按 (id, version) 定位，列表索引仅用于 ComboBox 显示。
    // 刷新/重排/删除后按 id 回选，不因下标漂移误选别的对象。
    property string selectedObjectId: ""
    property string selectedApplicationId: ""
    property string selectedIndustrialTypeId: ""
    property string selectedIndustrialTypeVersion: ""
    property string selectedRoleId: ""
    // 只按稳定身份定位；找不到即无选择，绝不回退列表下标（防止刷新/重排后误选另一台泵）。
    function selectedObject() {
        if (!root.selectedObjectId) return null
        for (let i = 0; i < root.industrialObjects.length; ++i)
            if (root.industrialObjects[i].id === root.selectedObjectId)
                return root.industrialObjects[i]
        return null
    }
    function selectedApplication() {
        if (!root.selectedApplicationId) return null
        for (let i = 0; i < root.applications.length; ++i)
            if (root.applications[i].id === root.selectedApplicationId)
                return root.applications[i]
        return null
    }
    function selectedIndustrialType() {
        if (!root.selectedIndustrialTypeId || !root.selectedIndustrialTypeVersion) return null
        for (let i = 0; i < root.industrialObjectTypes.length; ++i) {
            const t = root.industrialObjectTypes[i]
            if (t.id === root.selectedIndustrialTypeId
                    && t.version === root.selectedIndustrialTypeVersion)
                return t
        }
        return null
    }
    // 仅在用户显式点击列表时写入稳定身份（同步 index 仅供 ComboBox 显示）。
    function selectObjectAtIndex(index) {
        const o = root.industrialObjects[index]
        root.selectedObjectId = o ? o.id : ""
        root.selectedObjectIndex = index
        root.parameterInputs = ({})
        root.selectedRoleId = ""
    }
    function selectApplicationAtIndex(index) {
        const a = root.applications[index]
        root.selectedApplicationId = a ? a.id : ""
        root.selectedApplicationIndex = index
        root.selectedRoleId = ""
    }
    function selectTypeAtIndex(index) {
        const t = root.industrialObjectTypes[index]
        root.selectedIndustrialTypeId = t ? t.id : ""
        root.selectedIndustrialTypeVersion = t ? t.version : ""
        root.selectedIndustrialTypeIndex = index
        root.parameterInputs = ({})
    }
    // 刷新后按 id 回选 index；未匹配则清除失效身份与 index，明确"无选择"而非误选。
    function resyncIndicesFromIds() {
        let objFound = false, appFound = false, typeFound = false
        for (let i = 0; i < root.industrialObjects.length; ++i)
            if (root.industrialObjects[i].id === root.selectedObjectId) {
                root.selectedObjectIndex = i; objFound = true; break
            }
        if (!objFound) { root.selectedObjectId = ""; root.selectedObjectIndex = -1 }
        for (let i = 0; i < root.applications.length; ++i)
            if (root.applications[i].id === root.selectedApplicationId) {
                root.selectedApplicationIndex = i; appFound = true; break
            }
        if (!appFound) { root.selectedApplicationId = ""; root.selectedApplicationIndex = -1; root.selectedRoleId = "" }
        for (let i = 0; i < root.industrialObjectTypes.length; ++i) {
            const t = root.industrialObjectTypes[i]
            if (t.id === root.selectedIndustrialTypeId
                    && t.version === root.selectedIndustrialTypeVersion) {
                root.selectedIndustrialTypeIndex = i; typeFound = true; break
            }
        }
        if (!typeFound) { root.selectedIndustrialTypeId = ""; root.selectedIndustrialTypeVersion = ""; root.selectedIndustrialTypeIndex = -1 }
    }
    function newProjectTemplatesReady() {
        return !!root.shellRoot && root.shellRoot.projectReady
    }
    property string newMeasurementPointName: ""
    property string measurementStatus: ""
    // 打开对话框时捕获的稳定上下文：提交只认这份快照，拒绝陈旧/跨工程/换对象。
    property var measurementDialogContext: ({})
    function currentProjectIdentity() {
        const p = root.shellRoot && root.shellRoot.currentProject
            ? root.shellRoot.currentProject : ({})
        return String(p.projectId || "")
    }
    function openMeasurementDialog() {
        const object = root.selectedObject()
        const app = root.selectedApplication()
        if (!object || !app) {
            root.applicationStatus = "请先选择应用和具体工业对象"
            return
        }
        const tr = object.typeRef || {}
        let match = null
        for (let i = 0; i < root.industrialObjectTypes.length; ++i) {
            const t = root.industrialObjectTypes[i]
            if (t.id === tr.id && t.version === tr.version) { match = t; break }
        }
        const measures = match
            ? (match.members || []).filter(function(m) { return m.category === "measurement" }) : []
        if (measures.length === 0) {
            root.applicationStatus = "对象类型没有可用于数据映射的测量成员"
            return
        }
        root.selectedMeasurementMembers = measures
        // 捕获全部稳定身份 + 预期修订；成员按 id 选择，不再用列表 index。
        root.measurementDialogContext = {
            projectId: root.currentProjectIdentity(),
            applicationId: app.id,
            objectInstanceId: object.id,
            typeId: tr.id,
            typeVersion: tr.version,
            expectedRevision: projectDocumentController.editingRevision,
            memberIds: measures.map(function(m) { return m.id })
        }
        root.selectedMeasurementMemberId = ""
        root.newMeasurementPointName = ""
        root.measurementStatus = ""
        measurementDialog.open()
    }
    function createMeasurementConnection() {
        const c = root.measurementDialogContext
        const member = (root.selectedMeasurementMembers || []).find(function(m) {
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
        const doc = projectDocumentController.editingDocument || {}
        if (root.shellRoot && doc.project) {
            root.shellRoot.projectTags = doc.project.tags || []
            root.shellRoot.projectDirty = true
        }
        root.applicationStatus = "已建立独立点位连接。真实采集和画面组件尚未接线，当前无现场数据。"
        root.measurementDialogContext = ({})
        root.reloadApplications()
        measurementDialog.close()
    }

    // 真正可用的 MQTT 数据源：已启用、类型 mqtt、配置了主机；不宣称已连接。
    function mqttSources() {
        const controls = projectDocumentController
            ? projectDocumentController.editingDocument || {} : {}
        const project = controls.project || {}
        return (project.dataSources || []).filter(function (s) {
            const cfg = s.config || {}
            return s.type === "mqtt" && s.enabled === true
                && String(cfg.host || "").trim().length > 0
        }).map(function (s) {
            return { id: s.id || "", label: s.label || s.id || "MQTT 数据源" }
        })
    }
    // 成员数据来源行：全部事实按稳定 id 从当前工程权威解析，不另建副本。
    function connectionRows() {
        const rows = []
        const controls = projectDocumentController
            ? projectDocumentController.editingDocument || {} : {}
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
            for (const o of root.industrialObjects)
                if (o.id === oid) { objectName = o.name || oid; break }
            const tr = (root.industrialObjects.find(function (o) { return o.id === oid }) || {}).typeRef || {}
            for (const t of root.industrialObjectTypes)
                if (t.id === tr.id && t.version === tr.version)
                    for (const m of (t.members || []))
                        if (m.id === mid) { memberName = m.name || mid; break }
            for (const t of tags)
                if (t.id === pid) { pointName = t.name || pid; break }
            rows.push({
                id: c.id || "", objectName: objectName, memberName: memberName,
                pointName: pointName, pointId: pid,
                objectId: oid, memberId: mid,
                dataSourceId: src.dataSourceId || "",
                dataSourceLabel: src.dataSourceId ? (sources[src.dataSourceId] || src.dataSourceId) : "",
                tagPath: src.tagPath || "",
                protocol: src.protocol || "",
                resolution: c.resolution || "Unresolved"
            })
        }
        return rows
    }
    // 来源配置/删除均捕获稳定上下文；提交时校验工程身份与预期修订。
    property var connectionEditContext: ({})
    property string editingSourceId: ""
    property string editingTagPath: ""
    function openConnectionEdit(row) {
        if (!row || !row.id || !root.shellRoot || !root.shellRoot.projectReady) return
        if (root.mqttSources().length === 0) {
            root.applicationStatus = "请先在数据源工作区创建一个已启用的 MQTT 数据源"
            return
        }
        root.connectionEditContext = {
            connectionId: row.id,
            projectId: root.currentProjectIdentity(),
            expectedRevision: projectDocumentController.editingRevision,
            pointName: row.pointName || ""
        }
        root.editingSourceId = row.dataSourceId || ""
        root.editingTagPath = row.tagPath || ""
        root.applicationStatus = ""
        connectionEditDialog.open()
    }
    function commitConnectionEdit() {
        const c = root.connectionEditContext
        if (!c || !c.connectionId) return
        if (root.currentProjectIdentity() !== c.projectId
                || projectDocumentController.editingRevision !== c.expectedRevision) {
            root.applicationStatus = "配置失败：工程或编辑已变更，请重新打开该连接"
            connectionEditDialog.close()
            return
        }
        const result = projectDocumentController.configureEditingConnectionSource(
            c.connectionId, root.editingSourceId, root.editingTagPath.trim(), c.expectedRevision)
        if (!result || !result.connectionId) {
            root.applicationStatus = "配置失败：" + projectDocumentController.lastError
            return
        }
        if (root.shellRoot) root.shellRoot.projectDirty = true
        root.applicationStatus = "已配置 MQTT 来源与点位路径（设计期草稿，未连接、无现场数据）。"
        root.connectionEditContext = ({})
        root.reloadApplications()
        connectionEditDialog.close()
    }
    property var connectionRemoveContext: ({})
    function openConnectionRemove(row) {
        if (!row || !row.id || !root.shellRoot || !root.shellRoot.projectReady) return
        root.connectionRemoveContext = {
            connectionId: row.id,
            projectId: root.currentProjectIdentity(),
            expectedRevision: projectDocumentController.editingRevision,
            label: (row.objectName || "") + " · " + (row.memberName || "")
        }
        root.applicationStatus = ""
        connectionRemoveDialog.open()
    }
    function commitConnectionRemove() {
        const c = root.connectionRemoveContext
        if (!c || !c.connectionId) return
        if (root.currentProjectIdentity() !== c.projectId
                || projectDocumentController.editingRevision !== c.expectedRevision) {
            root.applicationStatus = "删除失败：工程或编辑已变更，请重新打开该连接"
            connectionRemoveDialog.close()
            return
        }
        if (!projectDocumentController.removeEditingMeasurementConnectionDraft(
                c.connectionId, c.expectedRevision)) {
            root.applicationStatus = "删除失败：" + projectDocumentController.lastError
            return
        }
        const doc = projectDocumentController.editingDocument || {}
        if (root.shellRoot && doc.project) root.shellRoot.projectTags = doc.project.tags || []
        if (root.shellRoot) root.shellRoot.projectDirty = true
        root.applicationStatus = "成员连接已删除；共享点位与已有绑定按引用保留。"
        root.connectionRemoveContext = ({})
        root.reloadApplications()
        connectionRemoveDialog.close()
    }
    property int selectedObjectIndex: 0
    property int selectedApplicationIndex: 0
    property string newApplicationName: ""
    property int applicationCapacity: 2
    property string applicationStatus: ""
    function reloadApplications() {
        root.applicationDefinitions = projectDocumentController
            ? projectDocumentController.editingApplicationDefinitions() : []
        root.applications = projectDocumentController
            ? projectDocumentController.editingApplicationInstances() : []
        root.measurementConnections = projectDocumentController
            ? projectDocumentController.editingMeasurementConnections() : []
        // 画面引用来自当前权威工程的全部页面，不用 lastCanvasWidgets 猜测。
        root.memberPresentationRefs = projectDocumentController
            ? projectDocumentController.editingMemberPresentationRefs() : []
        root.resyncIndicesFromIds()
    }
    function createMonitoringApplication() {
        const object = root.selectedObject()
        if (!object || !root.newApplicationName.trim() || !root.shellRoot ||
                !root.shellRoot.projectReady) {
            root.applicationStatus = "请先选择工业对象，填写监控应用名称"
            return
        }
        const app = projectDocumentController.createEditingMonitoringApplicationDraft(
            root.newApplicationName.trim(), object.id, root.applicationCapacity,
            projectDocumentController.editingRevision)
        if (!app || !app.id) {
            root.applicationStatus = "创建失败：" + projectDocumentController.lastError
            return
        }
        root.shellRoot.projectDirty = true
        root.selectedApplicationId = app.id
        root.reloadApplications()
        root.applicationStatus = "已建立监控应用并分配首台设备。点位与现场数据尚未映射。"
    }
    // 当前应用定义暴露的角色（按 definitionRef 的 id+version 精确解析，不回退旧版本）。
    function availableRoles() {
        const app = root.selectedApplication()
        if (!app || !app.definitionRef) return []
        for (let i = 0; i < root.applicationDefinitions.length; ++i) {
            const d = root.applicationDefinitions[i]
            if (d.id === app.definitionRef.id && d.version === app.definitionRef.version)
                return d.roles || []
        }
        return []
    }
    function assignSelectedObject() {
        const app = root.selectedApplication()
        const object = root.selectedObject()
        if (!app || !object) {
            root.applicationStatus = "请选择工程应用和待加入的工业对象"
            return
        }
        // 角色必须由用户显式选择，绝不默认 roles[0] 冒充通用分配。
        const roleId = root.selectedRoleId
        const roles = root.availableRoles()
        let valid = false
        for (let i = 0; i < roles.length; ++i)
            if (roles[i].id === roleId) { valid = true; break }
        if (!roleId || !valid) {
            root.applicationStatus = "请先为该对象选择具体角色"
            return
        }
        const assigned = projectDocumentController.assignEditingObjectToApplicationRole(
            app.id, roleId, object.id, projectDocumentController.editingRevision)
        if (!assigned || !assigned.id) {
            root.applicationStatus = "分配失败：" + projectDocumentController.lastError
            return
        }
        root.shellRoot.projectDirty = true
        root.reloadApplications()
        root.applicationStatus = "已分配 " + object.name + "。继续保存工程；成员数据映射尚未完成。"
    }
    property var industrialObjectTypes: []
    property var industrialObjects: []
    property int selectedIndustrialTypeIndex: 0
    property var parameterInputs: ({})
    property string newObjectName: ""
    property string industrialObjectStatus: ""
    function currentIndustrialType() {
        return root.selectedIndustrialType()
    }
    function configurableMembers() {
        const type = root.currentIndustrialType()
        return type ? (type.members || []).filter(function (m) {
            return m.configurable === true && m.category !== "measurement"
        }) : []
    }
    function reloadIndustrialObjects() {
        root.industrialObjectTypes = projectDocumentController
            ? projectDocumentController.editingObjectTypes() : []
        root.industrialObjects = projectDocumentController
            ? projectDocumentController.editingObjectInstances() : []
        root.resyncIndicesFromIds()
        // 不自动替用户选择：首次进入无选择，用户显式选中才赋稳定身份。
        // resyncIndicesFromIds 已对失效身份清空，不再把 index 回退成"另一台泵"。
    }
    function createIndustrialObject() {
        const type = root.currentIndustrialType()
        if (!type || !root.shellRoot || !root.shellRoot.projectReady) return
        if (!root.newObjectName.trim()) {
            root.industrialObjectStatus = "请输入具体设备名称"
            return
        }
        const overrides = {}
        const members = root.configurableMembers()
        for (let i = 0; i < members.length; ++i) {
            const m = members[i]
            const entered = root.parameterInputs[m.id]
            if (entered === undefined || String(entered).trim() === "") continue
            const n = Number(entered)
            if (!isFinite(n) || (m.valueType === "integer" && Math.floor(n) !== n)) {
                root.industrialObjectStatus = "参数「" + m.name + "」不是合法数字"
                return
            }
            overrides[m.id] = n
        }
        const instance = projectDocumentController.instantiateEditingObjectDraft(
            type.id, type.version, root.newObjectName.trim(), overrides,
            projectDocumentController.editingRevision)
        if (!instance || !instance.id) {
            root.industrialObjectStatus = "实例创建失败：" + projectDocumentController.lastError
            return
        }
        root.shellRoot.projectDirty = true
        root.industrialObjectStatus = "已创建对象实例草稿（保存工程后持久化）；现场点位与画面尚未关联。"
        root.newObjectName = ""
        root.parameterInputs = ({})
        root.reloadIndustrialObjects()
        root.selectedObjectId = instance.id
        root.resyncIndicesFromIds()
    }
    // 编辑选中实例的可配置参数：绑定对象 id / 类型版本 / 预期修订，逐项校验。
    function updateSelectedObjectParams() {
        const object = root.selectedObject()
        if (!object || !root.shellRoot || !root.shellRoot.projectReady) {
            root.industrialObjectStatus = "请先选择要编辑的对象实例"
            return
        }
        const overrides = {}
        const members = root.configurableMembersFor(object)
        for (let i = 0; i < members.length; ++i) {
            const m = members[i]
            const entered = root.parameterInputs[m.id]
            if (entered === undefined || String(entered).trim() === "") continue
            const n = Number(entered)
            if (!isFinite(n) || (m.valueType === "integer" && Math.floor(n) !== n)) {
                root.industrialObjectStatus = "参数「" + m.name + "」不是合法数字"
                return
            }
            overrides[m.id] = n
        }
        if (Object.keys(overrides).length === 0) {
            root.industrialObjectStatus = "没有可更新的参数（测量值不是工程参数）"
            return
        }
        const updated = projectDocumentController.updateEditingObjectInstanceDraft(
            object.id, overrides, projectDocumentController.editingRevision)
        if (!updated || !updated.id) {
            root.industrialObjectStatus = "参数更新失败：" + projectDocumentController.lastError
            return
        }
        root.shellRoot.projectDirty = true
        root.industrialObjectStatus = "已更新 " + object.name + " 的独立参数（保存工程后持久化）。"
        root.parameterInputs = ({})
        root.reloadIndustrialObjects()
        root.selectedObjectId = object.id
        root.resyncIndicesFromIds()
    }
    // 按具体实例的类型 (id, version) 解析可配置成员，避免跨版本误用成员定义。
    function configurableMembersFor(object) {
        if (!object || !object.typeRef) return []
        for (let i = 0; i < root.industrialObjectTypes.length; ++i) {
            const t = root.industrialObjectTypes[i]
            if (t.id === object.typeRef.id && t.version === object.typeRef.version)
                return (t.members || []).filter(function (m) {
                    return m.configurable === true && m.category !== "measurement"
                })
        }
        return []
    }
    property var instances: []
    property var typeVersions: ({})     // 类型 id（用户类型 ∪ 内置资产）→ 当前版本
    property var typeNames: ({})        // 类型 id → 显示名
    property var typeSummary: []        // where-used 摘要：按类型分组（实例数 / 待升级数）
    property int driftedCount: 0        // 全部待升级实例数（用于批量升级）
    // #1177 GUI 打磨：壳级选中类型（modelBrowser/modelDefinition 选中类型、modelInstances 点击实例均写入），用于高亮其 where-used 分组。
    property string highlightedType: (typeof shellRoot !== "undefined" && shellRoot) ? shellRoot.selectedComponentType : ""
    function reload() {
        root.instances = shellRoot && typeof shellRoot.projectModelInstances === "function"
            ? shellRoot.projectModelInstances() : []
        const map = {}; const names = {}; const byType = {}
        if (typeof projectDocumentController !== "undefined" && projectDocumentController) {
            const uc = (projectDocumentController.userComponentCatalog && projectDocumentController.userComponentCatalog()) || {}
            const ucComps = uc.components || []
            for (let i = 0; i < ucComps.length; ++i) {
                map[ucComps[i].id] = ucComps[i].version || "1.0.0"
                names[ucComps[i].id] = ucComps[i].name || ucComps[i].id
            }
            const ac = (projectDocumentController.assetCatalog && projectDocumentController.assetCatalog()) || {}
            const acComps = ac.components || []
            for (let i = 0; i < acComps.length; ++i) {
                const aid = acComps[i].id || ""
                if (acComps[i].version) map[aid] = acComps[i].version   // 无版本的内置资产不纳入 drift
                if (!names[aid]) names[aid] = acComps[i].name || acComps[i].displayName || aid
            }
        }
        let totalDrifted = 0
        for (let k = 0; k < root.instances.length; ++k) {
            const w = root.instances[k]
            const id = w.componentType || w.assetId || ""
            if (!map[id]) continue
            if (!byType[id]) byType[id] = { id: id, name: names[id] || id, version: map[id], count: 0, drifted: 0 }
            byType[id].count += 1
            if (w.sourceVersion && w.sourceVersion !== map[id]) { byType[id].drifted += 1; totalDrifted += 1 }
        }
        const summary = []
        for (const key in byType) summary.push(byType[key])
        root.typeVersions = map
        root.typeNames = names
        root.typeSummary = summary
        root.driftedCount = totalDrifted
        root.reloadIndustrialObjects()
        root.reloadApplications()
    }
    Connections {
        target: projectDocumentController
        function onEditingDocumentChanged() { root.reload() }
        // 工程修订变化即刷新连接与跨页引用统计，保持首次进入/跨页/切工程一致。
        function onEditingRevisionChanged() { root.reloadApplications() }
    }
    // #1177 GUI 打磨：用户类型被编辑/保存/导入（userComponentsChanged）后，where-used 摘要即时反映
    // 类型最新显示名与版本（与 modelDefinition 同源刷新），保证影响分析所见即定义端当前态。
    Connections {
        target: projectDocumentController
        function onUserComponentsChanged() { root.reload() }
    }
    // #1177 版本化模板：实例是否「待升级」——实例来源类型版本落后于类型当前版本（用户类型 + 内置资产均纳入）。
    function isDrifted(w) {
        if (!w) return false
        const id = w.componentType || w.assetId || ""
        if (!root.typeVersions[id]) return false
        return (w.sourceVersion || "") !== root.typeVersions[id]
    }
    function currentVersionOf(w) { return root.typeVersions[w.componentType || w.assetId || ""] || "" }
    // #1177 模型创作 UI 打磨：实例→画布跳转——点击实例行去 canvas 高亮该实例（按 id）。
    // 同时把该实例的来源类型广播为壳级选中类型，使 canvas 高亮同类型全部实例（类型→实例联动）。
    function goToWidget(w) {
        if (typeof root.shellRoot === "undefined" || !root.shellRoot || !w) return
        root.shellRoot.selectedComponentType = w.componentType || w.assetId || ""
        root.shellRoot.navigateTo("model.instance.locate", {
            screenId: w._pageId || "",
            widgetId: w.id || ""
        })
    }

    // 第四层上下文：投影当前选中的工业对象/应用/类型真实事实，不把设计态引用冒充运行值。
    function syncInspector() {
        if (!root.shellRoot || typeof root.shellRoot.setContextSelection !== "function") return
        const obj = root.industrialObjects.find(function (o) { return o.id === root.selectedObjectId })
        const app = root.applications.find(function (a) { return a.id === root.selectedApplicationId })
        const type = root.selectedIndustrialType()
        const fields = []
        if (obj) {
            fields.push({ label: "工业对象", value: obj.name || obj.id })
            fields.push({ label: "对象身份", value: obj.id })
            if (obj.typeRef) fields.push({ label: "类型版本", value: String(obj.typeRef.id || "") + " @ " + String(obj.typeRef.version || "") })
            if (obj.parameterValues) fields.push({ label: "参数覆盖", value: String(Object.keys(obj.parameterValues).length) + " 项" })
        }
        if (app) {
            fields.push({ label: "工业应用", value: app.name || app.id })
            fields.push({ label: "应用身份", value: app.id })
        }
        if (type) fields.push({ label: "所选类型", value: (type.name || type.id || "") + " · " + ((type.members || []).length) + " 成员" })
        fields.push({ label: "采集连接", value: root.measurementConnections.length + " 条（设计期 Unresolved）" })
        if (fields.length === 0) fields.push({ label: "提示", value: "选择工业对象或应用以查看其工程事实。" })
        root.shellRoot.setContextSelection("模型实例上下文", fields)
    }
    onSelectedObjectIdChanged: root.syncInspector()
    onSelectedApplicationIdChanged: root.syncInspector()
    onSelectedIndustrialTypeIdChanged: root.syncInspector()
    onMeasurementConnectionsChanged: root.syncInspector()
    Component.onCompleted: { root.reload(); root.syncInspector() }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        Rectangle {
            Layout.fillWidth: true; Layout.preferredHeight: 52
            color: root.panelColor; border.width: 1; border.color: root.borderColor
            RowLayout {
                anchors.fill: parent; anchors.leftMargin: 14; anchors.rightMargin: 14
                Text { text: "模型实例与影响"; color: root.inkColor; font.bold: true; font.family: HyTokens.fontFamily; font.pixelSize: 15 }
                Text { text: root.instances.length + " 个画布实例" + (root.driftedCount > 0 ? " · " + root.driftedCount + " 待升级" : " · 全同步"); color: root.driftedCount > 0 ? root.accentColor : root.mutedColor; font.family: HyTokens.fontFamily; font.pixelSize: 11 }
                Item { Layout.fillWidth: true }
                // 跨页批量升级需要工程权威的单事务 revision 操作；当前不提供伪批量入口。
                Button { text: "打开画面画布"; font.family: HyTokens.fontFamily; onClicked: { if (root.shellRoot) root.shellRoot.navigateTo("screen.canvas", {}) } }
            }
        }

        Rectangle {
            Layout.fillWidth: true; Layout.preferredHeight: 40
            color: root.panelAltColor
            Text {
                anchors.verticalCenter: parent.verticalCenter; anchors.left: parent.left; anchors.leftMargin: 14
                text: "统计当前工程全部画面的图元实例及类型版本。点击实例可定位到所属画面；升级逐实例执行，不把单画面操作误称为跨页批量修改。"
                color: root.mutedColor; font.family: HyTokens.fontFamily; font.pixelSize: 10; wrapMode: Text.Wrap
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: industrialCol.implicitHeight + 18
            color: root.panelColor
            border.color: root.borderColor
            ColumnLayout {
                id: industrialCol
                anchors { left: parent.left; right: parent.right; top: parent.top; margins: 10 }
                spacing: 6
                Text {
                    text: "工程工业对象 · " + root.industrialObjects.length + " 个实例（草稿）"
                    color: root.inkColor; font.bold: true; font.pixelSize: 14
                }
                Text {
                    Layout.fillWidth: true
                    text: "这里创建具体工业对象，与下方「画布图元实例」不同。对象拥有类型版本和受控参数，但尚未建立数据连接和表现关联，不代表已投运。"
                    color: root.mutedColor; font.pixelSize: 11; wrapMode: Text.WordWrap
                }
                RowLayout {
                    Layout.fillWidth: true
                    ComboBox {
                        Layout.preferredWidth: 240
                        enabled: root.industrialObjectTypes.length > 0
                        model: root.industrialObjectTypes.map(function (t) {
                            return t.name + " · v" + t.version
                        })
                        currentIndex: root.selectedIndustrialTypeIndex
                        onActivated: function(index) { root.selectTypeAtIndex(index) }
                    }
                    TextField {
                        Layout.fillWidth: true
                        placeholderText: "具体设备名称，如：2# 泵"
                        text: root.newObjectName
                        onTextEdited: root.newObjectName = text
                    }
                    Button {
                        text: "建立对象实例"
                        enabled: root.industrialObjectTypes.length > 0
                            && !!root.shellRoot && root.shellRoot.projectReady
                        onClicked: root.createIndustrialObject()
                    }
                }
                Repeater {
                    model: root.configurableMembers()
                    delegate: RowLayout {
                        required property var modelData
                        Layout.fillWidth: true
                        Text {
                            Layout.preferredWidth: 155
                            text: modelData.name + " · " + modelData.valueType
                            color: root.inkColor; font.pixelSize: 11
                        }
                        TextField {
                            Layout.fillWidth: true
                            placeholderText: "实例参数覆盖值（不填则继承定义）"
                            onTextEdited: {
                                const next = Object.assign({}, root.parameterInputs)
                                next[modelData.id] = text
                                root.parameterInputs = next
                            }
                        }
                    }
                }
                Text {
                    Layout.fillWidth: true
                    visible: root.industrialObjectTypes.length === 0
                    text: "当前工程尚无工业对象类型，请先在「模型定义」中建立对象类型草稿。"
                    color: root.mutedColor; font.pixelSize: 11
                }
                Text {
                    Layout.fillWidth: true
                    visible: root.industrialObjectStatus.length > 0
                    text: root.industrialObjectStatus
                    color: root.mutedColor; font.pixelSize: 11; wrapMode: Text.WordWrap
                }
                Text {
                    Layout.fillWidth: true
                    visible: root.industrialObjects.length > 0
                    text: root.industrialObjects.map(function (o) {
                        return o.name + " · 类型版本 " + (o.typeRef ? o.typeRef.version : "?")
                            + " · 草稿"
                    }).join("    |    ")
                    color: root.inkColor; font.pixelSize: 11; wrapMode: Text.WordWrap
                }
                RowLayout {
                    Layout.fillWidth: true
                    visible: root.industrialObjects.length > 0
                    Text { text: "编辑实例参数"; color: root.inkColor; font.pixelSize: 11 }
                    ComboBox {
                        Layout.preferredWidth: 170
                        model: root.industrialObjects.map(function (o) {
                            return o.name + " · v" + (o.typeRef ? o.typeRef.version : "?")
                        })
                        currentIndex: root.selectedObjectIndex
                        onActivated: function (index) { root.selectObjectAtIndex(index) }
                    }
                    Button {
                        text: "更新独立参数"
                        onClicked: root.updateSelectedObjectParams()
                    }
                }
                Repeater {
                    visible: !!root.selectedObject()
                    model: root.configurableMembersFor(root.selectedObject())
                    delegate: RowLayout {
                        required property var modelData
                        Layout.fillWidth: true
                        Text {
                            Layout.preferredWidth: 155
                            text: {
                                const obj = root.selectedObject()
                                const pv = obj && obj.parameterValues ? obj.parameterValues[modelData.id] : undefined
                                return modelData.name + " · 当前 "
                                    + (pv === undefined ? "继承默认" : String(pv))
                            }
                            color: root.mutedColor; font.pixelSize: 11
                        }
                        TextField {
                            Layout.fillWidth: true
                            placeholderText: "新覆盖值（留空不改）"
                            onTextEdited: {
                                const next = Object.assign({}, root.parameterInputs)
                                next[modelData.id] = text
                                root.parameterInputs = next
                            }
                        }
                    }
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            // 按实际内容伸展（成员连接行可能有多条），不再用固定上限裁切操作按钮。
            Layout.preferredHeight: appCol.implicitHeight + 18
            color: root.panelAltColor
            border.color: root.borderColor
            ColumnLayout {
                id: appCol
                anchors { left: parent.left; right: parent.right; top: parent.top; margins: 10 }
                spacing: 6
                Text {
                    text: "工业应用 · 对象角色分配"
                    color: root.inkColor; font.bold: true; font.pixelSize: 14
                }
                Text {
                    Layout.fillWidth: true
                    text: "以当前工业对象建立监控应用，随后将其他同类型设备分配到监控角色。不复制设备成员，不改现场点位，也不表示已投运。"
                    color: root.mutedColor; wrapMode: Text.WordWrap; font.pixelSize: 11
                }
                RowLayout {
                    Layout.fillWidth: true
                    ComboBox {
                        Layout.preferredWidth: 150
                        model: root.industrialObjects.map(function(o) { return o.name })
                        enabled: root.industrialObjects.length > 0
                        currentIndex: root.selectedObjectIndex
                        onActivated: function(index) { root.selectObjectAtIndex(index) }
                    }
                    TextField {
                        Layout.fillWidth: true
                        placeholderText: "监控应用名称"
                        text: root.newApplicationName
                        onTextEdited: root.newApplicationName = text
                    }
                    SpinBox {
                        from: 1; to: 64
                        value: root.applicationCapacity
                        onValueModified: root.applicationCapacity = value
                        ToolTip.visible: hovered
                        ToolTip.text: "应用监控角色最多可分配的设备数量"
                    }
                    Button {
                        text: "建立监控应用"
                        enabled: root.industrialObjects.length > 0
                        onClicked: root.createMonitoringApplication()
                    }
                }
                RowLayout {
                    Layout.fillWidth: true
                    ComboBox {
                        Layout.fillWidth: true
                        model: root.applications.map(function(a) {
                            return a.name + " · " + (a.roleAssignments || []).length + " 台对象"
                        })
                        enabled: root.applications.length > 0
                        currentIndex: root.selectedApplicationIndex
                        onActivated: function(index) { root.selectApplicationAtIndex(index) }
                    }
                    ComboBox {
                        Layout.preferredWidth: 130
                        model: root.availableRoles().map(function(r) { return r.name })
                        enabled: root.availableRoles().length > 0
                        currentIndex: {
                            const roles = root.availableRoles()
                            for (let i = 0; i < roles.length; ++i)
                                if (roles[i].id === root.selectedRoleId) return i
                            return -1
                        }
                        onActivated: function(index) {
                            const roles = root.availableRoles()
                            root.selectedRoleId = (index >= 0 && index < roles.length)
                                ? roles[index].id : ""
                        }
                    }
                    Button {
                        text: "将所选对象加入应用"
                        enabled: root.applications.length > 0 &&
                                 root.industrialObjects.length > 0
                        onClicked: root.assignSelectedObject()
                    }
                    Button {
                        text: "关联测量点位"
                        enabled: root.applications.length > 0 &&
                                 root.industrialObjects.length > 0
                        onClicked: root.openMeasurementDialog()
                    }
                }
                Text {
                    Layout.fillWidth: true
                    text: {
                        const total = root.memberPresentationRefs.length
                        return root.measurementConnections.length + " 条成员—点位设计连接 · 采集未解析 · "
                            + (total > 0 ? (total + " 条画面设计期成员引用（非实时值）") : "画面尚无设计期成员引用")
                    }
                    color: root.mutedColor; font.pixelSize: 11
                }
                // 两台泵各自的成员连接与数据来源：按稳定 connectionId 查看/修改/删除。
                Repeater {
                    model: root.connectionRows()
                    delegate: Rectangle {
                        required property var modelData
                        Layout.fillWidth: true
                        Layout.preferredHeight: 58
                        radius: 6
                        color: root.panelAltColor
                        border.width: 1; border.color: root.borderColor
                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 10; anchors.rightMargin: 8
                            anchors.topMargin: 6; anchors.bottomMargin: 6
                            spacing: 8
                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 2
                                Text {
                                    Layout.fillWidth: true
                                    text: modelData.objectName + " · " + modelData.memberName
                                        + "  ← 点位「" + modelData.pointName + "」"
                                    color: root.inkColor; font.pixelSize: 12
                                    font.weight: Font.Medium
                                    elide: Text.ElideRight
                                }
                                Text {
                                    Layout.fillWidth: true
                                    text: "设计期采集：" + (modelData.dataSourceLabel || "未配置")
                                        + (modelData.tagPath ? ("  /  路径 " + modelData.tagPath) : "")
                                        + "  ·  " + modelData.resolution + "  ·  非运行映射"
                                    color: root.mutedColor; font.pixelSize: 10
                                    elide: Text.ElideRight
                                }
                            }
                            Button {
                                objectName: "editConnectionButton"
                                text: "配置MQTT来源"
                                font.pixelSize: 10
                                onClicked: root.openConnectionEdit(modelData)
                            }
                            Button {
                                objectName: "removeConnectionButton"
                                text: "删除连接"
                                font.pixelSize: 10
                                onClicked: root.openConnectionRemove(modelData)
                            }
                        }
                    }
                }
                Text {
                    Layout.fillWidth: true
                    visible: root.applicationStatus.length > 0
                    text: root.applicationStatus
                    color: root.mutedColor; wrapMode: Text.WordWrap; font.pixelSize: 11
                }
            }
        }

        // #1177 版本化模板：where-used / 变更影响摘要——按本工程用户类型分组，展示实例数与待升级数。
        ListView {
            Layout.fillWidth: true; Layout.preferredHeight: Math.min(132, 44 * Math.max(1, root.typeSummary.length) + 12)
            Layout.leftMargin: 12; Layout.rightMargin: 12
            model: root.typeSummary
            spacing: 4
            clip: true
            visible: root.typeSummary.length > 0
            delegate: Rectangle {
                required property var modelData
                width: ListView.view.width
                implicitHeight: 40
                radius: 6
                // #1177 GUI 打磨：选中类型（modelBrowser/modelDefinition）实时高亮其 where-used 分组（accent 边框 + 浅底）。
                color: (modelData.id === root.highlightedType) ? HyTokens.selectionBackground : root.panelAltColor
                border.width: 1; border.color: (modelData.id === root.highlightedType) ? root.accentColor : root.borderColor
                // #1177 版本化模板：依赖图视觉提示——左侧连接条，漂移/选中高亮 accent。
                Rectangle {
                    anchors { left: parent.left; top: parent.top; bottom: parent.bottom }
                    width: 4; radius: 2
                    color: (modelData.id === root.highlightedType || modelData.drifted > 0) ? root.accentColor : root.borderColor
                }
                RowLayout {
                    anchors.fill: parent; anchors.leftMargin: 12; anchors.rightMargin: 8
                    Text { text: (modelData.name || modelData.id); color: root.inkColor; font.bold: true; font.family: HyTokens.fontFamily; font.pixelSize: 12 }
                    Text { text: "v" + modelData.version; color: root.mutedColor; font.family: HyTokens.fontFamily; font.pixelSize: 10 }
                    Item { Layout.fillWidth: true }
                    Text {
                        text: modelData.count + " 实例" + (modelData.drifted > 0 ? " · " + modelData.drifted + " 待升级" : " · 已同步")
                        color: modelData.drifted > 0 ? root.accentColor : root.successColor
                        font.family: HyTokens.fontFamily; font.pixelSize: 10
                    }
                    Button {
                        visible: modelData.count > 0
                        text: "定位同类实例"
                        font.family: HyTokens.fontFamily; font.pixelSize: 10
                        onClicked: {
                            for (let i = 0; i < root.instances.length; ++i) {
                                const w = root.instances[i]
                                if ((w.componentType || w.assetId || "") === modelData.id) {
                                    root.goToWidget(w)
                                    break
                                }
                            }
                        }
                    }
                }
            }
        }

        // #1177 GUI 打磨：无类型实例分布时的摘要空态引导（与下方实例空态呼应）。
        RowLayout {
            Layout.fillWidth: true; Layout.leftMargin: 14; Layout.rightMargin: 14; Layout.preferredHeight: 36
            visible: root.typeSummary.length === 0
            Text { text: "暂无类型实例分布——在 canvas 落位用户类型实例后，将在此按类型汇总实例数与待升级数。"; color: root.mutedColor; font.family: HyTokens.fontFamily; font.pixelSize: 10; wrapMode: Text.Wrap }
        }

        ListView {
            Layout.fillWidth: true; Layout.fillHeight: true
            Layout.margins: 12
            model: root.instances
            spacing: 6
            clip: true
            visible: root.instances.length > 0
            delegate: Rectangle {
                required property var modelData
                width: ListView.view.width
                implicitHeight: 48
                radius: 8
                color: root.panelAltColor
                border.width: 1; border.color: (root.isDrifted(modelData) ? root.accentColor : (modelData.fromAssetCatalog ? root.successColor : root.borderColor))
                // 点击区在 delegate 根部，避免 Column 内 anchors.fill 的无效布局警告。
                MouseArea {
                    anchors.fill: parent
                    onClicked: root.goToWidget(modelData)
                }
                RowLayout {
                    anchors.fill: parent; anchors.leftMargin: 12; anchors.rightMargin: 10
                    z: 1
                    Column {
                        Layout.fillWidth: true
                        Text { text: (modelData.label || modelData.id || "") + " · " + (modelData._pageTitle || modelData._pageId || "未知画面"); color: root.inkColor; font.bold: true; font.family: HyTokens.fontFamily; font.pixelSize: 12 }
                        Text {
                            text: (modelData.inherit === false)
                                ? ("已冻结 · 钉定 v" + (modelData.sourceVersion || "?"))
                                : ("继承类型：" + (root.typeNames[modelData.componentType || modelData.assetId || ""] || (modelData.componentType || modelData.assetId || modelData.type || "—"))
                                    + "（v" + (modelData.sourceVersion || "?") + (root.isDrifted(modelData) ? " → 类型 v" + root.currentVersionOf(modelData) + " 待升级" : "）"))
                            color: root.mutedColor; font.family: HyTokens.fontFamily; font.pixelSize: 10
                        }
                    }
                    // #1177 GUI 打磨：冻结态可视化——该实例在画布被「冻结」，重载保留钉定快照。
                    Rectangle {
                        visible: (modelData.inherit === false)
                        Layout.preferredWidth: 42; Layout.preferredHeight: 20; radius: 10
                        color: "transparent"; border.width: 1; border.color: root.accentColor
                        Label { anchors.centerIn: parent; text: "冻结"; color: root.accentColor; font.family: HyTokens.fontFamily; font.pixelSize: 10 }
                    }
                    Button {
                        visible: root.isDrifted(modelData)
                        text: "升级"
                        font.family: HyTokens.fontFamily; font.pixelSize: 10
                        onClicked: {
                            if (!root.shellRoot) return
                            root.shellRoot.pendingUpgradeWidgetId = modelData.id
                            root.shellRoot.navigateTo("model.instance.locate", {
                                screenId: modelData._pageId || "",
                                widgetId: modelData.id || ""
                            })
                        }
                    }
                    Button {
                        text: "定位"
                        font.family: HyTokens.fontFamily; font.pixelSize: 10
                        onClicked: root.goToWidget(modelData)
                    }
                    Text {
                        text: "↳ 含 " + ((modelData.bindingModels || []).length) + " 条绑定（当前工程按图元内联，尚非实例继承）"
                        color: root.isDrifted(modelData) ? root.accentColor : root.successColor
                        font.family: HyTokens.fontFamily; font.pixelSize: 10
                    }
                }
            }
        }
        // #1177 GUI 打磨：无实例时的空态引导（与 canvas 画布空态呼应）。
        Item {
            Layout.fillWidth: true; Layout.fillHeight: true
            visible: root.instances.length === 0
            ColumnLayout {
                anchors.centerIn: parent
                spacing: 10
                Text { text: "画布暂无实例"; color: root.inkColor; font.bold: true; font.pixelSize: 15; font.family: HyTokens.fontFamily; Layout.alignment: Qt.AlignHCenter }
                Text { text: "在 canvas 放置组件或从 modelDefinition 实例化后，将在此显示「模型实例与影响」分析（继承 / 冻结 / 待升级）。"; color: root.mutedColor; font.family: HyTokens.fontFamily; font.pixelSize: 11; Layout.alignment: Qt.AlignHCenter; Layout.maximumWidth: 420; wrapMode: Text.WordWrap; horizontalAlignment: Text.AlignHCenter }
            }
        }
    }
    Dialog {
        id: measurementDialog
        parent: Overlay.overlay
        x: parent ? (parent.width - width) / 2 : 0
        y: parent ? (parent.height - height) / 2 : 0
        width: 510
        modal: true
        title: "关联工业对象测量成员"
        standardButtons: Dialog.Cancel
        ColumnLayout {
            width: parent.width
            spacing: 9
            Text {
                Layout.fillWidth: true
                text: "为选中的工程对象测量成员新增独立点位。此操作只建立工程设计连接，不能证明采集已连接、已观测或实时有效。"
                wrapMode: Text.WordWrap
                color: root.inkColor
            }
            ComboBox {
                Layout.fillWidth: true
                model: root.selectedMeasurementMembers.map(function(m) {
                    return m.name + (m.unit ? "（" + m.unit + "）" : "")
                })
                currentIndex: {
                    for (let i = 0; i < root.selectedMeasurementMembers.length; ++i)
                        if (root.selectedMeasurementMembers[i].id === root.selectedMeasurementMemberId)
                            return i
                    return -1
                }
                onActivated: function(index) {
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
                Layout.fillWidth: true
                text: root.measurementStatus
                visible: root.measurementStatus.length > 0
                color: root.accentColor
                wrapMode: Text.WordWrap
            }
            Button {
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
        width: 460
        modal: true
        title: "配置 MQTT 数据来源"
        standardButtons: Dialog.Cancel
        ColumnLayout {
            width: parent.width
            spacing: 9
            Text {
                Layout.fillWidth: true
                text: "点位名与数据来源分别配置。此处选择已启用的 MQTT 数据源，并填写真实点位路径"
                    + "（wire: huayan/v1/tags/<点位路径>）。配置有效不等于已连接或已取得现场数据；"
                    + "不影响其它泵的来源与已有绑定。"
                wrapMode: Text.WordWrap; color: root.inkColor
            }
            Text {
                Layout.fillWidth: true
                text: "工程点位：" + (root.connectionEditContext.pointName || "")
                color: root.mutedColor; font.pixelSize: 11
            }
            ComboBox {
                objectName: "connectionSourceCombo"
                Layout.fillWidth: true
                model: root.mqttSources()
                textRole: "label"
                valueRole: "id"
                currentIndex: {
                    for (let i = 0; i < model.length; ++i)
                        if (model[i].id === root.editingSourceId) return i
                    return -1
                }
                onActivated: function(index) {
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
                enabled: root.editingSourceId.length > 0 && root.editingTagPath.trim().length > 0
                onClicked: root.commitConnectionEdit()
            }
        }
    }

    Dialog {
        id: connectionRemoveDialog
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: 460
        modal: true
        title: "删除成员连接"
        standardButtons: Dialog.Cancel
        ColumnLayout {
            width: parent.width
            spacing: 9
            Text {
                Layout.fillWidth: true
                text: "删除「" + (root.connectionRemoveContext.label || "") + "」的这条设计期连接？"
                    + " 共享点位和已有正式绑定会按引用保留，不受影响。"
                wrapMode: Text.WordWrap; color: root.inkColor
            }
            Button {
                objectName: "commitConnectionRemoveButton"
                text: "确认删除连接"
                onClicked: root.commitConnectionRemove()
            }
        }
    }

}

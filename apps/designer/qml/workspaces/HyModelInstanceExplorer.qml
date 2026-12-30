pragma ComponentBehavior: Bound

// 领域组件：模型实例与影响分析。
// 展示当前工程全部画面上的图元实例继承自哪个可复用类型、包含多少绑定；
// 类型定义变更后的影响由工程权威投影统计，实例定位经领域导航意图回到所属画面。
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Huayan.DesignSystem 1.0
import "../app/DesignerCatalogs.js" as Catalogs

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
    // 业务模式：industrial=模型工作区（对象/应用实例）；screen=画面工作区（画布图元实例/升级）。
    property string domain: "industrial"
    readonly property bool screenMode: domain === "screen"
    // 专业工作面：对象实例与应用角色分开呈现，创建草稿与已选对象编辑互斥。
    property string modelSection: "objects"
    property bool creationExpanded: false
    property bool showAdvancedObjectIdentity: false
    // S3 复用配置：显式命名与确认，取消不改变权威；目标候选来自真实角色分配。
    property bool reuseExpanded: false
    property string reuseName: ""
    property var reuseCandidates: []
    property int reuseTargetIndex: 0
    property var reusePages: []
    property int reusePageIndex: -1
    property var reuseParameterInputs: ({})
    property var reusePointNameInputs: ({})
    property var reusePointConnections: []
    property int reuseSourceRevision: -1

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
    // 只按唯一稳定身份定位；重排、缺失或重复 ID 均不回退到另一行。
    function objectIndexForId(id) {
        if (!id) return -1
        let found = -1
        for (let i = 0; i < root.industrialObjects.length; ++i) {
            if (root.industrialObjects[i].id !== id) continue
            if (found >= 0) return -1
            found = i
        }
        return found
    }
    function selectedObject() {
        const index = root.objectIndexForId(root.selectedObjectId)
        return index >= 0 ? root.industrialObjects[index] : null
    }
    function objectOptionLabel(object) {
        if (!object) return ""
        const type = object.typeRef || {}
        return String(object.name || object.id || "未命名对象") + " · v" + String(type.version || "?")
    }
    function objectPickerText() {
        const object = root.selectedObject()
        if (object) return root.objectOptionLabel(object)
        return root.industrialObjects.length > 0
            ? "选择对象实例（" + root.industrialObjects.length + " 个）" : "尚无对象实例"
    }
    property bool keepSectionOnObjectSelection: false
    // Controls may internally select index 0 while their model is replaced.
    // Preserve the Controller-facing stable identity; synchronize the visual
    // index after population, never treating that automatic index as user intent.
    component ObjectInstancePicker: ComboBox {
        id: picker
        property bool keepCurrentSection: false
        model: root.industrialObjects.map(function (o) { return root.objectOptionLabel(o) })
        enabled: root.industrialObjects.length > 0
        currentIndex: -1
        displayText: root.objectPickerText()
        Accessible.name: "选择要编辑的对象实例"
        onActivated: function(index) {
            if (!root.selectObjectAtIndex(index, keepCurrentSection)) currentIndex = root.selectedObjectIndex
        }
        onCountChanged: indexSync.restart()
        Component.onCompleted: indexSync.restart()
        Timer {
            id: indexSync
            interval: 0
            onTriggered: picker.currentIndex = root.selectedObjectIndex
        }
        Connections {
            target: root
            function onSelectedObjectIndexChanged() {
                picker.currentIndex = root.selectedObjectIndex
            }
        }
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
    // 用户显式选择主编辑目标时，与 Shell 对象会话使用同一个稳定身份；
    // 不从 reload/selection changed 反向导航，避免恢复会话时形成循环。
    function activateInstanceSession(kind, item) {
        const shell = root.shellRoot
        const pid = shell ? String((shell.currentProject || {}).projectId || "") : ""
        if (!item || !item.id || !pid || pid !== root.parameterProjectId
                || !shell.projectReady || typeof shell.activateObjectTab !== "function") return false
        const ok = shell.activateObjectTab(kind, String(item.id), "modelInstances",
                                           String(item.name || item.id), "")
        if (!ok && typeof shell.showStatus === "function") shell.showStatus("无法打开当前实例，请重新选择")
        return ok
    }
    function selectObjectAtIndex(index, keepSection) {
        const o = root.industrialObjects[index]
        if (!o || root.objectIndexForId(o.id) !== index) return false
        root.persistParameterDraft()
        // 应用角色中的对象只是子选择；主编辑会话仍属于该应用。
        if (keepSection !== true && !root.activateInstanceSession("industrialObject", o)) return false
        root.keepSectionOnObjectSelection = keepSection === true
        root.selectedObjectId = o.id
        root.selectedObjectIndex = index
        if (keepSection !== true) {
            root.modelSection = "objects"
            root.creationExpanded = false
        }
        root.keepSectionOnObjectSelection = false
        root.selectedRoleId = ""
        return true
    }
    function selectApplicationAtIndex(index) {
        const a = root.applications[index]
        if (!a || !a.id || root.applications.filter(function(row) { return row.id === a.id }).length !== 1
                || !root.activateInstanceSession("industrialApp", a)) return false
        root.selectedApplicationId = a.id
        root.selectedApplicationIndex = index
        root.modelSection = "applications"
        root.creationExpanded = false
        root.selectedRoleId = ""
        return true
    }
    // 分区切换是集合导航，不是假装仍编辑此前对象的页签。
    function openInstanceCollection(section) {
        const shell = root.shellRoot
        if (!shell || typeof shell.activatePageWithSession !== "function"
                || !shell.activatePageWithSession("modelInstances", "collection")) return false
        root.persistParameterDraft()
        root.requestedSection = ""
        root.selectedObjectId = ""
        root.selectedObjectIndex = -1
        root.selectedApplicationId = ""
        root.selectedApplicationIndex = -1
        root.selectedRoleId = ""
        root.modelSection = section
        root.creationExpanded = false
        root.syncInspector()
        return true
    }
    function switchModelSection(section) {
        if (section === root.modelSection) return true
        if (!root.canBeginModelCreation()) return false
        return root.openInstanceCollection(section)
    }
    function selectTypeAtIndex(index) {
        const t = root.industrialObjectTypes[index]
        root.selectedIndustrialTypeId = t ? t.id : ""
        root.selectedIndustrialTypeVersion = t ? t.version : ""
        root.selectedIndustrialTypeIndex = index
        root.newParameterInputs = ({})
    }
    // 刷新后按 id 回选 index；未匹配则清除失效身份与 index，明确"无选择"而非误选。
    function resyncIndicesFromIds() {
        let appFound = false, typeFound = false
        const objectIndex = root.objectIndexForId(root.selectedObjectId)
        root.selectedObjectIndex = objectIndex
        if (objectIndex < 0) root.selectedObjectId = ""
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
    // 创建/配置/删除命令已迁移到数据工作区的 HyMemberConnectionEditor；本页只摘要与定位。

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
    // 保留原无参工程事实查询接口（含 QMetaObject 调用者），不用于未选中实例的界面。
    function connectionRows() { return root.scopedConnectionRows("", "") }
    // 成员数据来源行：全部事实按稳定 id 从当前工程权威解析，不另建副本。
    function scopedConnectionRows(objectId, applicationId) {
        const rows = []
        const controls = projectDocumentController
            ? projectDocumentController.editingDocument || {} : {}
        const project = controls.project || {}
        const tags = project.tags || []
        const sources = {}
        for (const s of (project.dataSources || [])) sources[s.id || ""] = s.label || s.id || ""
        for (const c of (root.measurementConnections || [])) {
            const oid = ((c.target || {}).objectInstanceId) || ""
            if (objectId && oid !== objectId) continue
            if (applicationId && String(c.applicationInstanceId || "") !== applicationId) continue
            const mid = ((c.target || {}).memberId) || ""
            const src = c.source || {}
            const pid = src.pointId || ""
            let objectName = oid, memberName = mid, pointName = pid, pointUnit = "", pointResolved = false
            for (const o of root.industrialObjects)
                if (o.id === oid) { objectName = o.name || oid; break }
            const tr = (root.industrialObjects.find(function (o) { return o.id === oid }) || {}).typeRef || {}
            for (const t of root.industrialObjectTypes)
                if (t.id === tr.id && t.version === tr.version)
                    for (const m of (t.members || []))
                        if (m.id === mid) { memberName = m.name || mid; break }
            for (const t of tags)
                if (t.id === pid) { pointName = t.name || pid; pointUnit = String(t.unit || ""); pointResolved = true; break }
            rows.push({
                id: c.id || "", objectName: objectName, memberName: memberName,
                pointName: pointName, pointId: pid, pointUnit: pointUnit, pointResolved: pointResolved,
                objectId: oid, applicationId: c.applicationInstanceId || "", memberId: mid,
                dataSourceId: src.dataSourceId || "",
                dataSourceLabel: src.dataSourceId ? (sources[src.dataSourceId] || src.dataSourceId) : "",
                sourceResolved: !!src.dataSourceId && Object.prototype.hasOwnProperty.call(sources, src.dataSourceId),
                tagPath: src.tagPath || "",
                protocol: src.protocol || "",
                resolution: c.resolution || "Unresolved"
            })
        }
        return rows
    }
    // Display only the canonical type/member and actual design connection. No
    // observed value is inferred from a point declaration or endpoint.
    function memberTypeLabel(member, pointUnit) {
        if (!member) return "类型未解析"
        const names = { boolean: "布尔", bool: "布尔", number: "数值", double: "数值",
                        integer: "整数", int64: "整数", string: "文本", enum: "枚举" }
        return (names[member.valueType] || String(member.valueType || "未定义"))
            + (member.unit ? " · " + String(member.unit) : "")
            + (pointUnit && pointUnit !== String(member.unit || "") ? " · 点位 " + pointUnit : "")
    }
    function connectionStateLabel(row) {
        if (!row.id) return "未建立连接"
        if (row.resolution === "Unresolved") return "未解析（设计期）"
        return "状态待核（设计期）"
    }
    function selectedMeasurementRows() {
        const obj = root.selectedObject()
        if (!obj) return []
        const type = root.objectTypeFor(obj)
        const connections = root.selectedObjectConnectionRows()
        const rows = []
        const members = type ? (type.members || []) : []
        for (const member of members) {
            if (member.category !== "measurement") continue
            const related = connections.filter(function (row) { return row.memberId === member.id })
            if (!related.length) {
                rows.push({ id: "", memberId: member.id, memberName: member.name || "未命名成员",
                            typeLabel: root.memberTypeLabel(member), pointName: "",
                            dataSourceLabel: "", applicationName: "", resolution: "" })
            }
            for (const row of related) {
                const app = root.applications.find(function (a) { return a.id === row.applicationId })
                rows.push(Object.assign({}, row, { typeLabel: root.memberTypeLabel(member, row.pointUnit),
                    applicationName: app ? String(app.name || "未命名应用") : "应用未解析" }))
            }
        }
        // Preserve unresolved or orphaned existing connections; never hide
        // an authority row just because its type/version no longer resolves.
        for (const row of connections) {
            if (rows.some(function (r) { return r.id === row.id })) continue
            const member = members.find(function (m) { return m.id === row.memberId })
            const app = root.applications.find(function (a) { return a.id === row.applicationId })
            rows.push(Object.assign({}, row, { typeLabel: root.memberTypeLabel(member, row.pointUnit),
                memberName: member ? String(member.name || "未命名成员") : "成员未解析",
                applicationName: app ? String(app.name || "未命名应用") : "应用未解析" }))
        }
        return rows
    }
    component WorkbenchLabel: Text {
        font.family: HyTokens.fontFamily
        font.pixelSize: HyTokens.fontSizeBody
        color: root.inkColor
        elide: Text.ElideRight
    }
    component TableLabel: WorkbenchLabel {
        color: root.mutedColor
        font.pixelSize: HyTokens.fontSizeControl
    }
    function selectedObjectConnectionRows() {
        const obj = root.selectedObject()
        return obj ? root.scopedConnectionRows(obj.id, "") : []
    }
    function selectedApplicationConnectionRows() {
        const app = root.selectedApplication()
        return app ? root.scopedConnectionRows("", app.id) : []
    }
    function connectionSummary(rows) {
        const unresolved = rows.filter(function (r) { return r.resolution === "Unresolved" }).length
        return rows.length + " 条设计期采集连接 · " + unresolved + " 条未解析（非现场值）"
    }
    function applicationsForObject(objectId) {
        if (!objectId) return []
        return root.applications.filter(function (app) {
            return (app.roleAssignments || []).some(function (role) {
                return String(role.objectInstanceId || "") === objectId
            })
        })
    }
    property int selectedObjectIndex: -1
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
    // Resource-tree creation opens the existing form, not a new write path.
    function canBeginModelCreation() {
        return !root.screenMode && !root.reuseExpanded && !applicationInstanceDialog.visible
    }
    function beginModelCreation(section) {
        if (!root.canBeginModelCreation() || !root.shellRoot || !root.shellRoot.projectReady
                || !projectDocumentController || !projectDocumentController.hasEditingSession) return false
        if (section === "objectInstance") {
            root.modelSection = "objects"
            root.creationExpanded = true
            newObjectNameField.forceActiveFocus()
            return true
        }
        if (section === "applicationInstance") {
            // Preserve an unfinished object-creation draft rather than discard it.
            if (String(root.newObjectName || "").trim().length > 0) {
                root.modelSection = "objects"
                root.creationExpanded = true
                root.shellRoot.showStatus("请先完成或取消当前对象创建配置")
                return false
            }
            root.modelSection = "applications"
            root.openApplicationInstanceDialog()
            return true
        }
        return false
    }
    // 通用应用实例：从明确选择的定义版本实例化，不隐式建立新的定义。
    function openApplicationInstanceDialog() {
        if (!root.shellRoot || !root.shellRoot.projectReady || !projectDocumentController
                || !projectDocumentController.hasEditingSession) return
        root.reloadApplications()
        if (root.applicationDefinitions.length === 0) {
            root.applicationStatus = "请先创建应用定义"
            return
        }
        applicationInstanceDialog.projectId = String(root.shellRoot.currentProject.projectId || "")
        applicationInstanceDialog.revision = projectDocumentController.editingRevision
        applicationInstanceDialog.choices = root.applicationDefinitions.slice()
        applicationInstanceDialog.definitionId = ""
        applicationInstanceDialog.definitionVersion = ""
        applicationInstanceDialog.feedback = ""
        applicationDefinitionPicker.currentIndex = -1
        applicationInstanceName.text = ""
        applicationInstanceDialog.open()
    }
    function submitApplicationInstance() {
        const d = applicationInstanceDialog
        if (!root.shellRoot || !root.shellRoot.projectReady || !projectDocumentController
                || !projectDocumentController.hasEditingSession
                || !d.projectId || String(root.shellRoot.currentProject.projectId || "") !== d.projectId
                || projectDocumentController.editingRevision !== d.revision) {
            d.feedback = "工程或编辑状态已变化，请重新打开窗口。"
            return
        }
        const name = applicationInstanceName.text.trim()
        if (!d.definitionId || !d.definitionVersion || !name) {
            d.feedback = "请选择应用定义及版本，并填写实例名称。"
            return
        }
        const created = projectDocumentController.instantiateEditingApplicationDraft(
            d.definitionId, d.definitionVersion, name, d.revision)
        if (!created || !created.id) {
            d.feedback = "创建失败：" + (projectDocumentController.lastError || "请检查输入")
            return
        }
        root.shellRoot.projectDirty = true
        root.reloadApplications()
        const createdIndex = root.applications.findIndex(function(row) { return row.id === created.id })
        root.selectApplicationAtIndex(createdIndex)
        root.applicationStatus = "已创建 " + created.name + "，请选择对象及角色完成分配。"
        d.close()
    }
    Dialog {
        id: applicationInstanceDialog
        title: "新建应用实例"
        modal: true
        anchors.centerIn: parent
        width: Math.min(480, Math.max(240, root.width - 32))
        closePolicy: Popup.CloseOnEscape
        property string projectId: ""
        property int revision: -1
        property var choices: []
        property string definitionId: ""
        property string definitionVersion: ""
        property string feedback: ""
        contentItem: ColumnLayout {
            spacing: 8
            Label { text: "应用定义及版本" }
            ComboBox {
                id: applicationDefinitionPicker
                objectName: "applicationDefinitionPicker"
                Layout.fillWidth: true
                model: applicationInstanceDialog.choices.map(function(d) {
                    return String(d.name || d.id) + " · " + String(d.version || "")
                })
                currentIndex: -1
                displayText: currentIndex < 0 ? "请选择应用定义" : currentText
                onActivated: function(index) {
                    const d = applicationInstanceDialog.choices[index]
                    applicationInstanceDialog.definitionId = d ? String(d.id || "") : ""
                    applicationInstanceDialog.definitionVersion = d ? String(d.version || "") : ""
                    applicationInstanceDialog.feedback = ""
                }
            }
            Label { text: "实例名称" }
            TextField {
                id: applicationInstanceName
                objectName: "applicationInstanceName"
                Layout.fillWidth: true
                placeholderText: "例如：生产单元监控"
                onAccepted: root.submitApplicationInstance()
            }
            Label {
                Layout.fillWidth: true
                text: applicationInstanceDialog.feedback
                visible: text.length > 0
                color: root.mutedColor
                wrapMode: Text.WordWrap
            }
            RowLayout {
                Layout.fillWidth: true
                Item { Layout.fillWidth: true }
                Button { text: "取消"; onClicked: applicationInstanceDialog.close() }
                Button {
                    objectName: "createApplicationInstanceButton"
                    text: "创建"
                    enabled: applicationInstanceDialog.definitionId.length > 0
                        && applicationInstanceDialog.definitionVersion.length > 0
                        && applicationInstanceName.text.trim().length > 0
                    onClicked: root.submitApplicationInstance()
                }
            }
        }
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
        root.reloadApplications()
        const appIndex = root.applications.findIndex(function(row) { return row.id === app.id })
        root.selectApplicationAtIndex(appIndex)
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
    property var newParameterInputs: ({})
    // Creation and update drafts must not leak values into another instance.
    onSelectedIndustrialTypeIdChanged: {
        root.newParameterInputs = ({})
        root.syncInspector()
    }
    onSelectedIndustrialTypeVersionChanged: root.newParameterInputs = ({})
    property string parameterProjectId: ""
    Connections {
        target: root.shellRoot
        enabled: !!root.shellRoot
        function onCurrentProjectChanged() {
            const pid = String((root.shellRoot.currentProject || {}).projectId || "")
            if (pid === root.parameterProjectId) return
            root.parameterProjectId = pid
            root.selectedObjectId = ""
            root.selectedObjectIndex = -1
            root.selectedApplicationId = ""
            root.selectedApplicationIndex = -1
            root.selectedIndustrialTypeId = ""
            root.selectedIndustrialTypeVersion = ""
            root.selectedIndustrialTypeIndex = -1
            root.selectedRoleId = ""
            root.parameterInputs = ({})
            root.newParameterInputs = ({})
            root.newObjectName = ""
            root.newApplicationName = ""
            root.creationExpanded = false
            root.resetReuseState("")
            root.applicationStatus = ""
            root.requestedSection = ""
            root.industrialObjects = []
            root.industrialObjectTypes = []
            root.applications = []
            root.applicationDefinitions = []
            root.measurementConnections = []
            root.memberPresentationRefs = []
            root.syncInspector()
            // Read the current authority now; editingDocumentChanged also
            // refreshes if an entry path establishes its document later.
            // Never schedule reload against a page that project navigation destroys.
            root.reload()
        }
    }
    function typedOverrides(members, inputs) {
        const values = {}
        for (const member of members) {
            const entered = inputs[member.id]
            if (entered === undefined) continue
            const raw = String(entered)
            const trimmed = raw.trim()
            if (trimmed === "") continue
            if (member.valueType === "string") {
                values[member.id] = raw
            } else if (member.valueType === "boolean") {
                if (entered === true || trimmed.toLowerCase() === "true" || trimmed === "是")
                    values[member.id] = true
                else if (entered === false || trimmed.toLowerCase() === "false" || trimmed === "否")
                    values[member.id] = false
                else return {error:"参数「" + member.name + "」请选择是或否"}
            } else if (member.valueType === "number" || member.valueType === "integer") {
                const value = Number(trimmed)
                if (!isFinite(value) || (member.valueType === "integer" && Math.floor(value) !== value))
                    return {error:"参数「" + member.name + "」需要有效" + (member.valueType === "integer" ? "整数" : "数值")}
                values[member.id] = value
            } else return {error:"参数「" + member.name + "」的数据类型不受当前编辑器支持"}
        }
        return {values:values}
    }
    function parameterHint(member, creating) {
        if (member.valueType === "boolean") return creating ? "选择是/否；不选则继承" : "选择是/否；不选则不改"
        return (member.valueType === "integer" ? "整数" : member.valueType === "number" ? "数值" : "文本")
            + (creating ? "（留空继承）" : "（留空不改）")
    }
    function setParameterInput(memberId, value, creating) {
        if (!creating && (!root.selectedObject()
                || !root.configurableMembersFor(root.selectedObject()).some(function (m) {
                    return m.id === memberId
                }))) return
        const next = Object.assign({}, creating ? root.newParameterInputs : root.parameterInputs)
        if (value === undefined || value === "") delete next[memberId]
        else next[memberId] = value
        if (creating) root.newParameterInputs = next
        else {
            root.parameterInputs = next
            root.persistParameterDraft()
        }
    }
    // 未点「更新独立参数」前只保留页面临时草稿；由 Shell ViewModel 暂存，不写工程权威。
    function persistParameterDraft() {
        const pid = root.shellRoot ? String((root.shellRoot.currentProject || {}).projectId || "") : ""
        if (pid && pid === root.parameterProjectId && root.selectedObject()
                && typeof root.shellRoot.saveParameterInputDraft === "function")
            root.shellRoot.saveParameterInputDraft(root.selectedObjectId, root.parameterInputs)
    }
    function reuseSourceObject() {
        const sourceId = (root.reuseCandidates || [])[root.reuseTargetIndex]
            ? String(root.reuseCandidates[root.reuseTargetIndex].sourceId || "") : ""
        if (!sourceId) return null
        const objects = root.industrialObjects || []
        for (let i = 0; i < objects.length; ++i)
            if (String((objects[i] || {}).id || "") === sourceId) return objects[i]
        return null
    }
    function setReuseParameterInput(memberId, value) {
        const next = Object.assign({}, root.reuseParameterInputs)
        if (value === undefined || value === "") delete next[memberId]
        else next[memberId] = value
        root.reuseParameterInputs = next
    }
    function setReusePointName(connectionId, value) {
        const next = Object.assign({}, root.reusePointNameInputs)
        // 清空只清值不删键，否则输入行会随 Object.keys 消失，用户无法重新输入。
        next[connectionId] = String(value || "").trim()
        root.reusePointNameInputs = next
    }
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
        root.syncInspector()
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
        const parsed = root.typedOverrides(root.configurableMembers(), root.newParameterInputs)
        if (parsed.error) { root.industrialObjectStatus = parsed.error; return }
        const overrides = parsed.values
        const instance = projectDocumentController.instantiateEditingObjectDraft(
            type.id, type.version, root.newObjectName.trim(), overrides,
            projectDocumentController.editingRevision)
        if (!instance || !instance.id) {
            root.industrialObjectStatus = "实例创建失败：" + projectDocumentController.lastError
            return
        }
        root.shellRoot.projectDirty = true
        root.newObjectName = ""
        root.newParameterInputs = ({})
        root.reloadIndustrialObjects()
        root.selectObjectAtIndex(root.objectIndexForId(instance.id), false)
        root.industrialObjectStatus = "已创建对象实例草稿（保存工程后持久化）；现场点位与画面尚未关联。"
    }
    // S3 同型复用：从已选对象生成独立新实例/角色/点连接/画面引用，一次权威提交。
    function uniqueReuseName(base) {
        const names = (root.industrialObjects || []).map(function (o) { return String(o.name || "") })
        const stem = String(base || "对象") + " 复用"
        let candidate = stem
        let n = 2
        while (names.indexOf(candidate) >= 0) {
            candidate = stem + " " + n
            ++n
        }
        return candidate
    }
    function resolveRole(app, roleId) {
        const ref = (app || {}).definitionRef || {}
        if (!ref.id || !ref.version) return null
        let found = null
        for (let i = 0; i < (root.applicationDefinitions || []).length; ++i) {
            const def = root.applicationDefinitions[i] || {}
            if (String(def.id || "") !== String(ref.id || "")
                    || String(def.version || "") !== String(ref.version || "")) continue
            const roles = def.roles || []
            for (let j = 0; j < roles.length; ++j) {
                if (String((roles[j] || {}).id || "") !== String(roleId || "")) continue
                if (found) return null   // 歧义定义不可当有效候选
                found = roles[j]
            }
        }
        return found
    }
    function roleDisplay(app, roleId) {
        const role = root.resolveRole(app, roleId)
        return role ? String(role.name || roleId || "角色") : "角色定义不可解析"
    }
    function roleCapacityText(app, roleId) {
        const role = root.resolveRole(app, roleId)
        if (!role) return "不可解析"
        let used = 0
        for (let i = 0; i < (app.roleAssignments || []).length; ++i)
            if (String((app.roleAssignments[i] || {}).roleId || "") === String(roleId || "")) ++used
        const max = Number(role.max || 0)
        return max > 0 ? (used + "/" + max) : (used + "/不限")
    }
    function roleIsFull(app, roleId) {
        const role = root.resolveRole(app, roleId)
        if (!role) return true
        const max = Number(role.max || 0)
        if (!(max > 0)) return false
        let used = 0
        for (let i = 0; i < (app.roleAssignments || []).length; ++i)
            if (String((app.roleAssignments[i] || {}).roleId || "") === String(roleId || "")) ++used
        return used >= max
    }
    function memberDisplay(sourceObject, memberId) {
        const tr = (sourceObject || {}).typeRef || {}
        for (let i = 0; i < (root.industrialObjectTypes || []).length; ++i) {
            const t = root.industrialObjectTypes[i] || {}
            if (String(t.id || "") !== String(tr.id || "")
                    || String(t.version || "") !== String(tr.version || "")) continue
            for (let j = 0; j < (t.members || []).length; ++j) {
                const m = t.members[j] || {}
                if (String(m.id || "") !== String(memberId || "")) continue
                return {
                    name: String(m.name || memberId || "成员"),
                    valueType: String(m.valueType || "未知"),
                    unit: String(m.unit || "")
                }
            }
        }
        return { name: String(memberId || "成员"), valueType: "未知", unit: "" }
    }
    function reuseConnectionsFor(sourceObject, appId) {
        const ctrl = projectDocumentController
        const out = []
        if (!ctrl || typeof ctrl.editingMeasurementConnections !== "function") return out
        const connections = ctrl.editingMeasurementConnections() || []
        for (let i = 0; i < connections.length; ++i) {
            const c = connections[i] || {}
            const target = c.target || {}
            if (String(c.applicationInstanceId || "") !== String(appId || "")) continue
            if (String(target.objectInstanceId || "") !== String((sourceObject || {}).id || "")) continue
            const m = root.memberDisplay(sourceObject, target.memberId)
            out.push({
                connectionId: String(c.id || ""),
                memberId: String(target.memberId || ""),
                label: m.name + " · " + m.valueType + (m.unit ? " (" + m.unit + ")" : "")
            })
        }
        return out
    }
    function selectReuseTarget(index) {
        root.reuseTargetIndex = index
        const candidate = (root.reuseCandidates || [])[index]
        const source = root.reuseSourceObject()
        const rows = root.reuseConnectionsFor(source, candidate ? candidate.appId : "")
        const inputs = {}
        for (let i = 0; i < rows.length; ++i) {
            const key = String(rows[i].connectionId || "")
            inputs[key] = String(root.reusePointNameInputs[key] || "")
        }
        root.reusePointConnections = rows
        root.reusePointNameInputs = inputs
    }
    function resetReuseState(message) {
        root.reuseExpanded = false
        root.reuseCandidates = []
        root.reusePages = []
        root.reusePageIndex = -1
        root.reuseParameterInputs = ({})
        root.reusePointNameInputs = ({})
        root.reusePointConnections = []
        root.reuseSourceRevision = -1
        root.reuseName = ""
        root.industrialObjectStatus = message
    }
    function openReuseConfig() {
        const source = root.selectedObject()
        const ctrl = projectDocumentController
        const shell = root.shellRoot
        if (!source || !ctrl || !shell || !shell.projectReady) {
            root.industrialObjectStatus = "请先选择要复用的对象实例"
            return
        }
        const sourceId = String(source.id || "")
        const candidates = []
        const apps = root.applications || []
        for (let i = 0; i < apps.length; ++i) {
            const app = apps[i] || {}
            const assignments = app.roleAssignments || []
            for (let j = 0; j < assignments.length; ++j) {
                if (String(assignments[j].objectInstanceId || "") !== sourceId) continue
                candidates.push({
                    sourceId: sourceId, appId: String(app.id || ""),
                    roleId: String(assignments[j].roleId || ""),
                    label: String(app.name || app.id || "应用") + " · "
                        + root.roleDisplay(app, assignments[j].roleId)
                        + " (" + root.roleCapacityText(app, assignments[j].roleId) + ")"
                        + (root.roleIsFull(app, assignments[j].roleId) ? " 已满" : ""),
                    full: root.roleIsFull(app, assignments[j].roleId)
                })
            }
        }
        if (!candidates.length) {
            root.industrialObjectStatus = "所选对象尚未分配到应用角色，不能复用"
            return
        }
        const doc = ctrl.editingDocument || ({})
        const pages = (doc.project && doc.project.pages) ? doc.project.pages : []
        const pageOptions = []
        for (let i = 0; i < pages.length; ++i) {
            const items = pages[i].items || []
            for (let j = 0; j < items.length; ++j) {
                const item = items[j] || {}
                let related = String(item.objectRef || "") === sourceId
                if (!related) {
                    const refs = item.memberPresentationRefs || []
                    for (let k = 0; k < refs.length; ++k) {
                        if (String((refs[k] || {}).objectInstanceId || "") === sourceId) {
                            related = true
                            break
                        }
                    }
                }
                if (related) {
                    pageOptions.push({
                        mode: "withPresentation",
                        pageId: String(pages[i].id || ""),
                        title: String(pages[i].title || pages[i].id || "画面")
                    })
                    break
                }
            }
        }
        root.reusePages = [{ mode: "modelOnly", pageId: "", title: "仅复用模型与成员连接（不复制画面）" }].concat(pageOptions)
        root.reusePageIndex = -1
        // 复用参数默认继承源实例的可配置值，不拿新建类型草稿的输入。
        const inherited = {}
        const sourceValues = source.parameterValues || {}
        const configurable = root.configurableMembersFor(source)
        for (let i = 0; i < configurable.length; ++i) {
            const mid = String(configurable[i].id || "")
            if (mid.length > 0 && sourceValues[mid] !== undefined) inherited[mid] = sourceValues[mid]
        }
        root.reuseParameterInputs = inherited
        root.reuseSourceRevision = ctrl.editingRevision
        root.reuseCandidates = candidates
        root.reuseTargetIndex = 0
        root.selectReuseTarget(0)
        root.reuseName = root.uniqueReuseName(source.name)
        root.reuseExpanded = true
        root.creationExpanded = false
        root.industrialObjectStatus = "请确认名称与目标；确认后一次提交，取消不改变工程。"
    }
    function cancelReuse() {
        root.resetReuseState("已取消复用，工程未修改")
    }
    function reuseSelectionDecision(options, index) {
        if (!Number.isInteger(index) || index < 0 || index >= options.length) return null
        const choice = options[index]
        if (!choice) return null
        if (choice.mode === "modelOnly" && choice.pageId === "") return {pageId:""}
        if (choice.mode !== "withPresentation" || !choice.pageId) return null
        const matches = options.filter(x => x && x.mode === "withPresentation" && x.pageId === choice.pageId)
        return matches.length === 1 ? {pageId:choice.pageId} : null
    }
    function confirmReuse() {
        const candidate = (root.reuseCandidates || [])[root.reuseTargetIndex]
        const ctrl = projectDocumentController
        const shell = root.shellRoot
        const name = root.reuseName.trim()
        if (!root.reuseExpanded || !candidate || !ctrl || !shell || !shell.projectReady || !ctrl.hasEditingSession || !name) {
            root.industrialObjectStatus = "请填写唯一的新名称并选择目标"
            return false
        }
        if (root.reuseSourceRevision !== ctrl.editingRevision) {
            root.resetReuseState("工程已变更，请重新打开复用配置")
            return false
        }
        if (candidate.full) {
            root.industrialObjectStatus = "该角色容量已满，不能复用"
            return false
        }
        const choice = root.reuseSelectionDecision(root.reusePages || [], root.reusePageIndex)
        if (!choice) {
            root.industrialObjectStatus = "请选择要复制的画面，或明确选择仅复用模型"
            return false
        }
        const pageId = choice.pageId
        let sourceObject = null
        const objects = root.industrialObjects || []
        for (let i = 0; i < objects.length; ++i) {
            if (String((objects[i] || {}).id || "") === candidate.sourceId) { sourceObject = objects[i]; break }
        }
        const parsed = root.typedOverrides(root.configurableMembersFor(sourceObject),
            root.reuseParameterInputs)
        if (parsed.error) { root.industrialObjectStatus = parsed.error; return false }
        const result = ctrl.reuseObjectInstanceDraftNamed(candidate.sourceId, candidate.appId,
            candidate.roleId, pageId, name, parsed.values, root.reusePointNameInputs,
            root.reuseSourceRevision)
        if (!result || !result.objectId) {
            root.industrialObjectStatus = "复用失败：" + ctrl.lastError
            return false
        }
        shell.projectDirty = true
        root.reuseExpanded = false
        root.reuseCandidates = []
        root.reuseParameterInputs = ({})
        root.reusePointNameInputs = ({})
        root.reusePointConnections = []
        root.reuseSourceRevision = -1
        const connCount = (result.connectionIds || []).length
        const widgetCount = (result.widgetIds || []).length
        root.reloadIndustrialObjects()
        // 提交后立刻刷新 Shell 的资源/点位投影，资源树/P14/普通绑定选择器无需
        // 保存或重开即可看到新点位；权威仍是 Controller 当前 editingDocument。
        if (typeof shell.refreshProjectStructure === "function")
            shell.refreshProjectStructure()
        root.selectObjectAtIndex(root.objectIndexForId(result.objectId), false)
        root.industrialObjectStatus = "已生成 1 个对象、1 个角色分配、"
            + connCount + " 条成员连接、" + widgetCount + " 个画面图元及表现引用；来源待配置。"
            + "请保存工程后持久化。"
        return true
    }
    // 编辑选中实例的可配置参数：绑定对象 id / 类型版本 / 预期修订，逐项校验。
    function updateSelectedObjectParams() {
        const object = root.selectedObject()
        if (!object || !root.shellRoot || !root.shellRoot.projectReady) {
            root.industrialObjectStatus = "请先选择要编辑的对象实例"
            return
        }
        const parsed = root.typedOverrides(root.configurableMembersFor(object), root.parameterInputs)
        if (parsed.error) { root.industrialObjectStatus = parsed.error; return }
        const overrides = parsed.values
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
        root.persistParameterDraft()
        root.reloadIndustrialObjects()
        root.selectedObjectId = object.id
        root.resyncIndicesFromIds()
    }
    // 按具体实例的类型 (id, version) 唯一解析；不跨版本或选择歧义类型。
    function objectTypeFor(object) {
        if (!object || !object.typeRef) return null
        let found = null
        for (const t of root.industrialObjectTypes) {
            if (t.id !== object.typeRef.id || t.version !== object.typeRef.version) continue
            if (found) return null
            found = t
        }
        return found
    }
    function objectTypeLabel(object) {
        const type = root.objectTypeFor(object)
        const ref = (object || {}).typeRef || {}
        return type ? String(type.name || type.id) + " · v" + String(type.version)
                    : "类型未解析 · v" + String(ref.version || "?")
    }
    function configurableMembersFor(object) {
        const type = root.objectTypeFor(object)
        return type ? (type.members || []).filter(function (m) {
            return m.configurable === true && m.category !== "measurement"
        }) : []
    }
    property var instances: []
    property var installedVersionEntries: []
    property var projectVersionEntries: []
    property int unresolvedVersionCount: 0
    property var typeNames: ({})        // 类型 id → 显示名
    property var typeSummary: []        // where-used 摘要：按类型分组（实例数 / 待升级数）
    property int driftedCount: 0        // 全部待升级实例数（用于批量升级）
    // #1177 GUI 打磨：壳级选中类型（modelBrowser/modelDefinition 选中类型、modelInstances 点击实例均写入），用于高亮其 where-used 分组。
    property string highlightedType: (typeof shellRoot !== "undefined" && shellRoot) ? shellRoot.selectedComponentType : ""
    function reload() {
        root.instances = shellRoot && typeof shellRoot.projectModelInstances === "function"
            ? shellRoot.projectModelInstances() : []
        let installed = [], project = []
        if (typeof projectDocumentController !== "undefined" && projectDocumentController) {
            const uc = (projectDocumentController.userComponentCatalog && projectDocumentController.userComponentCatalog()) || {}
            const ac = (projectDocumentController.assetCatalog && projectDocumentController.assetCatalog()) || {}
            installed = ac.components || []
            project = uc.components || []
        }
        root.installedVersionEntries = installed
        root.projectVersionEntries = project
        const names = {}, byType = {}
        let totalDrifted = 0, unresolved = 0
        for (let k = 0; k < root.instances.length; ++k) {
            const w = root.instances[k]
            const d = Catalogs.resolveComponentVersion(w, installed, project)
            if (d.state === "untracked") continue
            const id = String(w.assetId || w.componentType || "")
            const key = JSON.stringify([d.source, id])
            const def = d.definition
            const name = def ? (def.name || id) : id
            if (!byType[key]) byType[key] = { id: id, source: d.source, name: name,
                version: def ? String(def.version) : "—", count: 0, drifted: 0, unresolved: 0 }
            if (def) names[key] = name
            byType[key].count += 1
            if (d.state === "upgrade") { byType[key].drifted += 1; totalDrifted += 1 }
            if (d.state === "blocked" || d.state === "unlocked") { byType[key].unresolved += 1; unresolved += 1 }
        }
        const summary = []
        for (const key in byType) summary.push(byType[key])
        root.typeNames = names
        root.typeSummary = summary
        root.driftedCount = totalDrifted
        root.unresolvedVersionCount = unresolved
        root.reloadIndustrialObjects()
        root.reloadApplications()
    }
    Connections {
        target: projectDocumentController
        function onEditingDocumentChanged() {
            if (root.reuseExpanded) root.resetReuseState("工程已变化，请重新打开复用配置")
            root.reload()
        }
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
    function versionDecision(w) {
        return Catalogs.resolveComponentVersion(w, root.installedVersionEntries, root.projectVersionEntries)
    }
    function isDrifted(w) { return root.versionDecision(w).state === "upgrade" }
    function currentVersionOf(w) {
        const d = root.versionDecision(w)
        return d.definition ? String(d.definition.version) : ""
    }
    function versionLabel(w) {
        const d = root.versionDecision(w)
        const v = String(w.sourceVersion || "")
        if (d.state === "untracked") return "普通图元"
        if (d.state === "unlocked") return "历史资产 · 未锁定版本"
        if (d.state === "blocked") return "版本不可唯一解析 · 保留原工程 v" + v
        const label = (w.inherit === false ? "已冻结" : "继承类型") + " · " + (d.definition.name || w.assetId || w.componentType) + " v" + v
        return d.state === "upgrade" ? label + " → v" + d.definition.version + " 待升级" : label
    }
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

    // 稳定身份定位：模型页只传对象/应用/连接 ID，数据区编辑器据此选择并打开真实配置。
    function goToConnectionInData(row) {
        if (!root.shellRoot || typeof root.shellRoot.locateConnectionInData !== "function") return
        const oid = String((row && row.objectId) || root.selectedObjectId || "")
        const related = root.applicationsForObject(oid)
        const explicitApp = related.find(function (a) { return a.id === root.selectedApplicationId })
        const aid = String(row ? (row.applicationId || "")
            : (explicitApp ? explicitApp.id : (related.length === 1 ? related[0].id : "")))
        if (!oid) {
            root.applicationStatus = "请先选择工业对象，再到数据区新增连接"
            return
        }
        root.shellRoot.selectedIndustrialObjectId = oid
        root.shellRoot.selectedApplicationId = aid
        root.shellRoot.locateConnectionInData(row ? String(row.id || "") : "", oid, aid)
    }

    // 第四层上下文：投影当前选中的工业对象/应用/类型真实事实，不把设计态引用冒充运行值。
    function syncInspector() {
        if (!root.shellRoot || typeof root.shellRoot.setContextSelection !== "function") return
        if (root.screenMode) {
            root.shellRoot.clearContextSelection()
            return
        }
        const fields = []
        if (root.modelSection === "applications") {
            const app = root.selectedApplication()
            if (app) {
                fields.push({ label: "工业应用", value: app.name || app.id })
                fields.push({ label: "应用身份", value: app.id })
                fields.push({ label: "采集连接", value: root.connectionSummary(root.selectedApplicationConnectionRows()) })
            } else {
                fields.push({ label: "提示", value: "选择应用实例以查看其角色与连接。" })
            }
        } else if (root.creationExpanded) {
            const type = root.selectedIndustrialType()
            if (type) fields.push({ label: "新建实例类型", value: (type.name || type.id || "") + " · v" + type.version })
            else fields.push({ label: "提示", value: "选择对象类型以新建实例。" })
        } else {
            const obj = root.selectedObject()
            if (obj) {
                fields.push({ label: "工业对象", value: obj.name || obj.id })
                fields.push({ label: "类型版本", value: root.objectTypeLabel(obj) })
                fields.push({ label: "参数覆盖", value: String(Object.keys(obj.parameterValues || {}).length) + " 项" })
                fields.push({ label: "采集连接", value: root.connectionSummary(root.selectedObjectConnectionRows()) })
            } else {
                fields.push({ label: "提示", value: root.industrialObjects.length > 0
                    ? "选择对象实例以查看身份、独立参数和设计连接。" : "尚无对象实例，可先新建实例。" })
            }
        }
        root.shellRoot.setContextSelection("模型实例上下文", fields)
    }
    onSelectedObjectIdChanged: {
        root.showAdvancedObjectIdentity = false
        root.selectedObjectIndex = root.objectIndexForId(root.selectedObjectId)
        if (root.selectedObjectId && root.selectedObjectIndex < 0) {
            root.selectedObjectId = ""
            return
        }
        root.parameterInputs = (root.selectedObject() && root.shellRoot
            && root.parameterProjectId === String((root.shellRoot.currentProject || {}).projectId || "")
            && typeof root.shellRoot.parameterInputDraft === "function")
            ? root.shellRoot.parameterInputDraft(root.selectedObjectId) : ({})
        if (root.reuseExpanded) root.resetReuseState("对象选择已变化，请重新打开复用配置")
        else root.industrialObjectStatus = ""
        if (!!root.selectedObjectId && !root.keepSectionOnObjectSelection) {
            root.modelSection = "objects"
            root.creationExpanded = false
            if (root.pendingIdentityMatches("industrialObject", root.selectedObjectId))
                root.requestedSection = "objectInstance"
        }
        root.syncInspector()
    }
    onSelectedApplicationIdChanged: {
        root.applicationStatus = ""
        if (!!root.selectedApplicationId) {
            root.modelSection = "applications"
            root.creationExpanded = false
            if (root.pendingIdentityMatches("industrialApp", root.selectedApplicationId))
                root.requestedSection = "applicationInstance"
        }
        root.syncInspector()
    }
    onModelSectionChanged: root.syncInspector()
    onCreationExpandedChanged: root.syncInspector()
    onMeasurementConnectionsChanged: root.syncInspector()
    // #1177 F-11：跨页导航请求的目标分区（objectInstance|applicationInstance）与待选中资源。
    // 仅消费用户显式导航写入的身份；无请求时不做任何默认选择（不选列表第一项）。
    property string requestedSection: ""
    function pendingIdentityMatches(kind, id) {
        if (!root.shellRoot || !id) return false
        const selection = root.shellRoot.typedSelection || {}
        const pid = String((root.shellRoot.currentProject || {}).projectId || "")
        return !!pid && String(selection.projectId || "") === pid
            && String(selection.resourceKind || "") === kind
            && String(selection.resourceId || "") === id
    }
    function applyRequestedSection() {
        if (root.requestedSection === "objectInstance") {
            const id = root.shellRoot ? String(root.shellRoot.pendingModelObjectId || "") : ""
            // A pending Shell request may survive closing a previous project.
            // Only the current project's typed navigation is authority to select.
            if (id && !root.pendingIdentityMatches("industrialObject", id)) {
                root.requestedSection = ""
                return
            }
            root.modelSection = "objects"
            root.creationExpanded = false
            if (id) {
                root.selectedObjectId = id
                root.resyncIndicesFromIds()
            }
        } else if (root.requestedSection === "applicationInstance") {
            const id = root.shellRoot ? String(root.shellRoot.pendingModelApplicationId || "") : ""
            if (id && !root.pendingIdentityMatches("industrialApp", id)) {
                root.requestedSection = ""
                return
            }
            root.modelSection = "applications"
            if (id) {
                root.selectedApplicationId = id
                root.resyncIndicesFromIds()
            }
        }
    }
    Connections {
        target: root.shellRoot
        enabled: !!root.shellRoot
        function onPendingModelSectionChanged() {
            root.requestedSection = String(root.shellRoot.pendingModelSection || "")
            root.reload()
            root.applyRequestedSection()
        }
    }
    Component.onCompleted: {
        if (root.shellRoot) {
            root.parameterProjectId = String((root.shellRoot.currentProject || {}).projectId || "")
            root.requestedSection = String(root.shellRoot.pendingModelSection || "")
        }
        root.reload(); root.syncInspector(); root.applyRequestedSection()
    }
    Component.onDestruction: root.persistParameterDraft()

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        Rectangle {
            Layout.fillWidth: true; Layout.preferredHeight: root.screenMode ? 52 : 44
            color: root.panelColor; border.width: 1; border.color: root.borderColor
            RowLayout {
                anchors.fill: parent; anchors.leftMargin: 14; anchors.rightMargin: 14
                Text {
                    text: root.screenMode ? "画面图元实例与版本影响" : "工业对象 / 应用实例"
                    color: root.inkColor; font.bold: true; font.family: HyTokens.fontFamily; font.pixelSize: 15
                }
                Text { visible: root.screenMode; text: root.instances.length + " 个画布实例" + (root.driftedCount > 0 ? " · " + root.driftedCount + " 待升级" : "") + (root.unresolvedVersionCount > 0 ? " · " + root.unresolvedVersionCount + " 待核对" : (root.driftedCount === 0 ? " · 无待升级" : "")); color: root.driftedCount > 0 ? root.accentColor : root.mutedColor; font.family: HyTokens.fontFamily; font.pixelSize: 11 }
                Item { Layout.fillWidth: true }
                // 跨页批量升级需要工程权威的单事务 revision 操作；当前不提供伪批量入口。
                HyToolButton {
                    visible: !root.screenMode
                    outlined: true
                    text: "放到画面"
                    enabled: !!root.selectedObject() && !!root.shellRoot && root.shellRoot.projectReady
                    tooltipText: "把选中的工业对象实例作为图元放到当前画面，携带对象成员引用"
                    onClicked: { if (root.shellRoot) root.shellRoot.placeObjectOnCanvas(root.selectedObjectId) }
                }
                HyToolButton { text: "打开画面画布"; outlined: true; onClicked: { if (root.shellRoot) root.shellRoot.navigateTo("screen.canvas", {}) } }
            }
        }

        Rectangle {
            visible: root.screenMode
            Layout.fillWidth: true; Layout.preferredHeight: 40
            color: root.panelAltColor
            Text {
                anchors.verticalCenter: parent.verticalCenter; anchors.left: parent.left; anchors.leftMargin: 14
                text: root.screenMode
                    ? "统计当前工程全部画面的图元实例及类型版本。点击实例可定位到所属画面；升级逐实例执行，不把单画面操作误称为跨页批量修改。"
                    : "这里只管理工业对象与应用实例的真实身份、角色与成员连接摘要；画布图元实例与版本升级在画面工作区维护。"
                color: root.mutedColor; font.family: HyTokens.fontFamily; font.pixelSize: 10; wrapMode: Text.Wrap
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: 32
            visible: !root.screenMode
            spacing: 2

            Repeater {
                model: [
                    { key: "objects", label: "对象实例与参数" },
                    { key: "applications", label: "应用与角色" }
                ]
                delegate: HyButton {
                    required property var modelData
                    variant: root.modelSection === modelData.key ? "primary" : "ghost"
                    text: modelData.label
                    objectName: "modelSection-" + modelData.key
                    onClicked: root.switchModelSection(modelData.key)
                }
            }
            Item { Layout.fillWidth: true }
        }

        Rectangle {
            id: industrialCard
            visible: !root.screenMode && root.modelSection === "objects"
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 0
            color: root.panelColor
            ScrollView {
                id: objectWorkbenchScroll
                objectName: "objectWorkbenchScroll"
                anchors.fill: parent
                anchors.margins: HyTokens.spaceMd
                clip: true
                contentWidth: availableWidth
                contentHeight: industrialCol.implicitHeight
                ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
            ColumnLayout {
                id: industrialCol
                width: objectWorkbenchScroll.availableWidth
                spacing: HyTokens.spaceSm
                RowLayout {
                    Layout.fillWidth: true
                    WorkbenchLabel {
                        objectName: "instanceObjectHeading"
                        Layout.fillWidth: true
                        text: root.creationExpanded ? "新建工业对象" : root.reuseExpanded ? "复用工业对象"
                            : root.selectedObject() ? String(root.selectedObject().name || "未命名对象")
                                : "工程对象  ·  " + root.industrialObjects.length
                        font.bold: true; font.pixelSize: HyTokens.fontSizeWorkspaceTitle
                    }
                    HyButton {
                        variant: "secondary"
                        objectName: "reuseSameTypeObjectButton"
                        text: "复用同型对象"
                        enabled: !root.creationExpanded && !!root.selectedObject() && !!root.shellRoot && root.shellRoot.projectReady
                        onClicked: root.openReuseConfig()
                    }
                    HyButton {
                        variant: root.creationExpanded ? "secondary" : "primary"
                        objectName: "createInstanceDraftButton"
                        text: root.creationExpanded ? "返回实例列表" : "新建实例"
                        enabled: !!root.shellRoot && root.shellRoot.projectReady
                        onClicked: {
                            if (root.creationExpanded) root.creationExpanded = false
                            else if (root.canBeginModelCreation() && root.openInstanceCollection("objects"))
                                root.beginModelCreation("objectInstance")
                        }
                    }
                }
                Text {
                    visible: root.reuseExpanded
                    Layout.fillWidth: true
                    text: {
                        const src = root.reuseSourceObject() || {}
                        const tr = src.typeRef || {}
                        return "源对象：" + String(src.name || "未选择")
                            + " · 类型版本 " + String(tr.version || "?")
                    }
                    color: root.mutedColor; font.pixelSize: 10; wrapMode: Text.WordWrap
                }
                RowLayout {
                    visible: root.reuseExpanded
                    Layout.fillWidth: true
                    Text {
                        text: "复用名称"
                        color: root.inkColor; font.pixelSize: 11
                    }
                    TextField {
                        objectName: "reuseNameField"
                        Layout.fillWidth: true
                        text: root.reuseName
                        onTextEdited: root.reuseName = text
                    }
                }
                RowLayout {
                    visible: root.reuseExpanded
                    Layout.fillWidth: true
                    Text {
                        text: "目标应用与角色"
                        color: root.inkColor; font.pixelSize: 11
                    }
                    ComboBox {
                        Layout.fillWidth: true
                        model: root.reuseCandidates.map(function (c) { return c.label })
                        currentIndex: root.reuseTargetIndex
                        onActivated: function (index) { root.selectReuseTarget(index) }
                    }
                }
                RowLayout {
                    visible: root.reuseExpanded
                    Layout.fillWidth: true
                    Text {
                        text: "复用范围"
                        color: root.inkColor; font.pixelSize: 11
                    }
                    ComboBox {
                        objectName: "reuseScopeCombo"
                        Layout.fillWidth: true
                        model: root.reusePages.map(function (p) { return p.title })
                        currentIndex: root.reusePageIndex
                        onActivated: function (index) { root.reusePageIndex = index }
                    }
                }
                Repeater {
                    visible: root.reuseExpanded
                    model: root.configurableMembersFor(root.reuseSourceObject())
                    delegate: RowLayout {
                        required property var modelData
                        Layout.fillWidth: true
                        Text {
                            Layout.preferredWidth: 155
                            text: modelData.name + (modelData.unit ? " (" + modelData.unit + ")" : "")
                            color: root.inkColor; font.pixelSize: 11
                        }
                        ComboBox {
                            objectName: "reuseParameter-" + String(modelData.id || "")
                            Layout.fillWidth: true
                            visible: modelData.valueType === "boolean"
                            model: ["继承默认", "是", "否"]
                            currentIndex: root.reuseParameterInputs[modelData.id] === true ? 1
                                : root.reuseParameterInputs[modelData.id] === false ? 2 : 0
                            onActivated: function (i) {
                                root.setReuseParameterInput(modelData.id, i === 0 ? undefined : i === 1)
                            }
                        }
                        TextField {
                            objectName: "reuseParameter-" + String(modelData.id || "")
                            Layout.fillWidth: true
                            visible: modelData.valueType !== "boolean"
                            placeholderText: root.parameterHint(modelData, true)
                            text: root.reuseParameterInputs[modelData.id] === undefined
                                ? "" : String(root.reuseParameterInputs[modelData.id])
                            onTextEdited: root.setReuseParameterInput(modelData.id, text)
                        }
                    }
                }
                Repeater {
                    visible: root.reuseExpanded
                    model: root.reusePointConnections
                    delegate: RowLayout {
                        required property var modelData
                        Layout.fillWidth: true
                        Text {
                            Layout.preferredWidth: 155
                            text: String(modelData.label || "成员")
                            color: root.inkColor; font.pixelSize: 11
                        }
                        TextField {
                            objectName: "reusePointName-" + String(modelData.connectionId || "")
                            Layout.fillWidth: true
                            placeholderText: "留空自动生成：" + root.reuseName + "." + String(modelData.label || "").split(" · ")[0]
                            text: String(root.reusePointNameInputs[modelData.connectionId] || "")
                            onTextEdited: root.setReusePointName(modelData.connectionId, text)
                        }
                    }
                }
                RowLayout {
                    visible: root.reuseExpanded
                    Layout.fillWidth: true
                    Text {
                        Layout.fillWidth: true
                        text: "可修改独立参数与新点位名（留空自动生成）；来源仍待配置，确认后一次提交。"
                        color: root.mutedColor; font.pixelSize: 10; wrapMode: Text.WordWrap
                    }
                    Button {
                        objectName: "cancelReuseButton"
                        text: "取消"
                        onClicked: root.cancelReuse()
                    }
                    Button {
                        objectName: "confirmReuseButton"
                        text: "确认复用"
                        enabled: !!root.reuseSelectionDecision(root.reusePages || [], root.reusePageIndex)
                        onClicked: root.confirmReuse()
                    }
                }
                Text {
                    Layout.fillWidth: true
                    visible: root.creationExpanded && !root.reuseExpanded
                    text: "选择类型并填写独立参数后建立对象实例；尚未建立数据连接和表现关联，不代表已投运。"
                    color: root.mutedColor; font.pixelSize: 11; wrapMode: Text.WordWrap
                }
                RowLayout {
                    visible: root.creationExpanded
                    Layout.fillWidth: true
                    ComboBox {
                        objectName: "createTypeCombo"
                        Layout.preferredWidth: 240
                        enabled: root.industrialObjectTypes.length > 0
                        model: root.industrialObjectTypes.map(function (t) {
                            return t.name + " · v" + t.version
                        })
                        currentIndex: root.selectedIndustrialTypeIndex
                        onActivated: function(index) { root.selectTypeAtIndex(index) }
                    }
                    TextField {
                        id: newObjectNameField
                        objectName: "newObjectNameField"
                        Layout.fillWidth: true
                        placeholderText: "具体设备名称，如：2# 泵"
                        text: root.newObjectName
                        onTextEdited: root.newObjectName = text
                    }
                    Button {
                        objectName: "confirmCreateInstanceButton"
                        text: "建立对象实例"
                        enabled: root.industrialObjectTypes.length > 0
                            && !!root.shellRoot && root.shellRoot.projectReady
                        onClicked: root.createIndustrialObject()
                    }
                }
                Repeater {
                    visible: root.creationExpanded
                    model: root.configurableMembers()
                    delegate: RowLayout {
                        required property var modelData
                        Layout.fillWidth: true
                        Text {
                            Layout.preferredWidth: 155
                            text: modelData.name + (modelData.unit ? " (" + modelData.unit + ")" : "")
                            color: root.inkColor; font.pixelSize: 11
                        }
                        ComboBox {
                            objectName: "createParameter-" + String(modelData.id || "")
                            Layout.fillWidth: true
                            visible: modelData.valueType === "boolean"
                            model: ["继承默认", "是", "否"]
                            currentIndex: root.newParameterInputs[modelData.id] === true ? 1 : root.newParameterInputs[modelData.id] === false ? 2 : 0
                            onActivated: function(i) {
                                root.setParameterInput(modelData.id, i === 0 ? undefined : i === 1, true)
                            }
                        }
                        TextField {
                            objectName: "createParameter-" + String(modelData.id || "")
                            Layout.fillWidth: true
                            visible: modelData.valueType !== "boolean"
                            placeholderText: root.parameterHint(modelData, true)
                            text: root.newParameterInputs[modelData.id] === undefined ? "" : String(root.newParameterInputs[modelData.id])
                            onTextEdited: root.setParameterInput(modelData.id, text, true)
                        }
                    }
                }
                RowLayout {
                    Layout.fillWidth: true
                    visible: root.creationExpanded && root.industrialObjectTypes.length === 0
                    Text {
                        Layout.fillWidth: true
                        text: "当前工程尚无工业对象类型：建立对象类型草稿后才能创建具体对象实例。"
                        color: root.mutedColor; font.pixelSize: 11; wrapMode: Text.WordWrap
                    }
                    Button {
                        text: "去创建对象类型"
                        onClicked: {
                            if (root.shellRoot && typeof root.shellRoot.openModelDefinitionSection === "function")
                                root.shellRoot.openModelDefinitionSection("objectType")
                        }
                    }
                }
                Text {
                    Layout.fillWidth: true
                    visible: root.industrialObjectStatus.length > 0
                    text: root.industrialObjectStatus
                    color: root.mutedColor; font.pixelSize: 11; wrapMode: Text.WordWrap
                }
                // Collection is a real list, not an empty editor with a
                // preselected placeholder. Selected detail has one stable target.
                ColumnLayout {
                    visible: !root.creationExpanded && !root.reuseExpanded && !root.selectedObject()
                    Layout.fillWidth: true
                    spacing: HyTokens.spaceXs
                    WorkbenchLabel {
                        objectName: "instanceSelectionState"
                        Layout.fillWidth: true
                        text: root.industrialObjects.length > 0
                            ? "尚未选择对象。打开设备查看独立参数与成员连接。"
                            : "工程尚无对象实例。点击「新建实例」开始。"
                        color: root.mutedColor; wrapMode: Text.WordWrap
                    }
                    Rectangle {
                        visible: root.industrialObjects.length > 0
                        Layout.fillWidth: true
                        Layout.preferredHeight: HyTokens.controlHeightMd
                        color: root.panelAltColor
                        RowLayout {
                            anchors.fill: parent; anchors.margins: HyTokens.spaceSm
                            TableLabel { text: "对象名称"; Layout.fillWidth: true; Layout.preferredWidth: 180 }
                            TableLabel { text: "类型 / 版本"; Layout.fillWidth: true; Layout.preferredWidth: 150 }
                            TableLabel { text: "参数覆盖"; Layout.preferredWidth: 72; visible: industrialCol.width >= 560 }
                            TableLabel { text: "设计连接"; Layout.preferredWidth: 120 }
                            Item { Layout.preferredWidth: 70 }
                        }
                    }
                    Repeater {
                        model: root.industrialObjects
                        delegate: Rectangle {
                            required property var modelData
                            required property int index
                            Layout.fillWidth: true
                            Layout.preferredHeight: HyTokens.controlHeightLg + HyTokens.spaceXs
                            color: root.panelColor
                            RowLayout {
                                anchors.fill: parent; anchors.margins: HyTokens.spaceSm
                                WorkbenchLabel {
                                    text: String(modelData.name || "未命名对象")
                                    font.bold: true; Layout.fillWidth: true; Layout.preferredWidth: 180
                                }
                                WorkbenchLabel {
                                    text: root.objectTypeLabel(modelData)
                                    Layout.fillWidth: true; Layout.preferredWidth: 150
                                }
                                WorkbenchLabel {
                                    text: String(Object.keys(modelData.parameterValues || {}).length) + " 项"
                                    Layout.preferredWidth: 72; visible: industrialCol.width >= 560
                                }
                                TableLabel {
                                    Layout.preferredWidth: 120
                                    text: {
                                        const rows = root.scopedConnectionRows(modelData.id, "")
                                        const unresolved = rows.filter(function(r) { return r.resolution === "Unresolved" }).length
                                        return rows.length + " 条 · " + unresolved + " 未解析"
                                    }
                                }
                                HyButton {
                                    objectName: "openObjectWorkspace-" + String(modelData.id)
                                    text: "打开"; variant: "secondary"
                                    Layout.preferredWidth: 70
                                    onClicked: root.selectObjectAtIndex(index, false)
                                }
                            }
                            Rectangle {
                                anchors.bottom: parent.bottom; width: parent.width; height: 1
                                color: root.borderColor
                            }
                        }
                    }
                }

                ColumnLayout {
                    visible: !root.creationExpanded && !root.reuseExpanded && !!root.selectedObject()
                    Layout.fillWidth: true
                    spacing: HyTokens.spaceSm
                    RowLayout {
                        Layout.fillWidth: true
                        HyButton {
                            text: "全部对象"; variant: "ghost"
                            objectName: "backToObjectCollection"
                            onClicked: root.openInstanceCollection("objects")
                        }
                        TableLabel {
                            Layout.fillWidth: true
                            text: root.selectedObject() ? root.objectTypeLabel(root.selectedObject()) : ""
                        }
                        HyButton {
                            objectName: "advancedObjectIdentityButton"
                            text: root.showAdvancedObjectIdentity ? "隐藏高级信息" : "高级信息"
                            variant: "ghost"
                            onClicked: root.showAdvancedObjectIdentity = !root.showAdvancedObjectIdentity
                        }
                        ObjectInstancePicker {
                            objectName: "objectParameterPicker"
                            Layout.preferredWidth: 180
                            Layout.maximumWidth: 240
                            Layout.fillWidth: true
                            font.family: HyTokens.fontFamily; font.pixelSize: HyTokens.fontSizeBody
                            Accessible.name: "切换对象实例"
                        }
                    }
                    RowLayout {
                        visible: root.showAdvancedObjectIdentity
                        Layout.fillWidth: true
                        TableLabel { text: "对象 ID" }
                        TextField {
                            id: advancedIdentity
                            objectName: "selectedInstanceIdentity"
                            Layout.fillWidth: true; Layout.maximumWidth: 420
                            readOnly: true; selectByMouse: true
                            text: root.selectedObject() ? String(root.selectedObject().id) : ""
                            font.family: HyTokens.fontCodeFamily; font.pixelSize: HyTokens.fontSizeCode
                        }
                        HyButton {
                            objectName: "copyObjectIdentityButton"
                            text: "复制 ID"; variant: "secondary"
                            onClicked: { advancedIdentity.selectAll(); advancedIdentity.copy(); advancedIdentity.deselect() }
                        }
                        Item { Layout.fillWidth: true }
                    }
                    Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: root.borderColor }
                    RowLayout {
                        Layout.fillWidth: true
                        visible: root.configurableMembersFor(root.selectedObject()).length > 0
                        WorkbenchLabel { text: "独立参数"; font.bold: true; Layout.fillWidth: true }
                        HyButton {
                            objectName: "updateInstanceParametersButton"
                            text: "应用参数"
                            enabled: !!root.selectedObject() && !!root.shellRoot && root.shellRoot.projectReady
                                && root.configurableMembersFor(root.selectedObject()).length > 0
                                && Object.keys(root.parameterInputs || {}).length > 0
                            onClicked: root.updateSelectedObjectParams()
                        }
                    }
                    TableLabel {
                        Layout.fillWidth: true
                        visible: root.configurableMembersFor(root.selectedObject()).length === 0
                        text: "独立参数 · 该类型未定义可配置参数。"
                    }
                    Repeater {
                        model: root.configurableMembersFor(root.selectedObject())
                        delegate: RowLayout {
                            required property var modelData
                            Layout.fillWidth: true
                            WorkbenchLabel {
                                Layout.preferredWidth: 160; Layout.fillWidth: true
                                Layout.maximumWidth: 240
                                text: modelData.name + (modelData.unit ? " (" + modelData.unit + ")" : "")
                            }
                            TableLabel {
                                Layout.preferredWidth: 130; Layout.fillWidth: true
                                Layout.maximumWidth: 180
                                text: {
                                    const obj = root.selectedObject()
                                    const pv = obj && obj.parameterValues ? obj.parameterValues[modelData.id] : undefined
                                    if (pv !== undefined) return "独立覆盖 " + String(pv)
                                    if (modelData.defaultValue !== undefined)
                                        return "继承默认 " + String(modelData.defaultValue)
                                    return "未配置 · 无默认值"
                                }
                            }
                            ComboBox {
                                objectName: "instanceParameter-" + String(modelData.id || "")
                                Layout.preferredWidth: 180; Layout.maximumWidth: 260
                                font.family: HyTokens.fontFamily; font.pixelSize: HyTokens.fontSizeBody
                                visible: modelData.valueType === "boolean"
                                model: ["保持现值", "是", "否"]
                                currentIndex: root.parameterInputs[modelData.id] === true ? 1
                                    : root.parameterInputs[modelData.id] === false ? 2 : 0
                                onActivated: function(i) { root.setParameterInput(modelData.id, i === 0 ? undefined : i === 1, false) }
                            }
                            TextField {
                                objectName: "instanceParameter-" + String(modelData.id || "")
                                Layout.preferredWidth: 180; Layout.maximumWidth: 260
                                font.family: HyTokens.fontFamily; font.pixelSize: HyTokens.fontSizeBody
                                visible: modelData.valueType !== "boolean"
                                implicitHeight: HyTokens.controlHeightMd
                                color: HyTheme.inputText
                                placeholderTextColor: HyTokens.textSecondary
                                selectionColor: HyTokens.selectionBackground
                                selectedTextColor: HyTokens.selectionText
                                background: Rectangle {
                                    color: HyTheme.inputFill
                                    radius: HyTokens.radiusSm
                                    border.color: parent.activeFocus ? HyTheme.inputBorderFocus : HyTheme.inputBorder
                                    border.width: HyTokens.borderWidthDefault
                                }
                                placeholderText: root.parameterHint(modelData, false)
                                text: root.parameterInputs[modelData.id] === undefined ? "" : String(root.parameterInputs[modelData.id])
                                onTextEdited: root.setParameterInput(modelData.id, text, false)
                            }
                            Item { Layout.fillWidth: true }
                        }
                    }
                    Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: root.borderColor }
                    RowLayout {
                        Layout.fillWidth: true
                        WorkbenchLabel { text: "成员与采集连接"; font.bold: true; Layout.fillWidth: true }
                        HyButton {
                            objectName: "addMemberConnectionFromObjectButton"
                            text: "新增连接"; variant: "secondary"
                            enabled: root.applicationsForObject(root.selectedObjectId).length > 0
                            onClicked: root.goToConnectionInData(null)
                        }
                    }
                    TableLabel {
                        objectName: "selectedInstanceConnectionSummary"
                        Layout.fillWidth: true; wrapMode: Text.WordWrap
                        text: root.selectedObject() ? root.connectionSummary(root.selectedObjectConnectionRows()) : ""
                    }
                    Rectangle {
                        Layout.fillWidth: true; Layout.preferredHeight: HyTokens.controlHeightMd
                        color: root.panelAltColor
                        RowLayout {
                            anchors.fill: parent; anchors.margins: HyTokens.spaceSm
                            TableLabel { text: "测量成员"; Layout.fillWidth: true; Layout.preferredWidth: 120 }
                            TableLabel { text: "类型 / 单位"; Layout.fillWidth: true; Layout.preferredWidth: 110 }
                            TableLabel { text: "设计点位 / 来源"; Layout.fillWidth: true; Layout.preferredWidth: 178 }
                            TableLabel { text: "连接状态"; Layout.fillWidth: true; Layout.preferredWidth: 105 }
                            Item { Layout.preferredWidth: 70 }
                        }
                    }
                    Repeater {
                        model: root.selectedMeasurementRows()
                        delegate: Rectangle {
                            required property var modelData
                            objectName: "selectedInstanceConnection-" + String(modelData.id || modelData.memberId)
                            Layout.fillWidth: true
                            Layout.preferredHeight: Math.max(HyTokens.controlHeightLg + HyTokens.spaceSm,
                                memberRow.implicitHeight + 2 * HyTokens.spaceXs)
                            color: root.panelColor
                            RowLayout {
                                id: memberRow
                                anchors.fill: parent
                                anchors.leftMargin: HyTokens.spaceSm; anchors.rightMargin: HyTokens.spaceSm
                                anchors.topMargin: HyTokens.spaceXs; anchors.bottomMargin: HyTokens.spaceXs
                                ColumnLayout {
                                    Layout.fillWidth: true; Layout.preferredWidth: 120
                                    spacing: HyTokens.spaceXs
                                    WorkbenchLabel { Layout.fillWidth: true; text: String(modelData.memberName || "未命名成员"); font.bold: true }
                                    TableLabel {
                                        Layout.fillWidth: true; visible: !!modelData.applicationName
                                        text: String(modelData.applicationName || "")
                                    }
                                }
                                WorkbenchLabel {
                                    objectName: "memberTypeUnit-" + String(modelData.id || modelData.memberId)
                                    Layout.fillWidth: true; Layout.preferredWidth: 110
                                    text: modelData.typeLabel; wrapMode: Text.WordWrap
                                }
                                ColumnLayout {
                                    Layout.fillWidth: true; Layout.preferredWidth: 178
                                    spacing: HyTokens.spaceXs
                                    WorkbenchLabel {
                                        Layout.fillWidth: true
                                        text: modelData.pointResolved ? String(modelData.pointName) : (modelData.id ? "点位未解析" : "—")
                                        font.family: HyTokens.fontCodeFamily
                                        wrapMode: Text.WrapAnywhere; elide: Text.ElideNone
                                    }
                                    TableLabel {
                                        Layout.fillWidth: true
                                        text: !modelData.id ? "未配置连接" : (!modelData.dataSourceId ? "未配置来源"
                                            : !modelData.sourceResolved ? "来源未解析" : modelData.dataSourceLabel)
                                        wrapMode: Text.WordWrap
                                    }
                                }
                                WorkbenchLabel {
                                    Layout.fillWidth: true; Layout.preferredWidth: 105
                                    text: root.connectionStateLabel(modelData)
                                    color: modelData.id ? HyTokens.stateWarning : root.mutedColor
                                    wrapMode: Text.WordWrap; elide: Text.ElideNone
                                }
                                HyButton {
                                    objectName: "configureObjectConnection-" + String(modelData.id || modelData.memberId)
                                    text: "配置"; variant: "secondary"
                                    Layout.preferredWidth: 70; enabled: !!modelData.id
                                    onClicked: root.goToConnectionInData(modelData)
                                }
                            }
                            Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: root.borderColor }
                        }
                    }
                    TableLabel {
                        Layout.fillWidth: true; wrapMode: Text.WordWrap
                        text: "设计连接仅描述工程配置；当前页面不读取现场值。"
                    }
                    TableLabel {
                        Layout.fillWidth: true; wrapMode: Text.WordWrap
                        visible: root.applicationsForObject(root.selectedObjectId).length === 0
                        text: "尚未分配应用角色，先在「应用与角色」中分配。"
                    }
                }
            }
            }
        }

        Rectangle {
            id: appCard
            visible: !root.screenMode && root.modelSection === "applications"
            Layout.fillWidth: true
            // 按实际内容伸展（成员连接行可能有多条），不再用固定上限裁切操作按钮。
            Layout.preferredHeight: appCol.implicitHeight + 18
            color: root.panelAltColor
            border.width: root.requestedSection === "applicationInstance" ? 2 : 1
            border.color: root.requestedSection === "applicationInstance" ? root.accentColor : root.borderColor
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
                    text: "从已有应用定义创建实例并分配对象角色，或使用监控应用快捷创建。"
                    color: root.mutedColor; wrapMode: Text.WordWrap; font.pixelSize: 11
                }
                RowLayout {
                    Layout.fillWidth: true
                    Button {
                        objectName: "newApplicationFromDefinitionButton"
                        text: "从应用定义新建实例"
                        enabled: root.applicationDefinitions.length > 0
                            && !!root.shellRoot && root.shellRoot.projectReady
                        onClicked: root.openApplicationInstanceDialog()
                    }
                    Text {
                        Layout.fillWidth: true
                        visible: root.applicationDefinitions.length === 0
                        text: "尚无应用定义：先在「模型定义」建立应用定义（角色引用对象类型），再实例化。"
                        color: root.mutedColor; font.pixelSize: 11; wrapMode: Text.WordWrap
                    }
                    Button {
                        visible: root.applicationDefinitions.length === 0
                        text: "去创建应用定义"
                        onClicked: {
                            if (root.shellRoot && typeof root.shellRoot.openModelDefinitionSection === "function")
                                root.shellRoot.openModelDefinitionSection("applicationDefinition")
                        }
                    }
                    Item { Layout.fillWidth: true }
                }
                RowLayout {
                    Layout.fillWidth: true
                    ObjectInstancePicker {
                        objectName: "applicationObjectPicker"
                        Layout.preferredWidth: 170
                        keepCurrentSection: true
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
                        enabled: !!root.selectedObject() && !!root.shellRoot && root.shellRoot.projectReady
                        onClicked: root.createMonitoringApplication()
                    }
                }
                RowLayout {
                    Layout.fillWidth: true
                    ComboBox {
                        objectName: "applicationInstancePicker"
                        Layout.fillWidth: true
                        model: root.applications.map(function(a) {
                            return a.name + " · " + (a.roleAssignments || []).length + " 台对象"
                        })
                        enabled: root.applications.length > 0
                        currentIndex: root.selectedApplicationIndex
                        displayText: root.selectedApplication() ? currentText
                            : (root.applications.length > 0 ? "选择应用实例" : "尚无应用实例")
                        onActivated: function(index) {
                            if (!root.selectApplicationAtIndex(index)) currentIndex = root.selectedApplicationIndex
                        }
                    }
                    ComboBox {
                        objectName: "applicationRolePicker"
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
                        objectName: "assignObjectToApplicationButton"
                        text: "将所选对象加入应用"
                        enabled: !!root.selectedApplication() && !!root.selectedObject()
                                 && !!root.selectedRoleId
                        onClicked: root.assignSelectedObject()
                    }
                    Button {
                        objectName: "addMemberConnectionButton"
                        text: "在数据区新增连接"
                        enabled: !!root.selectedApplication() && !!root.selectedObject()
                            && root.applicationsForObject(root.selectedObjectId).some(function (a) {
                                return a.id === root.selectedApplicationId
                            })
                        onClicked: root.goToConnectionInData(null)
                    }
                }
                Text {
                    Layout.fillWidth: true
                    text: {
                        if (!root.selectedApplication()) return "选择应用实例，查看其设计连接。"
                        const rows = root.selectedApplicationConnectionRows()
                        const ids = rows.map(function (r) { return r.id })
                        const total = root.memberPresentationRefs.filter(function (ref) {
                            return ids.indexOf(ref.connectionId) >= 0
                        }).length
                        return root.connectionSummary(rows) + " · "
                            + (total > 0 ? (total + " 条画面设计期成员引用") : "暂无画面设计期成员引用")
                    }
                    color: root.mutedColor; font.pixelSize: 11
                }
                // 模型工作区只保留摘要与稳定身份定位；创建/配置/删除统一在数据工作区完成。
                Repeater {
                    model: root.selectedApplicationConnectionRows()
                    delegate: Rectangle {
                        required property var modelData
                        Layout.fillWidth: true
                        Layout.preferredHeight: 38
                        radius: 6
                        color: root.panelAltColor
                        border.width: 1; border.color: root.borderColor
                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 10; anchors.rightMargin: 8
                            spacing: 8
                            Text {
                                Layout.fillWidth: true
                                text: modelData.objectName + " · " + modelData.memberName
                                    + "  ← 点位「" + modelData.pointName + "」（" + modelData.resolution + "）"
                                color: root.inkColor; font.pixelSize: 11; elide: Text.ElideRight
                            }
                            Button {
                                objectName: "locateConnectionButton"
                                text: "在数据区配置"
                                font.pixelSize: 10
                                onClicked: root.goToConnectionInData(modelData)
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
            visible: root.screenMode && root.typeSummary.length > 0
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
                    color: HyTokens.selectedForeground(modelData.id === root.highlightedType, (modelData.id === root.highlightedType || modelData.drifted > 0) ? root.accentColor : root.borderColor)
                }
                RowLayout {
                    anchors.fill: parent; anchors.leftMargin: 12; anchors.rightMargin: 8
                    Text { text: (modelData.name || modelData.id); color: HyTokens.selectedForeground(modelData.id === root.highlightedType, root.inkColor); font.bold: true; font.family: HyTokens.fontFamily; font.pixelSize: 12 }
                    Text { text: "v" + modelData.version; color: HyTokens.selectedForeground(modelData.id === root.highlightedType, root.mutedColor); font.family: HyTokens.fontFamily; font.pixelSize: 10 }
                    Item { Layout.fillWidth: true }
                    Text {
                        text: modelData.count + " 实例" + (modelData.drifted > 0 ? " · " + modelData.drifted + " 待升级" : "") + (modelData.unresolved > 0 ? " · " + modelData.unresolved + " 待核对" : (modelData.drifted === 0 ? " · 已同步" : ""))
                        color: HyTokens.selectedForeground(modelData.id === root.highlightedType, modelData.drifted > 0 ? root.accentColor : root.successColor)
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
            visible: root.screenMode && root.typeSummary.length === 0
            Text { text: "暂无类型实例分布——在 canvas 落位用户类型实例后，将在此按类型汇总实例数与待升级数。"; color: root.mutedColor; font.family: HyTokens.fontFamily; font.pixelSize: 10; wrapMode: Text.Wrap }
        }

        ListView {
            Layout.fillWidth: true; Layout.fillHeight: true
            Layout.margins: 12
            model: root.instances
            spacing: 6
            clip: true
            visible: root.screenMode && root.instances.length > 0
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
                            text: root.versionLabel(modelData)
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
        // Object/application workbench grows from the top; unused desktop
        // height belongs below the compact work card, not between commands.
        Item {
            visible: !root.screenMode && root.modelSection === "applications"
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 0
        }
        // #1177 GUI 打磨：无实例时的空态引导（与 canvas 画布空态呼应）。
        Item {
            Layout.fillWidth: true; Layout.fillHeight: true
            visible: root.screenMode && root.instances.length === 0
            ColumnLayout {
                anchors.centerIn: parent
                spacing: 10
                Text { text: "画布暂无实例"; color: root.inkColor; font.bold: true; font.pixelSize: 15; font.family: HyTokens.fontFamily; Layout.alignment: Qt.AlignHCenter }
                Text { text: "在 canvas 放置组件或从 modelDefinition 实例化后，将在此显示「模型实例与影响」分析（继承 / 冻结 / 待升级）。"; color: root.mutedColor; font.family: HyTokens.fontFamily; font.pixelSize: 11; Layout.alignment: Qt.AlignHCenter; Layout.maximumWidth: 420; wrapMode: Text.WordWrap; horizontalAlignment: Text.AlignHCenter }
            }
        }
    }



}

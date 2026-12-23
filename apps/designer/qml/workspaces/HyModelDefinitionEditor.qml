pragma ComponentBehavior: Bound

// 领域组件：可复用模型定义编辑器。
// 职责：让用户在本工程「正式拥有的本地定义」(content.definitions) 中定义可复用类型——
// 一次定义 editableProperties 默认 + bindingModels 默认；落位到画面画布的实例继承这些默认，
// 而非逐 item 重写（差异化闭环的"定义"端）。仅改工程本地定义，不改冻结的 assetCatalog() 输出。
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Huayan.DesignSystem 1.0
import QtQuick.Dialogs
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
    readonly property color dangerColor: HyTokens.stateCritical
    readonly property color successColor: HyTokens.stateGood

    property var types: []
    property var objectTypeDrafts: []
    property string objectTypeName: ""
    property string objectParameterName: ""
    property string objectMeasurementName: ""
    property string objectTypeStatus: ""
    property var pendingMembers: []
    property string objectTypeKind: "atomic"
    property var objectBaseTypeRef: ({})
    property var objectBasePreview: ({})
    readonly property var inheritedMembers: (root.objectBasePreview.effectiveDefinition || {}).members || []
    readonly property var inheritedParts: (root.objectBasePreview.effectiveDefinition || {}).parts || []
    property var pendingParts: []
    property var pendingRoles: []
    property string editingObjectTypeId: ""
    property string editingObjectTypeVersion: ""
    property int editingObjectTypeRevision: -1
    property var objectTypePreview: ({})
    property int objectTypePreviewRevision: -1
    onObjectTypeNameChanged: { root.objectTypePreview = ({}); root.objectTypePreviewRevision = -1 }
    onObjectParameterNameChanged: { root.objectTypePreview = ({}); root.objectTypePreviewRevision = -1 }
    onObjectMeasurementNameChanged: { root.objectTypePreview = ({}); root.objectTypePreviewRevision = -1 }
    onPendingMembersChanged: { root.objectTypePreview = ({}); root.objectTypePreviewRevision = -1 }
    onObjectTypeKindChanged: { root.objectTypePreview = ({}); root.objectTypePreviewRevision = -1 }
    onObjectBaseTypeRefChanged: {
        root.objectTypePreview = ({})
        root.objectTypePreviewRevision = -1
        root.refreshBasePreview()
    }
    onPendingPartsChanged: { root.objectTypePreview = ({}); root.objectTypePreviewRevision = -1 }

    function resetIndustrialTypeEditor() {
        root.editingObjectTypeId = ""
        root.editingObjectTypeVersion = ""
        root.editingObjectTypeRevision = -1
        root.objectTypeName = ""
        root.objectParameterName = ""
        root.objectMeasurementName = ""
        root.pendingMembers = []
        root.objectTypeKind = "atomic"
        root.objectBaseTypeRef = ({})
        root.pendingParts = []
        root.objectTypePreview = ({})
        root.objectTypePreviewRevision = -1
    }
    function editIndustrialType(type) {
        root.resetIndustrialTypeEditor()
        root.editingObjectTypeId = String(type.id || "")
        root.editingObjectTypeVersion = String(type.version || "")
        root.editingObjectTypeRevision = projectDocumentController ? projectDocumentController.editingRevision : -1
        root.objectTypeName = String(type.name || "")
        root.objectTypeKind = String(type.kind || "atomic")
        root.objectBaseTypeRef = Object.assign({}, type.baseTypeRef || {})
        root.pendingParts = (type.parts || []).map(function(p) {
            return Object.assign({}, p, {typeRef:Object.assign({},p.typeRef || {})})
        })
        root.pendingMembers = (type.members || []).map(function(m) {
            return Object.assign({}, m)
        })
        root.objectTypeStatus = "编辑 v" + root.editingObjectTypeVersion + " 草稿；已引用的结构需要新版本后迁移。"
    }
    function refreshBasePreview() {
        root.objectBasePreview = ({})
        if (!root.objectBaseTypeRef.id || !projectDocumentController) return
        const i = root.typeChoiceIndex(root.objectBaseTypeRef.id,root.objectBaseTypeRef.version)
        if (i < 0) return
        root.objectBasePreview = projectDocumentController.previewUpdatingObjectTypeDraft(
            root.objectBaseTypeRef.id, root.objectBaseTypeRef.version,
            root.objectTypeDrafts[i], projectDocumentController.editingRevision) || ({})
    }
    function addInheritedMember(index) {
        const m = root.inheritedMembers[index]
        if (!m || root.pendingMembers.some(function(item) { return item.id === m.id })) return
        root.pendingMembers = root.pendingMembers.concat([Object.assign({},m)])
    }
    function addInheritedPart(index) {
        const p = root.inheritedParts[index]
        if (!p || root.pendingParts.some(function(item) { return item.id === p.id })) return
        root.pendingParts = root.pendingParts.concat([Object.assign({},p,{typeRef:Object.assign({},p.typeRef)})])
    }
    function objectTypeRefChoices() {
        return root.objectTypeDrafts.filter(function(t) {
            return t.id !== root.editingObjectTypeId
        }).map(function(t) {
            return {id:String(t.id), version:String(t.version), label:String(t.name) + " · v" + String(t.version)}
        })
    }
    function objectRefIndex(choices, ref) {
        return choices.findIndex(function(t) {
            return t.id === String((ref || {}).id || "") && t.version === String((ref || {}).version || "")
        })
    }
    function objectRefLabel(ref) {
        const i = root.typeChoiceIndex(ref.id,ref.version)
        const t = root.objectTypeDrafts[i]
        return t ? (t.name + " · v" + t.version) : String(ref.id || "") + " · v" + String(ref.version || "")
    }
    function addPartRole() {
        const t = root.objectTypeRefChoices()[0]
        if (!t) {
            root.objectTypeStatus = "请先建立可引用的其他对象类型。"
            return
        }
        root.pendingParts = root.pendingParts.concat([{name:"",typeRef:{id:t.id,version:t.version},min:1,max:1}])
    }
    function updatePartRole(index, patch) {
        if (!root.pendingParts[index]) return
        const next = root.pendingParts.slice()
        next[index] = Object.assign({},next[index],patch)
        root.pendingParts = next
    }
    function removePartRole(index) {
        const next = root.pendingParts.slice()
        next.splice(index,1)
        root.pendingParts = next
    }
    function partCount(value) {
        if (String(value).trim() === "") return null
        const n = Number(value)
        return Number.isSafeInteger(n) && n >= 0 && n <= 4294967295 ? n : null
    }
    function scalarText(value) {
        return value === undefined || value === null ? "" : String(value)
    }
    function typedScalar(text, valueType) {
        if (valueType === "string") return {ok:true, value:String(text)}
        if (valueType === "boolean") {
            const t = String(text).trim().toLowerCase()
            if (t === "true" || t === "false") return {ok:true, value:t === "true"}
            return {ok:false}
        }
        if (String(text).trim() === "") return {ok:false}
        const n = Number(text)
        return {ok:Number.isFinite(n) && (valueType !== "integer" || Number.isSafeInteger(n)), value:n}
    }
    function setMemberDefaultEnabled(index, enabled) {
        const m = Object.assign({}, root.pendingMembers[index])
        if (!enabled) delete m.defaultValue
        else if (m.defaultValue === undefined)
            m.defaultValue = m.valueType === "string" ? "" : m.valueType === "boolean" ? false : 0
        const next = root.pendingMembers.slice()
        next[index] = m
        root.pendingMembers = next
    }
    function setMemberDefault(index, text) {
        const m = Object.assign({}, root.pendingMembers[index])
        // Keep the exact field text until preview/commit; clicking a button
        // while the field is focused must not depend on editingFinished.
        m.defaultValue = String(text)
        const next = root.pendingMembers.slice()
        next[index] = m
        root.pendingMembers = next
    }
    function setMemberBound(index, key, text) {
        const member = root.pendingMembers[index]
        const m = Object.assign({}, member)
        const c = Object.assign({}, m.constraints || {})
        if (String(text).trim() === "") delete c[key]
        else c[key] = String(text)
        if (Object.keys(c).length) m.constraints = c
        else delete m.constraints
        const next = root.pendingMembers.slice()
        next[index] = m
        root.pendingMembers = next
    }
    function setMemberValueType(index, valueType) {
        const m = Object.assign({}, root.pendingMembers[index])
        if (m.valueType === valueType) return
        m.valueType = valueType
        // Constraints and defaults are typed. Do not carry incompatible,
        // potentially hidden restrictions into a new value type.
        delete m.defaultValue
        delete m.constraints
        const next = root.pendingMembers.slice()
        next[index] = m
        root.pendingMembers = next
        root.objectTypeStatus = "成员类型已变更，请重新配置该成员的默认值及约束；尚未提交。"
    }
    function changeAllowedValue(index, valueIndex, text, action) {
        if (!root.pendingMembers[index]) return
        const m = Object.assign({}, root.pendingMembers[index])
        const c = Object.assign({}, m.constraints || {})
        const values = (c.allowedValues || []).slice()
        if (action !== "add" && (valueIndex < 0 || valueIndex >= values.length)) return
        if (action === "remove") values.splice(valueIndex, 1)
        else {
            const value = String(text)
            if (action === "add") values.push(value)
            else values[valueIndex] = value
        }
        if (values.length) c.allowedValues = values
        else delete c.allowedValues
        if (Object.keys(c).length) m.constraints = c
        else delete m.constraints
        const next = root.pendingMembers.slice()
        next[index] = m
        root.pendingMembers = next
    }
    function addAllowedValue(index) {
        const type = root.pendingMembers[index].valueType
        root.changeAllowedValue(index, -1, type === "boolean" ? "false" : type === "string" ? "" : "0", "add")
    }
    function addMember() {
        root.pendingMembers = root.pendingMembers.concat([{name:"", category:"parameter", valueType:"number", unit:""}])
    }
    function updateMember(index, key, value) {
        const next = root.pendingMembers.slice()
        if (!next[index]) return
        const member = Object.assign({}, next[index])
        member[key] = value
        next[index] = member
        root.pendingMembers = next
    }
    function removeMember(index) {
        const next = root.pendingMembers.slice()
        next.splice(index, 1)
        root.pendingMembers = next
    }
    function addRole() {
        const firstType = root.objectTypeDrafts[0] || null
        root.pendingRoles = root.pendingRoles.concat([{
            name: "", typeId: firstType ? String(firstType.id || "") : "",
            version: firstType ? String(firstType.version || "") : "", min: 1, max: 1
        }])
    }
    function updateRole(index, patch) {
        const next = root.pendingRoles.slice()
        if (!next[index]) return
        next[index] = Object.assign({}, next[index], patch)
        root.pendingRoles = next
    }
    function removeRole(index) {
        const next = root.pendingRoles.slice()
        next.splice(index, 1)
        root.pendingRoles = next
    }
    function typeChoiceIndex(typeId, version) {
        return root.objectTypeDrafts.findIndex(function(t) { return t.id === typeId && t.version === version })
    }
    function reloadObjectTypes() {
        root.objectTypeDrafts = projectDocumentController
            ? projectDocumentController.editingObjectTypes() : []
        root.refreshBasePreview()
    }
    // 应用定义：真实 controller 命令，角色必须引用已存在的对象类型草稿 (id+version)。
    property var applicationDefinitions: []
    property string appDefinitionName: ""
    property string appRoleName: ""
    property int appRoleMin: 1
    property int appRoleMax: 2
    property int selectedAppTypeIndex: -1
    property string selectedAppTypeId: ""
    property string selectedAppTypeVersion: ""
    property string appDefinitionStatus: ""
    function reloadApplicationDefinitions() {
        applicationDefinitions = projectDocumentController
            ? projectDocumentController.editingApplicationDefinitions() : []
        if (root.selectedAppTypeId) root.selectedAppTypeIndex = root.typeChoiceIndex(root.selectedAppTypeId, root.selectedAppTypeVersion)
        else if (selectedAppTypeIndex >= objectTypeDrafts.length) selectedAppTypeIndex = -1
    }
    function createApplicationDefinition() {
        if (!projectDocumentController || !shellRoot || !shellRoot.projectReady) return
        const roles = []
        // Existing quick entry remains available; additional roles use exact type versions.
        if (appRoleName.trim()) {
            // 类型下拉 currentIndex<0 时 Qt 仍显示首项文本；提交与视觉一致，
            // 未显式点选时采用显示的首个类型，避免「看起来已选却被拒」。
            const idx = root.selectedAppTypeIndex >= 0 ? root.selectedAppTypeIndex : 0
            let type = root.selectedAppTypeId
                ? root.objectTypeDrafts[root.typeChoiceIndex(root.selectedAppTypeId, root.selectedAppTypeVersion)]
                : null
            if (!type) type = root.objectTypeDrafts[idx]
            if (!type || appRoleMin > appRoleMax) {
                appDefinitionStatus = "请选择有效对象类型及角色数量范围"
                return
            }
            roles.push({ name: appRoleName.trim(), typeRef: {id:type.id, version:type.version},
                         min: appRoleMin, max: appRoleMax })
        }
        for (const role of root.pendingRoles) {
            if (!role.name.trim() || root.typeChoiceIndex(role.typeId, role.version) < 0 || role.min > role.max) {
                appDefinitionStatus = "请填写每个角色的名称、对象类型版本及有效数量范围"
                return
            }
            roles.push({name:role.name.trim(), typeRef:{id:role.typeId,version:role.version},
                        min:role.min,max:role.max})
        }
        if (!appDefinitionName.trim() || !roles.length
                || roles.some(function(r, i) { return roles.findIndex(function(other) { return other.name === r.name }) !== i })) {
            appDefinitionStatus = "请填写应用名称和至少一个角色，角色名称不能重复"
            return
        }
        const def = { name: appDefinitionName.trim(), roles: roles }
        const saved = projectDocumentController.createEditingApplicationDefinitionDraft(
            def, projectDocumentController.editingRevision)
        if (!saved || !saved.id) {
            appDefinitionStatus = "创建失败：" + projectDocumentController.lastError
            return
        }
        shellRoot.projectDirty = true
        appDefinitionStatus = "应用定义草稿已加入工程；实例创建在「模型实例」完成。"
        appDefinitionName = ""
        appRoleName = ""
        root.pendingRoles = []
        reloadApplicationDefinitions()
    }

    function normalizeMemberInput(member) {
        const m = Object.assign({}, member)
        if (m.defaultValue !== undefined) {
            const parsed = root.typedScalar(m.defaultValue, m.valueType)
            if (!parsed.ok) return null
            m.defaultValue = parsed.value
        }
        if (m.constraints) {
            const c = Object.assign({}, m.constraints)
            for (const key of ["minimum", "maximum"]) {
                if (c[key] === undefined) continue
                const parsed = root.typedScalar(c[key], m.valueType)
                if (!parsed.ok) return null
                c[key] = parsed.value
            }
            if (c.allowedValues) {
                const values = []
                for (const value of c.allowedValues) {
                    const parsed = root.typedScalar(value, m.valueType)
                    if (!parsed.ok) return null
                    values.push(parsed.value)
                }
                c.allowedValues = values
            }
            m.constraints = c
        }
        return m
    }
    function industrialTypeRequest() {
        const members = []
        if (root.objectParameterName.trim())
            members.push({ name:root.objectParameterName.trim(),category:"parameter",valueType:"number",configurable:true })
        if (root.objectMeasurementName.trim())
            members.push({ name:root.objectMeasurementName.trim(),category:"measurement",valueType:"number",configurable:false })
        for (const member of root.pendingMembers) {
            if (!member.name.trim()) {
                root.objectTypeStatus = "请填写每个成员的名称"
                return null
            }
            const m = root.normalizeMemberInput(member)
            if (!m) {
                root.objectTypeStatus = "成员「" + member.name + "」的默认值或约束不符合所选类型。"
                return null
            }
            m.name = member.name.trim()
            if (m.category === "measurement") m.configurable = false
            else if (m.configurable === undefined) m.configurable = true
            if (m.unit !== undefined) m.unit = String(m.unit).trim()
            members.push(m)
        }
        if (!root.objectTypeName.trim() ||
                (!members.length && root.objectTypeKind === "atomic" && !root.objectBaseTypeRef.id)
                || members.some(function(m, i) { return members.findIndex(function(other) { return other.name === m.name }) !== i })) {
            root.objectTypeStatus = "请填写类型名称；独立原子类型至少一个成员，成员名称不能重复"
            return null
        }
        const def = { name:root.objectTypeName.trim(),kind:root.objectTypeKind,members:members }
        if (root.objectBaseTypeRef.id) def.baseTypeRef = Object.assign({},root.objectBaseTypeRef)
        const parts = []
        for (const part of root.pendingParts) {
            const min = root.partCount(part.min)
            const max = part.max === null ? null : root.partCount(part.max)
            if (!String(part.name || "").trim() || !part.typeRef || !part.typeRef.id || !part.typeRef.version ||
                min === null || (part.max !== null && (max === null || max < min))) {
                root.objectTypeStatus = "请填写部件角色、精确类型版本及有效基数（或明确开放上限）。"
                return null
            }
            parts.push(Object.assign({},part,{name:String(part.name).trim(),min:min,max:max}))
        }
        if (parts.length || root.objectTypeKind === "composite") def.parts = parts
        if (root.objectTypeKind === "atomic" && parts.length) {
            root.objectTypeStatus = "原子对象不能拥有部件，请明确移除部件或选择组合对象。"
            return null
        }
        if (root.editingObjectTypeId) {
            def.id = root.editingObjectTypeId
            def.version = root.editingObjectTypeVersion
            const old = root.objectTypeDrafts[root.typeChoiceIndex(def.id, def.version)]
            if (old && old.description !== undefined) def.description = old.description
        }
        return def
    }
    function objectTypeErrorText(raw) {
        const code = String(raw || "").split(" [")[0]
        const errors = {
            "missing-part-type-version": "部件引用的准确对象类型版本不存在，请重新选择。",
            "missing-specialization-version": "专业化基础版本不存在，请重新选择。",
            "specialization-cycle": "专业化关系形成循环，不能提交。",
            "part-ownership-cycle": "组合拥有关系形成循环，不能提交。",
            "invalid-part-cardinality": "部件最少/最多数量不成立。",
            "inherited-role-semantics-widened": "继承部件只能收窄基数或选择明确的专业化类型，不能扩大或改换语义。",
            "inherited-member-semantics-changed": "继承成员的类型、分类、单位及语义必须保持，约束只能收窄。",
            "inherited-default-out-of-constraints": "收窄后的约束不接受原默认值，请提供符合约束的默认值。",
            "duplicate-effective-member-name": "生效成员名称重复，不能用新身份替换继承成员。",
            "duplicate-effective-role-name": "生效部件角色名称重复。",
            "duplicate-effective-element-id": "生效成员或角色身份冲突。",
            "unrelated-model-element-id": "继承成员或部件身份不能被无关类型复用。",
            "composite-type-requires-part": "组合对象必须具有至少一个生效部件角色。",
            "atomic-type-owns-parts": "原子对象不能拥有部件。",
            "OBJECT_TYPE_IN_USE_CREATE_NEW_VERSION": "该类型已被引用，结构变更需要建立新版本。",
            "OBJECT_TYPE_CONTRACT_INVALID": "类型或成员约束不符合正式模型定义，请核对输入。"
        }
        return errors[code] || String(raw || "定义校验未通过")
    }
    function previewIndustrialType() {
        if (!projectDocumentController || !root.shellRoot || !root.shellRoot.projectReady) return
        const def = root.industrialTypeRequest()
        root.objectTypePreview = ({})
        root.objectTypePreviewRevision = -1
        if (!def) return
        const rev = root.editingObjectTypeId ? root.editingObjectTypeRevision : projectDocumentController.editingRevision
        if (rev !== projectDocumentController.editingRevision) {
            root.objectTypeStatus = "该草稿编辑期间工程已变更，请重新选择当前类型后编辑。"
            return
        }
        const preview = root.editingObjectTypeId
            ? projectDocumentController.previewUpdatingObjectTypeDraft(root.editingObjectTypeId,
                root.editingObjectTypeVersion, def, rev)
            : projectDocumentController.previewEditingObjectTypeDraft(def, rev)
        if (!preview || !preview.id) {
            root.objectTypeStatus = "定义校验未通过：" + root.objectTypeErrorText(projectDocumentController.lastError)
            return
        }
        // Persist only the exact validated candidate. Editing any field requires
        // building a new preview; no unvalidated draft is written to authority.
        root.objectTypePreview = preview
        root.objectTypePreviewRevision = rev
        root.objectTypeStatus = "候选定义校验通过，请核对生效成员后提交。"
    }
    function createIndustrialType() {
        if (!projectDocumentController || !root.shellRoot || !root.shellRoot.projectReady) return
        if (!root.objectTypePreview.id) root.previewIndustrialType()
        const preview = root.objectTypePreview
        const rev = root.objectTypePreviewRevision
        if (!preview.id || rev < 0) return
        const update = root.editingObjectTypeId.length > 0
        const saved = update
            ? projectDocumentController.updateEditingObjectTypeDraft(root.editingObjectTypeId, root.editingObjectTypeVersion, preview, rev)
            : projectDocumentController.createEditingObjectTypeDraft(preview, rev)
        if (!saved || !saved.id) {
            root.objectTypeStatus = "提交失败：" + root.objectTypeErrorText(projectDocumentController.lastError)
            return
        }
        root.shellRoot.projectDirty = true
        root.resetIndustrialTypeEditor()
        root.objectTypeStatus = "类型草稿已提交。保存工程后持久化，可在「模型实例」中创建具体对象。"
        root.reloadObjectTypes()
    }
    function applyIndustrialTypeHistory(redo) {
        if (!projectDocumentController || !root.shellRoot || !root.shellRoot.projectReady) return
        const rev = projectDocumentController.editingRevision
        const ok = redo ? projectDocumentController.redoEditingObjectTypeDraft(rev)
                        : projectDocumentController.undoEditingObjectTypeDraft(rev)
        if (!ok) {
            root.objectTypeStatus = "无法执行：" + projectDocumentController.lastError
            return
        }
        root.shellRoot.projectDirty = true
        root.resetIndustrialTypeEditor()
        root.reloadObjectTypes()
        root.objectTypeStatus = redo ? "已重做对象类型变更" : "已撤销对象类型变更"
    }
    property var draft: ({})
    property string selectedId: ""
    property int dragFromIndex: -1
    // #1177 GUI 打磨：类型编辑「未保存」即时反馈——以 draft 的 JSON 快照判定是否有未落盘改动，
    // 加载/新建/保存后刷新快照；任意字段编辑使 draft 变化即触发（与预览缩略同源实时）。
    property string savedSnapshot: "{}"
    readonly property bool draftDirty: JSON.stringify(root.draft || {}) !== root.savedSnapshot
    // #1177 GUI 打磨：类型编辑影响提示——编辑已有类型时，统计其当前画布实例数，提示保存后的影响范围（与 canvas 同源）。
    readonly property int editImpactCount: (function () {
        if (!root.selectedId || typeof root.shellRoot === "undefined" || !root.shellRoot) return 0
        const lw = typeof root.shellRoot.projectModelInstances === "function"
            ? root.shellRoot.projectModelInstances() : []
        let n = 0
        for (let i = 0; i < lw.length; ++i)
            if ((lw[i].componentType || lw[i].assetId || "") === root.selectedId) n++
        return n
    })()
    // 由壳注入：用于「类型→实例实时联动」（把选中类型广播为壳级 selectedComponentType）。
    property var shellRoot: null
    // 业务模式：industrial=模型工作区工业对象类型；presentation=画面工作区可复用表现类型。
    property string domain: "industrial"
    readonly property bool presentationMode: domain === "presentation"

    function refreshTypes() {
        if (typeof projectDocumentController === "undefined" || !projectDocumentController) { root.types = []; return }
        const cat = projectDocumentController.userComponentCatalog()
        root.types = cat.components || []
    }

    function newDraft() {
        root.selectedId = ""
        root.draft = {
            id: "", name: "", type: "CustomComponent", category: "用户组件",
            defaultWidth: 160, defaultHeight: 100, description: "",
            editableProperties: [], bindingModels: [], version: "1.0.0"
        }
        root.savedSnapshot = JSON.stringify(root.draft)
    }

    function selectType(id) {
        for (let i = 0; i < root.types.length; ++i) {
            if (root.types[i].id === id) {
                const t = root.types[i]
                root.selectedId = id
                // #1177 GUI 打磨：把选中类型广播为壳级选中类型，使 modelInstances（where-used 分组）/ canvas（实例）实时高亮。
                if (typeof root.shellRoot !== "undefined" && root.shellRoot) root.shellRoot.selectedComponentType = id
                root.draft = {
                    id: t.id, name: t.name || "", type: t.type || "CustomComponent",
                    category: t.category || "用户组件",
                    defaultWidth: t.defaultWidth || 160, defaultHeight: t.defaultHeight || 100,
                    description: t.description || "", version: t.version || "1.0.0",
                    editableProperties: (t.editableProperties || []).map(function (p) {
                        return { id: p.id, defaultValue: p.defaultValue !== undefined ? String(p.defaultValue) : "" }
                    }),
                    bindingModels: (t.bindingModels || []).map(function (b) {
                        return { sourceRef: b.sourceRef || "", targetProperty: b.targetProperty || "" }
                    })
                }
                root.savedSnapshot = JSON.stringify(root.draft)
                return
            }
        }
    }

    function deleteType(id) {
        if (typeof projectDocumentController === "undefined" || !projectDocumentController) return
        projectDocumentController.removeUserComponentType(id)
        if (root.selectedId === id) root.newDraft()
        root.refreshTypes()
    }

    // #1177 模型创作 UI 打磨：拖拽排序——把第 from 个类型移动到第 to 个位置（经控制器重排内存权威）。
    function reorderTypes(from, to) {
        if (from < 0 || to < 0 || from === to) return
        if (typeof projectDocumentController === "undefined" || !projectDocumentController) return
        projectDocumentController.reorderUserComponentTypes(from, to)
        root.refreshTypes()
    }

    function addPropRow() {
        const d = root.draft
        d.editableProperties = d.editableProperties.concat([{ id: "", defaultValue: "" }])
        root.draft = d
    }
    function removePropRow(i) {
        const d = root.draft
        d.editableProperties.splice(i, 1)
        root.draft = d
    }
    function addBindingRow() {
        const d = root.draft
        d.bindingModels = d.bindingModels.concat([{ sourceRef: "", targetProperty: "" }])
        root.draft = d
    }
    function removeBindingRow(i) {
        const d = root.draft
        d.bindingModels.splice(i, 1)
        root.draft = d
    }

    function saveDraft() {
        if (typeof projectDocumentController === "undefined" || !projectDocumentController) return
        const d = root.draft
        if (!d.id || !d.id.trim()) { root.statusText = "类型 id 不能为空"; return }
        if (/\s/.test(d.id)) { root.statusText = "类型 id 不能含空格"; return }
        if (!d.name || !d.name.trim()) { root.statusText = "显示名不能为空"; return }
        const props = {}
        for (let i = 0; i < d.editableProperties.length; ++i) {
            const p = d.editableProperties[i]
            if (p.id && p.id.trim()) props[p.id.trim()] = p.defaultValue
        }
        const def = {
            id: d.id.trim(),
            // #1177 模型创作 UI 打磨：本工程用户定义类型的「类型标识」即其唯一 id，使画布实例能按类型溯源
            // （componentType=id）并支持「类型→实例」跳转与重载时按类型重算继承。
            type: (d.id || "").trim(),
            name: d.name || d.id.trim(),
            category: d.category || "用户组件",
            description: d.description || "",
            defaultWidth: d.defaultWidth ? parseInt(d.defaultWidth) : 160,
            defaultHeight: d.defaultHeight ? parseInt(d.defaultHeight) : 100,
            defaultProperties: props,
            bindingModels: d.bindingModels.filter(function (b) {
                return b.sourceRef && b.sourceRef.trim() && b.targetProperty && b.targetProperty.trim()
            }).map(function (b) {
                return { sourceRef: b.sourceRef.trim(), targetProperty: b.targetProperty.trim() }
            })
        }
        const ok = projectDocumentController.saveUserComponentType(def)
        root.statusText = ok ? ("已保存类型 " + def.id + "（实例将继承其默认）") : ("保存失败：" + (projectDocumentController.lastError || ""))
        root.refreshTypes()
        root.selectedId = def.id
        // #1177 GUI 打磨：保存成功后刷新快照，清除「未保存」标识。
        if (ok) root.savedSnapshot = JSON.stringify(root.draft)
    }

    // #1177 F-11：跨页导航请求的目标表单分区（objectType|applicationDefinition）。
    // 进入页面/属性变化时滚动到对应表单并聚焦首个输入，不让用户寻找入口或依赖隐藏快捷方式。
    property string requestedSection: ""
    function applyRequestedSection() {
        if (root.presentationMode) return
        if (root.requestedSection === "objectType") {
            editorFlick.contentY = Math.max(0, objectTypeCard.mapToItem(editorCol, 0, 0).y - 14)
            objectTypeNameField.forceActiveFocus()
        } else if (root.requestedSection === "applicationDefinition") {
            editorFlick.contentY = Math.max(0, appDefCard.mapToItem(editorCol, 0, 0).y - 14)
            if (root.objectTypeDrafts.length === 0) {
                appDefinitionStatus = "请先建立至少一个工业对象类型草稿（角色必须引用对象类型 id+version）。"
            }
            appDefinitionNameField.forceActiveFocus()
        }
    }
    Connections {
        target: root.shellRoot
        enabled: !!root.shellRoot
        function onPendingModelSectionChanged() {
            root.requestedSection = String(root.shellRoot.pendingModelSection || "")
            root.applyRequestedSection()
        }
    }
    Component.onCompleted: {
        root.refreshTypes(); root.reloadObjectTypes(); root.reloadApplicationDefinitions(); root.syncInspector()
        if (root.shellRoot) root.requestedSection = String(root.shellRoot.pendingModelSection || "")
        root.applyRequestedSection()
    }
    Connections {
        target: projectDocumentController
        function onUserComponentsChanged() { root.refreshTypes() }
        function onEditingDocumentChanged() { root.reloadObjectTypes(); root.reloadApplicationDefinitions() }
        function onEditingRevisionChanged() { root.reloadApplicationDefinitions() }
    }
    // 工程身份变化必须丢弃上一工程的未提交草稿；普通成员编辑只刷新集合，不清输入。
    property string loadedProjectId: ""
    Connections {
        target: root.shellRoot
        enabled: !!root.shellRoot
        function onCurrentProjectChanged() {
            const pid = root.shellRoot.currentProject ? String(root.shellRoot.currentProject.projectId || "") : ""
            if (pid === root.loadedProjectId) return
            root.loadedProjectId = pid
            root.newDraft()
            root.resetIndustrialTypeEditor()
            root.pendingRoles = []
            root.objectTypeStatus = ""
            root.appDefinitionName = ""
            root.appRoleName = ""
            root.appRoleMin = 1
            root.appRoleMax = 2
            root.appDefinitionStatus = ""
            root.selectedAppTypeId = ""
            root.selectedAppTypeVersion = ""
            root.selectedAppTypeIndex = -1
            root.reloadObjectTypes()
            root.reloadApplicationDefinitions()
        }
    }

    property string statusText: "定义可复用类型：一次定义默认属性与绑定，画布实例自动继承（差异化闭环·定义端）。"

    // 定义工作区按业务模式投影真实身份；表现定义归画面、工业对象类型归模型。
    function syncInspector() {
        if (!shellRoot || typeof shellRoot.setContextSelection !== "function") return
        if (root.presentationMode) {
            shellRoot.setContextSelection("表现类型定义", [
                { label: "编辑身份", value: root.selectedId || "未选择类型" },
                { label: "所属工作区", value: "画面" },
                { label: "边界", value: "定义只写本地工程；实例继承与版本影响在画面工作区查看。" }
            ])
            return
        }
        shellRoot.setContextSelection("工业对象类型定义", [
            { label: "类型草稿数", value: String(root.objectTypeDrafts.length) },
            { label: "所属工作区", value: "模型" },
            { label: "边界", value: "定义只写本地工程；不自动产生实例、绑定或现场数据。" }
        ])
    }
    onDomainChanged: root.syncInspector()

    RowLayout {
        anchors.fill: parent
        spacing: 0

        // 左：表现类型列表（仅画面工作区）
        Rectangle {
            visible: root.presentationMode
            Layout.preferredWidth: 280
            Layout.fillHeight: true
            color: root.panelColor
            border.width: 1; border.color: root.borderColor

            ColumnLayout {
                anchors.fill: parent
                spacing: 6
                Item { Layout.fillWidth: true; Layout.preferredHeight: 8 }
                RowLayout {
                    Layout.fillWidth: true; Layout.leftMargin: 10; Layout.rightMargin: 10
                    Text { text: "可复用类型"; color: root.inkColor; font.bold: true; font.family: HyTokens.fontFamily; font.pixelSize: 14 }
                    Item { Layout.fillWidth: true }
                    Button {
                        text: "新建"
                        font.family: HyTokens.fontFamily
                        onClicked: root.newDraft()
                    }
                }
                ListView {
                    Layout.fillWidth: true; Layout.fillHeight: true
                    Layout.leftMargin: 8; Layout.rightMargin: 8
                    model: root.types
                    spacing: 4
                    clip: true
                    delegate: Rectangle {
                        required property var modelData
                        required property int index
                        width: ListView.view.width
                        implicitHeight: 46
                        radius: 6
                        color: (modelData.id === root.selectedId) ? HyTokens.selectionBackground : root.panelAltColor
                        border.width: 1; border.color: root.borderColor
                        opacity: ma.drag.active ? 0.6 : 1.0
                        z: ma.drag.active ? 10 : 0
                        Drag.active: ma.drag.active
                        Drag.hotSpot.x: width / 2
                        Drag.hotSpot.y: height / 2
                        MouseArea {
                            id: ma
                            anchors.fill: parent
                            drag.axis: Drag.YAxis
                            drag.threshold: 8
                            onPressed: root.dragFromIndex = index
                            onClicked: { if (!ma.drag.active) root.selectType(modelData.id) }
                        }
                        // #1177 模型创作 UI 打磨：拖拽到另一条目即重排（经控制器内存权威）。
                        DropArea {
                            anchors.fill: parent
                            onEntered: {
                                if (root.dragFromIndex >= 0 && root.dragFromIndex !== index)
                                    root.reorderTypes(root.dragFromIndex, index)
                            }
                        }
                        RowLayout {
                            anchors.fill: parent; anchors.leftMargin: 8; anchors.rightMargin: 6
                            Column {
                                Layout.fillWidth: true
                                Text { text: modelData.name || modelData.id; color: root.inkColor; font.family: HyTokens.fontFamily; font.pixelSize: 12 }
                                Text {
                                    text: (modelData.category || "") + " · v" + (modelData.version || "1.0.0") + " · " + ((modelData.bindingModels || []).length) + " 默认绑定"
                                    color: root.mutedColor; font.family: HyTokens.fontFamily; font.pixelSize: 10
                                }
                            }
                            Button {
                                text: "删"
                                font.family: HyTokens.fontFamily; font.pixelSize: 10
                                onClicked: root.deleteType(modelData.id)
                            }
                        }
                    }
                }
                RowLayout {
                    Layout.fillWidth: true; Layout.leftMargin: 8; Layout.rightMargin: 8; Layout.bottomMargin: 8
                    Button { text: "导出 JSON"; font.family: HyTokens.fontFamily; onClicked: root.doExport() }
                    Button { text: "导入 JSON"; font.family: HyTokens.fontFamily; onClicked: { root.ioText = ""; root.ioMode = "import" } }
                }
            }
        }

        // 右：编辑器
        Rectangle {
            Layout.fillWidth: true; Layout.fillHeight: true
            color: root.panelAltColor

            Flickable {
                id: editorFlick
                anchors.fill: parent
                anchors.margins: 14
                contentHeight: editorCol.implicitHeight
                ScrollBar.vertical: ScrollBar { active: true }
                ColumnLayout {
                    id: editorCol
                    width: parent.width
                    spacing: 10

                    RowLayout {
                        visible: root.presentationMode
                        Layout.fillWidth: true
                        Text { text: root.selectedId ? ("编辑类型：" + root.selectedId) : "新建可复用类型"; color: root.inkColor; font.bold: true; font.family: HyTokens.fontFamily; font.pixelSize: 15 }
                        Item { Layout.fillWidth: true }
                        // #1177 GUI 打磨：类型编辑「未保存」即时反馈（与预览缩略同源实时）。
                        Rectangle {
                            visible: root.draftDirty
                            Layout.preferredWidth: 76; Layout.preferredHeight: 22; radius: 11
                            color: HyTokens.selectionBackground; border.width: 1; border.color: root.dangerColor
                            Label { anchors.centerIn: parent; text: "● 未保存"; color: root.dangerColor; font.family: HyTokens.fontFamily; font.pixelSize: 10 }
                        }
                    }

                    Rectangle {
                        id: objectTypeCard
                        visible: !root.presentationMode
                        Layout.fillWidth: true
                        implicitHeight: objectTypeCol.implicitHeight + 20
                        radius: 8
                        color: root.panelColor
                        border.color: root.borderColor
                        ColumnLayout {
                            id: objectTypeCol
                            anchors { left: parent.left; right: parent.right; top: parent.top; margins: 10 }
                            spacing: 6
                            Text { text: "工业对象类型（工程草稿）"; color: root.inkColor; font.bold: true; font.pixelSize: 14 }
                            Text {
                                Layout.fillWidth: true
                                text: "对象定义与图元资产分离。描述可配置参数和测量属性后，在「模型实例」中创建具体对象；不会自动产生现场数据或监控画面。"
                                color: root.mutedColor; wrapMode: Text.WordWrap; font.pixelSize: 11
                            }
                            RowLayout {
                                Layout.fillWidth: true
                                TextField {
                                    id: objectTypeNameField
                                    Layout.fillWidth: true
                                    placeholderText: "对象类型，如：离心泵"
                                    text: root.objectTypeName
                                    onTextEdited: root.objectTypeName = text
                                }
                                TextField {
                                    Layout.fillWidth: true
                                    placeholderText: "参数（可选）"
                                    text: root.objectParameterName
                                    onTextEdited: root.objectParameterName = text
                                }
                                TextField {
                                    Layout.fillWidth: true
                                    placeholderText: "测量属性（可选）"
                                    text: root.objectMeasurementName
                                    onTextEdited: root.objectMeasurementName = text
                                }
                                Button {
                                    text: root.editingObjectTypeId ? "提交编辑" : "建立类型草稿"
                                    enabled: !!root.shellRoot && root.shellRoot.projectReady
                                    onClicked: root.createIndustrialType()
                                }
                            }
                            RowLayout {
                                Layout.fillWidth: true
                                Label { text: "结构"; color: root.inkColor }
                                ComboBox {
                                    objectName: "objectTypeKindCombo"
                                    Layout.preferredWidth: 130
                                    model: [{label:"原子",key:"atomic"},{label:"组合",key:"composite"}]
                                    textRole: "label"
                                    currentIndex: root.objectTypeKind === "composite" ? 1 : 0
                                    onActivated: function(i) { root.objectTypeKind = model[i].key }
                                }
                                Label { text: "专业化基础"; color: root.inkColor }
                                ComboBox {
                                    objectName: "objectBaseTypeCombo"
                                    Layout.fillWidth: true
                                    model: [{label:"无（独立定义）",id:"",version:""}].concat(root.objectTypeRefChoices())
                                    textRole: "label"
                                    currentIndex: root.objectRefIndex(model,root.objectBaseTypeRef)
                                    onActivated: function(i) {
                                        root.objectBaseTypeRef = model[i].id ? {id:model[i].id,version:model[i].version} : ({})
                                    }
                                }
                            }
                            RowLayout {
                                Layout.fillWidth: true
                                Label { text: "部件角色及基数"; color: root.inkColor; font.bold: true }
                                Item { Layout.fillWidth: true }
                                Button {
                                    objectName: "addObjectPartRole"
                                    text: "＋ 部件"
                                    enabled: root.objectTypeKind === "composite" && root.objectTypeRefChoices().length > 0
                                    onClicked: root.addPartRole()
                                }
                            }
                            RowLayout {
                                visible: root.inheritedParts.length > 0
                                Layout.fillWidth: true
                                ComboBox {
                                    id: inheritedPartChoice
                                    Layout.fillWidth: true
                                    model: root.inheritedParts.map(function(p){ return p.name + " · " + root.objectRefLabel(p.typeRef) })
                                }
                                Button {
                                    text: "收窄继承部件"
                                    enabled: inheritedPartChoice.currentIndex >= 0
                                    onClicked: root.addInheritedPart(inheritedPartChoice.currentIndex)
                                }
                            }
                            Repeater {
                                model: root.pendingParts.length
                                delegate: ColumnLayout {
                                    id: partEditor
                                    required property int index
                                    readonly property var part: root.pendingParts[index] || ({})
                                    Layout.fillWidth: true
                                    RowLayout {
                                        Layout.fillWidth: true
                                        TextField {
                                            Layout.fillWidth: true
                                            placeholderText: "部件角色"
                                            text: partEditor.part.name || ""
                                            onTextEdited: root.updatePartRole(partEditor.index,{name:text})
                                        }
                                        ComboBox {
                                            Layout.fillWidth: true
                                            model: root.objectTypeRefChoices()
                                            textRole: "label"
                                            currentIndex: root.objectRefIndex(model,partEditor.part.typeRef)
                                            onActivated: function(i) {
                                                root.updatePartRole(partEditor.index,{typeRef:{id:model[i].id,version:model[i].version}})
                                            }
                                        }
                                        ToolButton { text: "移除"; onClicked: root.removePartRole(partEditor.index) }
                                    }
                                    RowLayout {
                                        Layout.fillWidth: true
                                        Label { text: "最少数量"; color: root.mutedColor }
                                        TextField {
                                            Layout.preferredWidth: 90
                                            text: root.scalarText(partEditor.part.min)
                                            onTextEdited: root.updatePartRole(partEditor.index,{min:text})
                                        }
                                        Label { text: "最多数量"; color: root.mutedColor }
                                        TextField {
                                            Layout.preferredWidth: 90
                                            enabled: partEditor.part.max !== null
                                            text: root.scalarText(partEditor.part.max)
                                            onTextEdited: root.updatePartRole(partEditor.index,{max:text})
                                        }
                                        CheckBox {
                                            text: "开放上限"
                                            checked: partEditor.part.max === null
                                            onToggled: root.updatePartRole(partEditor.index,{
                                                max:checked ? null : Math.max(1,root.partCount(partEditor.part.min) || 0)})
                                        }
                                        Item { Layout.fillWidth: true }
                                    }
                                }
                            }
                            Text {
                                Layout.fillWidth: true
                                visible: root.objectTypeKind === "composite" || !!root.objectBaseTypeRef.id
                                text: "仅编辑结构草稿；有效成员来自专业化关系，部件成员不会自动提升。组合/专业化实例化在下一阶段开放。"
                                color: root.mutedColor; wrapMode: Text.WordWrap; font.pixelSize: 11
                            }
                            RowLayout {
                                Layout.fillWidth: true
                                Label { text: "自定义成员"; color: root.inkColor; font.bold: true }
                                Item { Layout.fillWidth: true }
                                Button { text: "＋ 添加成员"; onClicked: root.addMember() }
                                Button { text: "预览"; onClicked: root.previewIndustrialType() }
                                Button {
                                    text: "撤销"
                                    enabled: projectDocumentController && projectDocumentController.editingRevision >= 0
                                        && projectDocumentController.canUndoEditingObjectTypeDraft()
                                    onClicked: root.applyIndustrialTypeHistory(false)
                                }
                                Button {
                                    text: "重做"
                                    enabled: projectDocumentController && projectDocumentController.editingRevision >= 0
                                        && projectDocumentController.canRedoEditingObjectTypeDraft()
                                    onClicked: root.applyIndustrialTypeHistory(true)
                                }
                                Button { text: "新建"; onClicked: root.resetIndustrialTypeEditor() }
                            }
                            RowLayout {
                                visible: root.inheritedMembers.length > 0
                                Layout.fillWidth: true
                                ComboBox {
                                    id: inheritedMemberChoice
                                    Layout.fillWidth: true
                                    model: root.inheritedMembers.map(function(m){ return m.name + " · " + m.valueType })
                                }
                                Button {
                                    text: "收窄继承成员"
                                    enabled: inheritedMemberChoice.currentIndex >= 0
                                    onClicked: root.addInheritedMember(inheritedMemberChoice.currentIndex)
                                }
                            }
                            Repeater {
                                model: root.pendingMembers.length
                                delegate: ColumnLayout {
                                    id: memberEditor
                                    required property int index
                                    readonly property var member: root.pendingMembers[index] || ({})
                                    Layout.fillWidth: true
                                    RowLayout {
                                        Layout.fillWidth: true
                                    TextField {
                                        Layout.fillWidth: true
                                        placeholderText: "成员名称"
                                        text: memberEditor.member.name || ""
                                        onTextEdited: root.updateMember(memberEditor.index, "name", text)
                                    }
                                    ComboBox {
                                        Layout.preferredWidth: 106
                                        model: [{label:"参数",key:"parameter"},{label:"配置",key:"configuration"},{label:"测量",key:"measurement"}]
                                        textRole: "label"
                                        currentIndex: model.findIndex(function(v) { return v.key === memberEditor.member.category })
                                        onActivated: function(i) { root.updateMember(memberEditor.index,"category",model[i].key) }
                                    }
                                    ComboBox {
                                        Layout.preferredWidth: 100
                                        model: [{label:"数值",key:"number"},{label:"整数",key:"integer"},{label:"布尔",key:"boolean"},{label:"文本",key:"string"}]
                                        textRole: "label"
                                        currentIndex: model.findIndex(function(v) { return v.key === memberEditor.member.valueType })
                                        onActivated: function(i) { root.setMemberValueType(memberEditor.index,model[i].key) }
                                    }
                                    TextField {
                                        Layout.preferredWidth: 82
                                        placeholderText: "单位"
                                        text: memberEditor.member.unit || ""
                                        onTextEdited: root.updateMember(memberEditor.index,"unit",text)
                                    }
                                    ToolButton { text: "移除"; onClicked: root.removeMember(memberEditor.index) }
                                    }
                                    RowLayout {
                                        Layout.fillWidth: true
                                        CheckBox {
                                            text: "默认值"
                                            checked: memberEditor.member.defaultValue !== undefined
                                            onToggled: root.setMemberDefaultEnabled(memberEditor.index, checked)
                                        }
                                        TextField {
                                            Layout.fillWidth: true
                                            enabled: memberEditor.member.defaultValue !== undefined
                                            placeholderText: memberEditor.member.valueType === "boolean" ? "true / false" : "输入默认值"
                                            text: root.scalarText(memberEditor.member.defaultValue)
                                            onTextEdited: if (enabled) root.setMemberDefault(memberEditor.index, text)
                                        }
                                        TextField {
                                            Layout.preferredWidth: 110
                                            placeholderText: "最小值"
                                            visible: memberEditor.member.valueType === "number" || memberEditor.member.valueType === "integer"
                                            text: root.scalarText((memberEditor.member.constraints || {}).minimum)
                                            onTextEdited: root.setMemberBound(memberEditor.index, "minimum", text)
                                        }
                                        TextField {
                                            Layout.preferredWidth: 110
                                            placeholderText: "最大值"
                                            visible: memberEditor.member.valueType === "number" || memberEditor.member.valueType === "integer"
                                            text: root.scalarText((memberEditor.member.constraints || {}).maximum)
                                            onTextEdited: root.setMemberBound(memberEditor.index, "maximum", text)
                                        }
                                        CheckBox {
                                            text: "必填"
                                            checked: !!memberEditor.member.required
                                            onToggled: root.updateMember(memberEditor.index, "required", checked)
                                        }
                                    }
                                    RowLayout {
                                        Layout.fillWidth: true
                                        Label { text: "允许值（空表示不限）"; color: root.mutedColor }
                                        Item { Layout.fillWidth: true }
                                        Button { text: "＋ 允许值"; onClicked: root.addAllowedValue(memberEditor.index) }
                                    }
                                    Repeater {
                                        model: ((memberEditor.member.constraints || {}).allowedValues || []).length
                                        delegate: RowLayout {
                                            id: allowedEditor
                                            required property int index
                                            Layout.fillWidth: true
                                            TextField {
                                                Layout.fillWidth: true
                                                placeholderText: memberEditor.member.valueType === "boolean" ? "true / false" : "输入允许值"
                                                text: root.scalarText(((memberEditor.member.constraints || {}).allowedValues || [])[allowedEditor.index])
                                                onTextEdited: root.changeAllowedValue(memberEditor.index, allowedEditor.index, text, "edit")
                                            }
                                            ToolButton {
                                                text: "移除"
                                                onClicked: root.changeAllowedValue(memberEditor.index, allowedEditor.index, "", "remove")
                                            }
                                        }
                                    }
                                }
                            }
                            Text {
                                Layout.fillWidth: true
                                text: root.objectTypeStatus
                                visible: root.objectTypeStatus.length > 0
                                color: root.mutedColor; wrapMode: Text.WordWrap; font.pixelSize: 11
                            }
                            ColumnLayout {
                                visible: !!root.objectTypePreview.id
                                Layout.fillWidth: true
                                Text {
                                    text: "生效定义预览：" + String(root.objectTypePreview.name || "")
                                    color: root.inkColor; font.bold: true
                                }
                                Repeater {
                                    model: (root.objectTypePreview.effectiveDefinition || {}).members || root.objectTypePreview.members || []
                                    delegate: Text {
                                        required property var modelData
                                        Layout.fillWidth: true
                                        wrapMode: Text.WordWrap
                                        text: modelData.name + " · " + modelData.valueType
                                            + (modelData.unit ? " · " + modelData.unit : "")
                                            + (modelData.defaultValue !== undefined ? " · 默认 " + modelData.defaultValue : "")
                                            + (modelData.constraints && modelData.constraints.minimum !== undefined ? " · 最小 " + modelData.constraints.minimum : "")
                                            + (modelData.constraints && modelData.constraints.maximum !== undefined ? " · 最大 " + modelData.constraints.maximum : "")
                                            + (modelData.constraints && modelData.constraints.allowedValues ? " · 允许值 " + modelData.constraints.allowedValues.join(" / ") : "")
                                        color: root.inkColor
                                    }
                                }
                                Repeater {
                                    model: (root.objectTypePreview.effectiveDefinition || {}).parts || []
                                    delegate: Text {
                                        required property var modelData
                                        Layout.fillWidth: true
                                        wrapMode: Text.WordWrap
                                        text: "部件：" + modelData.name + " · " + root.objectRefLabel(modelData.typeRef)
                                            + " · 基数 " + modelData.min + "–" + (modelData.max === null ? "不限" : modelData.max)
                                        color: root.inkColor
                                    }
                                }
                            }
                            Repeater {
                                model: root.objectTypeDrafts
                                delegate: RowLayout {
                                    required property var modelData
                                    Layout.fillWidth: true
                                    Text {
                                        Layout.fillWidth: true
                                        wrapMode: Text.WordWrap
                                        text: "· " + modelData.name + " · v" + modelData.version +
                                              " · " + (modelData.kind === "composite" ? "组合" : "原子") +
                                              (modelData.baseTypeRef ? " · 专业化" : "") + " · 草稿（不可发布）"
                                        color: root.inkColor; font.pixelSize: 11
                                    }
                                    Button { text: "编辑"; onClicked: root.editIndustrialType(modelData) }
                                }
                            }
                        }
                    }

                    Rectangle {
                        id: appDefCard
                        visible: !root.presentationMode
                        Layout.fillWidth: true
                        implicitHeight: appDefCol.implicitHeight + 20
                        radius: 8
                        color: root.panelColor
                        border.color: root.borderColor
                        ColumnLayout {
                            id: appDefCol
                            anchors { left: parent.left; right: parent.right; top: parent.top; margins: 10 }
                            spacing: 6
                            Text { text: "工业应用定义（工程草稿）"; color: root.inkColor; font.bold: true; font.pixelSize: 14 }
                            Text {
                                Layout.fillWidth: true
                                text: "角色必须引用一个已建立的对象类型草稿 (id+version)；这里只生成定义，应用实例与角色分配在「模型实例」完成。"
                                color: root.mutedColor; wrapMode: Text.WordWrap; font.pixelSize: 11
                            }
                            RowLayout {
                                Layout.fillWidth: true
                                TextField {
                                    id: appDefinitionNameField
                                    Layout.fillWidth: true
                                    placeholderText: "应用定义名称，如：泵组监控"
                                    text: root.appDefinitionName
                                    onTextEdited: root.appDefinitionName = text
                                }
                                TextField {
                                    Layout.fillWidth: true
                                    placeholderText: "角色名，如：主泵"
                                    text: root.appRoleName
                                    onTextEdited: root.appRoleName = text
                                }
                                ComboBox {
                                    Layout.preferredWidth: 180
                                    model: root.objectTypeDrafts.map(function (t) { return (t.name || t.id) + " · " + t.version })
                                    enabled: root.objectTypeDrafts.length > 0
                                    currentIndex: root.selectedAppTypeIndex
                                    onActivated: function (index) {
                                        const t = root.objectTypeDrafts[index]
                                        root.selectedAppTypeIndex = index
                                        root.selectedAppTypeId = t ? t.id : ""
                                        root.selectedAppTypeVersion = t ? t.version : ""
                                    }
                                }
                                SpinBox { from: 1; to: 64; value: root.appRoleMin; onValueModified: root.appRoleMin = value }
                                SpinBox { from: 1; to: 64; value: root.appRoleMax; onValueModified: root.appRoleMax = value }
                                Button {
                                    text: "建立应用定义草稿"
                                    enabled: root.objectTypeDrafts.length > 0
                                    onClicked: root.createApplicationDefinition()
                                }
                            }
                            RowLayout {
                                Layout.fillWidth: true
                                Label { text: "应用角色"; color: root.inkColor; font.bold: true }
                                Item { Layout.fillWidth: true }
                                Button { text: "＋ 添加角色"; enabled: root.objectTypeDrafts.length > 0; onClicked: root.addRole() }
                            }
                            RowLayout {
                                Layout.fillWidth: true
                                visible: root.objectTypeDrafts.length === 0
                                Text {
                                    Layout.fillWidth: true
                                    text: "尚无对象类型：应用角色的类型引用需要先建立对象类型草稿。"
                                    color: root.mutedColor; wrapMode: Text.WordWrap; font.pixelSize: 11
                                }
                                Button { text: "回到对象类型表单"; onClicked: { root.requestedSection = "objectType"; root.applyRequestedSection() } }
                            }
                            Repeater {
                                model: root.pendingRoles.length
                                delegate: ColumnLayout {
                                    id: roleEditor
                                    required property int index
                                    readonly property var role: root.pendingRoles[index] || ({})
                                    Layout.fillWidth: true
                                    RowLayout {
                                        Layout.fillWidth: true
                                        TextField {
                                            Layout.fillWidth: true
                                            placeholderText: "角色名称"
                                            text: roleEditor.role.name || ""
                                            onTextEdited: root.updateRole(roleEditor.index,{name:text})
                                        }
                                        ComboBox {
                                            Layout.fillWidth: true
                                            model: root.objectTypeDrafts.map(function(t) { return (t.name || t.id) + " · " + t.version })
                                            currentIndex: root.typeChoiceIndex(roleEditor.role.typeId,roleEditor.role.version)
                                            onActivated: function(i) {
                                                const t = root.objectTypeDrafts[i]
                                                if (t) root.updateRole(roleEditor.index,{typeId:t.id,version:t.version})
                                            }
                                        }
                                        ToolButton { text:"移除"; onClicked: root.removeRole(roleEditor.index) }
                                    }
                                    RowLayout {
                                        Label { text:"最少对象" }
                                        SpinBox { from:0; to:64; value:roleEditor.role.min || 0; onValueModified:root.updateRole(roleEditor.index,{min:value}) }
                                        Label { text:"最多对象" }
                                        SpinBox { from:1; to:64; value:roleEditor.role.max || 1; onValueModified:root.updateRole(roleEditor.index,{max:value}) }
                                    }
                                }
                            }
                            Text {
                                Layout.fillWidth: true
                                text: root.appDefinitionStatus
                                visible: root.appDefinitionStatus.length > 0
                                color: root.mutedColor; wrapMode: Text.WordWrap; font.pixelSize: 11
                            }
                            Text {
                                Layout.fillWidth: true; visible: root.objectTypeDrafts.length === 0
                                text: "尚无对象类型草稿：请先建立工业对象类型。"
                                color: root.mutedColor; font.pixelSize: 11
                            }
                            Repeater {
                                model: root.applicationDefinitions
                                delegate: Text {
                                    required property var modelData
                                    Layout.fillWidth: true
                                    text: "· " + (modelData.name || modelData.id) + " · v" + (modelData.version || "1.0.0")
                                        + " · " + ((modelData.roles || []).length) + " 角色（草稿）"
                                    color: root.inkColor; font.pixelSize: 11
                                }
                            }
                        }
                    }

                    // #1177 GUI 打磨：类型预览缩略——以迷你构件呈现该类型的默认继承（属性/绑定），
                    // 让「定义端」所见即「实例端」所得，强化差异化闭环的"定义→实例"直觉。
                    Rectangle {
                        visible: root.presentationMode
                        Layout.fillWidth: true
                        radius: 8
                        color: root.panelAltColor
                        border.width: 1; border.color: root.borderColor
                        implicitHeight: previewCol.implicitHeight + 20
                        ColumnLayout {
                            id: previewCol
                            anchors { left: parent.left; right: parent.right; top: parent.top; margins: 10 }
                            spacing: 6
                            RowLayout {
                                Layout.fillWidth: true
                                Text { text: (root.draft.name || root.draft.id || "（未命名类型）"); color: root.inkColor; font.bold: true; font.family: HyTokens.fontFamily; font.pixelSize: 13 }
                                Rectangle {
                                    Layout.preferredWidth: 60; Layout.preferredHeight: 18; radius: 9
                                    color: HyTokens.selectionBackground; border.width: 1; border.color: root.successColor
                                    Label { anchors.centerIn: parent; text: "v" + (root.draft.version || "1.0.0"); color: root.successColor; font.family: HyTokens.fontFamily; font.pixelSize: 10 }
                                }
                                Item { Layout.fillWidth: true }
                                Text { text: ((root.draft.bindingModels || []).length) + " 默认绑定 · " + ((root.draft.editableProperties || []).length) + " 默认属性"; color: root.mutedColor; font.family: HyTokens.fontFamily; font.pixelSize: 10 }
                            }
                            Flow {
                                Layout.fillWidth: true
                                spacing: 6
                                visible: (root.draft.bindingModels || []).length > 0
                                Repeater {
                                    model: root.draft.bindingModels || []
                                    Rectangle {
                                        width: chipText.width + 16; height: 20; radius: 10
                                        color: root.panelColor; border.width: 1; border.color: root.borderColor
                                        Text {
                                            id: chipText
                                            anchors.centerIn: parent; text: (modelData.sourceRef || "?") + " → " + (modelData.targetProperty || "?")
                                            color: root.mutedColor; font.family: HyTokens.fontFamily; font.pixelSize: 10
                                        }
                                    }
                                }
                            }
                            Text {
                                Layout.fillWidth: true; visible: (root.draft.bindingModels || []).length === 0
                                text: "（该类型暂无默认绑定；落位实例不继承任何 Tag 绑定）"
                                color: root.mutedColor; font.family: HyTokens.fontFamily; font.pixelSize: 10
                            }
                        }
                    }

                    GridLayout {
                        visible: root.presentationMode
                        columns: 2; Layout.fillWidth: true
                        columnSpacing: 10; rowSpacing: 8
                        Label { text: "类型 id"; color: root.mutedColor; font.family: HyTokens.fontFamily }
                        TextField {
                            Layout.fillWidth: true
                            text: root.draft.id || ""
                            placeholderText: "如 user.pump.custom"
                            onTextChanged: root.draft = Object.assign({}, root.draft, { id: text })
                        }
                        Label { text: "显示名"; color: root.mutedColor; font.family: HyTokens.fontFamily }
                        TextField {
                            Layout.fillWidth: true
                            text: root.draft.name || ""
                            onTextChanged: root.draft = Object.assign({}, root.draft, { name: text })
                        }
                        Label { text: "类别"; color: root.mutedColor; font.family: HyTokens.fontFamily }
                        TextField {
                            Layout.fillWidth: true
                            text: root.draft.category || ""
                            onTextChanged: root.draft = Object.assign({}, root.draft, { category: text })
                        }
                        Label { text: "默认尺寸"; color: root.mutedColor; font.family: HyTokens.fontFamily }
                        RowLayout {
                            TextField {
                                Layout.preferredWidth: 70
                                text: root.draft.defaultWidth ? String(root.draft.defaultWidth) : "160"
                                // 只在真实输入与草稿不同时写回，避免 text<->draft 绑定循环。
                                onTextEdited: {
                                    if (String(root.draft.defaultWidth || "160") !== text)
                                        root.draft = Object.assign({}, root.draft, { defaultWidth: text })
                                }
                            }
                            Text { text: "×"; color: root.mutedColor }
                            TextField {
                                Layout.preferredWidth: 70
                                text: root.draft.defaultHeight ? String(root.draft.defaultHeight) : "100"
                                onTextEdited: {
                                    if (String(root.draft.defaultHeight || "100") !== text)
                                        root.draft = Object.assign({}, root.draft, { defaultHeight: text })
                                }
                            }
                        }
                        Label { text: "版本"; color: root.mutedColor; font.family: HyTokens.fontFamily }
                        Text {
                            text: (root.draft.version || "1.0.0") + (root.selectedId ? "（保存时若定义变更自动升级）" : "（新建为 1.0.0）")
                            color: root.inkColor; font.family: HyTokens.fontFamily; font.pixelSize: 11
                        }
                    }

                    // editableProperties
                    RowLayout {
                        visible: root.presentationMode
                        Layout.fillWidth: true
                        Text { text: "默认可编辑属性（实例继承）"; color: root.inkColor; font.bold: true; font.family: HyTokens.fontFamily; font.pixelSize: 12 }
                        Item { Layout.fillWidth: true }
                        Button { text: "添加属性"; font.family: HyTokens.fontFamily; onClicked: root.addPropRow() }
                    }
                    Repeater {
                        visible: root.presentationMode
                        model: root.draft.editableProperties || []
                        RowLayout {
                            Layout.fillWidth: true
                            TextField {
                                Layout.fillWidth: true
                                text: modelData.id
                                placeholderText: "属性 id，如 title"
                                onTextChanged: { const d = root.draft; d.editableProperties[index].id = text; root.draft = d }
                            }
                            TextField {
                                Layout.fillWidth: true
                                text: modelData.defaultValue
                                placeholderText: "默认值"
                                onTextChanged: { const d = root.draft; d.editableProperties[index].defaultValue = text; root.draft = d }
                            }
                            Button {
                                text: "×"
                                font.family: HyTokens.fontFamily
                                onClicked: root.removePropRow(index)
                            }
                        }
                    }

                    // bindingModels
                    RowLayout {
                        visible: root.presentationMode
                        Layout.fillWidth: true
                        Text { text: "默认绑定（sourceRef → targetProperty，实例继承）"; color: root.inkColor; font.bold: true; font.family: HyTokens.fontFamily; font.pixelSize: 12 }
                        Item { Layout.fillWidth: true }
                        Button { text: "添加绑定"; font.family: HyTokens.fontFamily; onClicked: root.addBindingRow() }
                    }
                    Repeater {
                        visible: root.presentationMode
                        model: root.draft.bindingModels || []
                        RowLayout {
                            Layout.fillWidth: true
                            TextField {
                                Layout.fillWidth: true
                                text: modelData.sourceRef
                                placeholderText: "sourceRef，如 pump.pressure"
                                onTextChanged: { const d = root.draft; d.bindingModels[index].sourceRef = text; root.draft = d }
                            }
                            Text { text: "→"; color: root.mutedColor }
                            TextField {
                                Layout.fillWidth: true
                                text: modelData.targetProperty
                                placeholderText: "targetProperty"
                                onTextChanged: { const d = root.draft; d.bindingModels[index].targetProperty = text; root.draft = d }
                            }
                            Button {
                                text: "×"
                                font.family: HyTokens.fontFamily
                                onClicked: root.removeBindingRow(index)
                            }
                        }
                    }

                    RowLayout {
                        visible: root.presentationMode
                        Layout.fillWidth: true
                        Button {
                            text: "保存到本工程"
                            font.family: HyTokens.fontFamily
                            onClicked: root.saveDraft()
                        }
                        Text { text: root.statusText; color: root.mutedColor; font.family: HyTokens.fontFamily; font.pixelSize: 11; wrapMode: Text.Wrap; Layout.fillWidth: true }
                    }
                    // #1177 GUI 打磨：类型编辑影响提示——编辑已有类型时提示其画布实例数（保存后重载实例继承新默认；已「冻结」实例不受影响）。
                    Text {
                        Layout.fillWidth: true
                        visible: root.presentationMode && root.selectedId && root.editImpactCount > 0
                        text: "编辑将影响 " + root.editImpactCount + " 个画布实例（保存后重载实例继承新默认；已「冻结」的实例不受影响）。"
                        color: root.accentColor; font.family: HyTokens.fontFamily; font.pixelSize: 10; wrapMode: Text.Wrap
                    }
                }
            }
        }
    }

    // #1177 模型创作 UI 打磨：导入/导出类型 JSON（overlay + 文件读写，均经控制器）。
    property string ioMode: ""
    property string ioText: ""

    function doExport() {
        if (typeof projectDocumentController === "undefined" || !projectDocumentController) return
        root.ioText = projectDocumentController.exportUserComponentTypes()
        root.ioMode = "export"
    }
    function doImportText() {
        if (typeof projectDocumentController === "undefined" || !projectDocumentController) return
        const ok = projectDocumentController.importUserComponentTypes(root.ioText)
        root.statusText = ok ? "已导入类型 JSON" : ("导入失败：" + (projectDocumentController.lastError || ""))
        if (ok) root.ioMode = ""
        root.refreshTypes()
    }

    FileDialog {
        id: exportDialog
        title: "导出可复用类型 JSON"
        fileMode: FileDialog.SaveFile
        defaultSuffix: "json"
        nameFilters: ["JSON 文件 (*.json)"]
        onAccepted: {
            if (typeof projectDocumentController !== "undefined" && projectDocumentController)
                projectDocumentController.writeTextFile(exportDialog.fileUrl.toString().replace("file:///", ""), root.ioText)
        }
    }
    FileDialog {
        id: importDialog
        title: "导入可复用类型 JSON"
        fileMode: FileDialog.OpenFile
        nameFilters: ["JSON 文件 (*.json)"]
        onAccepted: {
            if (typeof projectDocumentController !== "undefined" && projectDocumentController)
                root.ioText = projectDocumentController.readTextFile(importDialog.fileUrl.toString().replace("file:///", ""))
        }
    }

    Rectangle {
        id: ioOverlay
        anchors.fill: parent
        visible: root.ioMode !== ""
        Rectangle {
            anchors.fill: parent
            color: HyTokens.surfaceCanvas
            opacity: 0.6
            MouseArea { anchors.fill: parent; onClicked: root.ioMode = "" }
        }
        Rectangle {
            anchors.centerIn: parent
            width: 520; height: 360; radius: 10
            color: root.panelColor; border.width: 1; border.color: root.borderColor
            ColumnLayout {
                anchors.fill: parent; anchors.margins: 14; spacing: 10
                Text { text: root.ioMode === "export" ? "导出可复用类型 JSON" : "导入可复用类型 JSON"; color: root.inkColor; font.bold: true; font.family: HyTokens.fontFamily; font.pixelSize: 14 }
                TextArea {
                    Layout.fillWidth: true; Layout.fillHeight: true
                    text: root.ioText
                    readOnly: root.ioMode === "export"
                    font.family: HyTokens.fontFamily; font.pixelSize: 11
                    wrapMode: Text.Wrap
                    background: Rectangle { color: root.panelAltColor; radius: 6; border.width: 1; border.color: root.borderColor }
                }
                RowLayout {
                    Layout.fillWidth: true
                    Button { text: root.ioMode === "export" ? "保存到文件" : "从文件读取"; font.family: HyTokens.fontFamily; onClicked: { if (root.ioMode === "export") exportDialog.open(); else importDialog.open() } }
                    Button { text: "完成"; font.family: HyTokens.fontFamily; onClicked: { if (root.ioMode === "import") root.doImportText(); else root.ioMode = "" } }
                    Item { Layout.fillWidth: true }
                    Button { text: "关闭"; font.family: HyTokens.fontFamily; onClicked: root.ioMode = "" }
                }
            }
        }
    }
}

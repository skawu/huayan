// BindingSpecBuilder.js
//
// 纯函数模块：将结构化/传统绑定模型归一化为运行时 bindingSpec。
// 归属运行时确定性 Binding 技术边界（HY-UX-DS-001 / ADR-HY-012 资产契约），
// 不引入任何动态 JavaScript 执行能力；transformExpression 仅按既有契约透传，
// 由其消费方（场景侧 new Function 求值）负责，待按正式架构单独收敛。
//
// 本模块被 HyRuntimeScene.qml 导入复用（单一事实源），并可由 QJSEngine 在
// 无头单元测试中直接求值（顶层函数声明即全局符号），无需 GUI 实例化。

function normalizeBinding(bindingValue) {
    if (typeof bindingValue === "string") {
        return {
            kind: "tag",
            tag: bindingValue
        }
    }

    if (!bindingValue || typeof bindingValue !== "object") {
        return null
    }

    if (bindingValue.tag) {
        return {
            kind: "tag",
            tag: bindingValue.tag,
            fallback: bindingValue.fallback,
            valueType: bindingValue.valueType
        }
    }

    return null
}

function metadataBindingSpec(componentMeta, propertyName) {
    const bindableMap = componentMeta && componentMeta.bindableProperties ? componentMeta.bindableProperties : null
    if (!bindableMap || !bindableMap[propertyName]) {
        return null
    }

    const metadataValueType = String(bindableMap[propertyName])
    return {
        kind: "tag",
        valueType: metadataValueType === "tag" ? undefined : metadataValueType
    }
}

function bindingMapFromModels(itemData) {
    const bindingModels = itemData && itemData.bindingModels ? itemData.bindingModels : []
    if (!bindingModels || bindingModels.length === 0) {
        return itemData && itemData.bindings ? itemData.bindings : null
    }

    const bindingMap = ({})
    for (let i = 0; i < bindingModels.length; ++i) {
        const bindingModel = bindingModels[i]
        if (!bindingModel || !bindingModel.targetProperty || bindingModel.enabled === false) {
            continue
        }

        bindingMap[bindingModel.targetProperty] = {
            tag: bindingModel.sourceRef || "",
            fallback: bindingModel.options ? bindingModel.options.fallback : undefined,
            valueType: bindingModel.options ? bindingModel.options.valueType : undefined,
            sourcePath: bindingModel.sourcePath || "value",
            transformExpression: bindingModel.transformExpression || "",
            fromStructuredModel: true,
            modelId: bindingModel.id || ""
        }
    }
    return bindingMap
}

// 确定性软类型转换（非源质量门）：非法/缺失/空值返回 undefined，由调用方
// 的质量门与 fallback 处理，避免 Boolean()/Number() 静默把 "false"→true、
// 非法串→NaN、空串/null→0 进入真实显示。
function convertBindingValue(rawValue, valueType) {
    if (valueType === "bool") {
        const s = (typeof rawValue === "string") ? rawValue.trim().toLowerCase() : String(rawValue).toLowerCase()
        if (s === "true" || s === "yes" || s === "1" || s === "on" || s === "t") return true
        if (s === "false" || s === "no" || s === "0" || s === "off" || s === "f") return false
        return undefined
    }
    if (rawValue === null || rawValue === undefined) return undefined
    if (valueType === "number" || valueType === "double") {
        if (typeof rawValue !== "number" && typeof rawValue !== "string"
                && typeof rawValue !== "boolean") return undefined
        if (typeof rawValue === "string" && rawValue.trim() === "") return undefined
        const n = Number(rawValue)
        return Number.isFinite(n) ? n : undefined
    }
    if (typeof rawValue === "number" && !Number.isFinite(rawValue)) return undefined
    if (valueType === "string") return String(rawValue)
    if (valueType === "array") return Array.isArray(rawValue) ? rawValue : undefined
    if (valueType === "object") {
        return (typeof rawValue === "object" && !Array.isArray(rawValue)) ? rawValue : undefined
    }
    return rawValue
}

// 组合归一化 + 元数据约束 + 装配 bindingSpec。
// transformExpression 直接从源绑定模型（bindingEntry）透传——这是用户/资产在
// Designer 中定义的确定性转换表达式，属于已批准的 Binding 技术边界；归一化对象
// 不携带该字段，故不能从归一化结果读（否则结构化转换在 registerBindings 中静默丢失，
// 落入无 transform 的 C++ 引擎分支）。其消费方（场景侧 new Function 求值）按正式
// 架构单独收敛。
function buildBindingSpec(bindingEntry, propertyName, componentMeta) {
    if (!bindingEntry || !bindingEntry.tag) return null
    const rawBindingSpec = normalizeBinding(bindingEntry)
    if (!rawBindingSpec) return null
    const metadataSpec = metadataBindingSpec(componentMeta, propertyName)
    if (componentMeta && componentMeta.bindableProperties && !metadataSpec) return null
    return {
        kind: rawBindingSpec.kind,
        tag: rawBindingSpec.tag,
        fallback: rawBindingSpec.fallback,
        valueType: rawBindingSpec.valueType !== undefined ? rawBindingSpec.valueType : (metadataSpec ? metadataSpec.valueType : undefined),
        fromStructuredModel: !!bindingEntry.fromStructuredModel,
        modelId: bindingEntry.modelId || "",
        sourcePath: bindingEntry.sourcePath || "value",
        transformExpression: bindingEntry.transformExpression || ""
    }
}

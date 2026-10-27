#pragma once

#include <huayan/domain/assets/Asset.h>

#include <map>
#include <string>
#include <vector>

namespace huayan::application::assets {

// 模型驱动复用引擎（#1177 差异化核心语义）。
//
// 现状缺口：工程实例层（.hy 的 presentation.pages[].items[]）每个 item 都完整重写
// properties / bindingModels，类型级默认不被实例继承——即"逐 item 重写"（copy-paste），
// 而非"模型驱动复用差异化"。domain::assets::ComponentDefinition 也不携带 bindingModels
// （见 Asset.h），故此处用聚焦的 ComponentType 承载"类型一次定义 + 实例继承"语义。
//
// 本引擎给出复用差异化的可度量证据：
//   * 同类多实例共享同一类型默认，仅差异化覆盖项进入实例制品（非整套 copy）；
//   * 类型改一处默认，所有未覆盖的实例有效值同步变化（轻量变更影响 / 传播）。
// 上层（画布实例化 P11/P12、模型创作 UI P07-P09）将把 catalog 中的组件默认绑定映射进
// ComponentType 并消费 materializeInstance。

// 类型级默认绑定（sourceRef -> targetProperty），对应 catalog 组件默认 bindingModels 形态。
struct ComponentBindingModel {
    std::string sourceRef;
    std::string targetProperty;
};

// 组件类型的一次定义：实例默认继承的属性与绑定。
struct ComponentType {
    std::string id;
    std::string type;
    std::vector<domain::assets::PropertyDefinition> editableProperties;  // 含 defaultValue
    std::vector<ComponentBindingModel> bindingModels;
};

// 实例差异化覆盖：仅记录与类型默认不同的部分（即实例制品应只存这些，而非整套 copy）。
struct InstanceOverride {
    std::map<std::string, std::string> propertyOverrides;  // property id -> 新值
    std::vector<ComponentBindingModel> bindingOverrides;   // 按 targetProperty 覆盖整条绑定
};

struct MaterializedInstance {
    std::vector<domain::assets::PropertyDefinition> effectiveEditableProperties;
    std::vector<ComponentBindingModel> effectiveBindings;
};

// 把实例覆盖合并到类型默认上，得到该实例的有效属性与绑定。
//   * 有效属性 = 类型默认属性，其中 propertyOverrides 命中的 id 以新值替换 defaultValue（其余不变）；
//   * 有效绑定 = 类型默认绑定，其中 bindingOverrides 命中的 targetProperty 整条替换（其余不变）。
[[nodiscard]] inline MaterializedInstance materializeInstance(
    const ComponentType& type, const InstanceOverride& override)
{
    MaterializedInstance result;

    for (const auto& prop : type.editableProperties) {
        domain::assets::PropertyDefinition effective = prop;
        const auto it = override.propertyOverrides.find(prop.id);
        if (it != override.propertyOverrides.end())
            effective.defaultValue = it->second;
        result.effectiveEditableProperties.push_back(effective);
    }

    for (const auto& binding : type.bindingModels) {
        bool overridden = false;
        for (const auto& ob : override.bindingOverrides) {
            if (ob.targetProperty == binding.targetProperty) {
                result.effectiveBindings.push_back(ob);
                overridden = true;
                break;
            }
        }
        if (!overridden)
            result.effectiveBindings.push_back(binding);
    }

    return result;
}

}  // namespace huayan::application::assets

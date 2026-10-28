// AssetRegistry / AssetValidator smoke test.
//
// 覆盖纯资产合同：身份、版本与 id + version 引用完整性。
// 模型语义（对象类型、方法、状态机）由模型体系唯一定义，资产层不再持有，
// 因此本测试不再断言 objectTypes / methods / stateMachines。见 ADR-HY-012。

#include <huayan/application/assets/AssetValidator.h>
#include <huayan/application/assets/IndustrialAssetCatalog.h>
#include <huayan/application/assets/ComponentInstanceMaterializer.h>
#include <huayan/runtime/assets/BuiltinRuntimeAssets.h>

#include <string>

#include <cstdio>

namespace {

int g_failures = 0;

void check(bool condition, const char *what)
{
    if (condition) {
        std::printf("  [PASS] %s\n", what);
    } else {
        std::printf("  [FAIL] %s\n", what);
        ++g_failures;
    }
}

}  // namespace

int main()
{
    auto registry = huayan::application::assets::makeBuiltinIndustrialAssetRegistry();

    const auto pump = registry.findComponent("component.industrial.pump");
    check(pump.has_value(), "pump.has_value()");
    check(pump->type == "IndustrialPump", "pump->type == 'IndustrialPump'");
    check(!pump->runtimeEntryUri.empty(), "!pump->runtimeEntryUri.empty()");
    check(!pump->bindableProperties.empty(), "!pump->bindableProperties.empty()");
    check(!pump->actions.empty(), "!pump->actions.empty()");

    const auto metricCard = registry.findComponentByType("IndustrialMetricCard");
    check(metricCard.has_value(), "metricCard.has_value()");
    check(metricCard->id.value == "component.industrial.metric-card", "metricCard->id.value == 'component.industrial.metric-card'");

    const auto kit = registry.findKit("kit.pump-station.monitoring");
    check(kit.has_value(), "kit.has_value()");
    check(kit->components.size() == 2, "kit->components.size() == 2");
    // Kit 只按 id + version 聚合已有资产，每个引用都必须显式钉住版本。
    for (const auto& reference : kit->components) {
        check(!reference.id.empty(), "!reference.id.empty()");
        check(!reference.version.empty(), "!reference.version.empty()");
    }

    const auto templ = registry.findTemplate("template.pump-station.overview");
    check(templ.has_value(), "templ.has_value()");
    check(!templ->pages.empty(), "!templ->pages.empty()");

    huayan::application::assets::AssetValidator validator;
    check(validator.validateComponent(*pump).ok(), "validator.validateComponent(*pump).ok()");
    check(validator.validateComponent(*metricCard).ok(), "validator.validateComponent(*metricCard).ok()");
    check(validator.validateKit(*kit, registry).ok(), "validator.validateKit(*kit, registry).ok()");
    check(validator.validateTemplate(*templ, registry).ok(), "validator.validateTemplate(*templ, registry).ok()");

    // 引用缺失必须失败关闭。
    auto missingComponentKit = *kit;
    missingComponentKit.components.front().id.value = "component.industrial.does-not-exist";
    check(!validator.validateKit(missingComponentKit, registry).ok(), "!validator.validateKit(missingComponentKit, registry).ok()");

    // Component 版本错配必须失败关闭。
    auto mismatchedComponentKit = *kit;
    mismatchedComponentKit.components.front().version.value = "9.9.9";
    check(!validator.validateKit(mismatchedComponentKit, registry).ok(), "!validator.validateKit(mismatchedComponentKit, registry).ok()");

    // 未钉版本的引用必须失败关闭。
    auto unversionedComponentKit = *kit;
    unversionedComponentKit.components.front().version.value.clear();
    check(!validator.validateKit(unversionedComponentKit, registry).ok(), "!validator.validateKit(unversionedComponentKit, registry).ok()");

    // 重复引用必须失败关闭。
    auto duplicateComponentKit = *kit;
    duplicateComponentKit.components.push_back(duplicateComponentKit.components.front());
    check(!validator.validateKit(duplicateComponentKit, registry).ok(), "!validator.validateKit(duplicateComponentKit, registry).ok()");

    // Kit 版本错配必须失败关闭。
    auto mismatchedKitTemplate = *templ;
    mismatchedKitTemplate.requiredKits.front().version.value = "9.9.9";
    check(!validator.validateTemplate(mismatchedKitTemplate, registry).ok(), "!validator.validateTemplate(mismatchedKitTemplate, registry).ok()");

    // Template 引用的 Kit 缺失必须失败关闭。
    auto missingKitTemplate = *templ;
    missingKitTemplate.requiredKits.front().id.value = "kit.does-not-exist";
    check(!validator.validateTemplate(missingKitTemplate, registry).ok(), "!validator.validateTemplate(missingKitTemplate, registry).ok()");

    // Template 页面组件版本错配必须失败关闭。
    auto mismatchedComponentTemplate = *templ;
    mismatchedComponentTemplate.pages.front().starterItems.front().version.value = "9.9.9";
    check(!validator.validateTemplate(mismatchedComponentTemplate, registry).ok(), "!validator.validateTemplate(mismatchedComponentTemplate, registry).ok()");

    // Template 页面重复引用必须失败关闭。
    auto duplicateStarterTemplate = *templ;
    duplicateStarterTemplate.pages.front().starterItems.push_back(
        duplicateStarterTemplate.pages.front().starterItems.front());
    check(!validator.validateTemplate(duplicateStarterTemplate, registry).ok(), "!validator.validateTemplate(duplicateStarterTemplate, registry).ok()");

    const auto resolved = huayan::runtime::assets::resolveDefaultBuiltinIndustrialTemplate();
    check(resolved.ok(), "resolved.ok()");
    check(resolved.plan.has_value(), "resolved.plan.has_value()");
    check(resolved.plan->templateId == "template.pump-station.overview", "resolved.plan->templateId == 'template.pump-station.overview'");
    check(resolved.plan->pages.size() == 1, "resolved.plan->pages.size() == 1");
    check(resolved.plan->pages.front().components.size() == 2, "resolved.plan->pages.front().components.size() == 2");

    // === #1177 模型驱动复用差异化：类型默认 → 实例继承 + 差异化覆盖 + 类型变更传播 ===
    // 代表类型贴近 assets/primitives/industrial-assets/components/component.industrial-pump.json
    // 的默认 editableProperties 与默认 bindingModels。
    using namespace huayan::application::assets;
    using huayan::domain::assets::PropertyDefinition;
    using huayan::domain::assets::AssetValueType;

    ComponentType pumpType;
    pumpType.id = "component.industrial.pump";
    pumpType.type = "IndustrialPump";
    pumpType.editableProperties = {
        PropertyDefinition{"title", "标题", AssetValueType::String, "1# 水泵", {}, {}},
        PropertyDefinition{"unitName", "设备编号", AssetValueType::String, "P-01", {}, {}},
    };
    pumpType.bindingModels = {
        {"pressure", "pressure"},
        {"flow_rate", "flow"},
        {"motor_status", "motorStatus"},
    };

    // (1) 无覆盖实例：有效值 = 类型默认全集（同类多实例共享继承，非逐 item 重写）。
    InstanceOverride none;
    const auto m0 = materializeInstance(pumpType, none);
    check(m0.effectiveEditableProperties.size() == 2, "m0: 2 editable properties inherited");
    check(m0.effectiveEditableProperties[0].defaultValue == "1# 水泵", "m0: title default inherited");
    check(m0.effectiveEditableProperties[1].defaultValue == "P-01", "m0: unitName default inherited");
    check(m0.effectiveBindings.size() == 3, "m0: 3 type bindings inherited");
    check(m0.effectiveBindings[0].sourceRef == "pressure"
              && m0.effectiveBindings[0].targetProperty == "pressure",
          "m0: pressure binding inherited");

    // (2) 实例 A 仅覆盖 title：仅该属性变更，unitName 与全部绑定继承（未被 copy）。
    InstanceOverride ovA;
    ovA.propertyOverrides["title"] = "2# 水泵";
    const auto mA = materializeInstance(pumpType, ovA);
    check(mA.effectiveEditableProperties[0].defaultValue == "2# 水泵", "mA: title overridden");
    check(mA.effectiveEditableProperties[1].defaultValue == "P-01", "mA: unitName still inherited (not copied)");
    check(mA.effectiveBindings.size() == 3 && mA.effectiveBindings[0].sourceRef == "pressure",
          "mA: bindings fully inherited");

    // (3) 实例 B 仅覆盖一条绑定（pressure 的 sourceRef）：仅该绑定变更，其余继承。
    InstanceOverride ovB;
    ovB.bindingOverrides.push_back({"pressure.v2", "pressure"});
    const auto mB = materializeInstance(pumpType, ovB);
    check(mB.effectiveBindings.size() == 3, "mB: still 3 bindings");
    check(mB.effectiveBindings[0].sourceRef == "pressure.v2", "mB: pressure binding overridden");
    check(mB.effectiveBindings[1].sourceRef == "flow_rate"
              && mB.effectiveBindings[2].sourceRef == "motor_status",
          "mB: other bindings inherited");

    // (4) 同类多实例共享继承基线：A/B 未覆盖的部分与无覆盖实例完全一致（证明不 copy-paste）。
    check(mA.effectiveEditableProperties[1].defaultValue
              == m0.effectiveEditableProperties[1].defaultValue,
          "A/B share inherited unitName baseline");
    check(mB.effectiveBindings[1].sourceRef == m0.effectiveBindings[1].sourceRef
              && mB.effectiveBindings[2].sourceRef == m0.effectiveBindings[2].sourceRef,
          "A/B share inherited bindings baseline");

    // (5) 类型变更传播（轻量变更影响）：改类型一处默认绑定 → 所有未覆盖实例有效值同步变化。
    ComponentType pumpTypeV2 = pumpType;
    pumpTypeV2.bindingModels[0].sourceRef = "pressure.NEW";
    const auto mA2 = materializeInstance(pumpTypeV2, ovA);  // ovA 只覆盖 title，无绑定覆盖
    check(mA2.effectiveBindings[0].sourceRef == "pressure.NEW",
          "type change propagates to instance A (no binding override)");
    const auto mB2 = materializeInstance(pumpTypeV2, ovB);  // ovB 显式覆盖 pressure
    check(mB2.effectiveBindings[0].sourceRef == "pressure.v2",
          "instance B keeps its explicit override over changed type default");

    if (g_failures == 0) {
        std::printf("== ALL PASS ==\n");
        return 0;
    }
    std::printf("== FAILURES: %d ==\n", g_failures);
    return 1;
}

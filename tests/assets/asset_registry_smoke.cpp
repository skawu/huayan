// AssetRegistry / AssetValidator smoke test.
//
// 覆盖纯资产合同：身份、版本与 id + version 引用完整性。
// 模型语义（对象类型、方法、状态机）由模型体系唯一定义，资产层不再持有，
// 因此本测试不再断言 objectTypes / methods / stateMachines。见 ADR-HY-012。

#include <huayan/application/assets/AssetValidator.h>
#include <huayan/application/assets/IndustrialAssetCatalog.h>
#include <huayan/runtime/assets/BuiltinRuntimeAssets.h>

#include <cassert>
#include <string>

int main()
{
    auto registry = huayan::application::assets::makeBuiltinIndustrialAssetRegistry();

    const auto pump = registry.findComponent("component.industrial.pump");
    assert(pump.has_value());
    assert(pump->type == "IndustrialPump");
    assert(!pump->runtimeEntryUri.empty());
    assert(!pump->bindableProperties.empty());
    assert(!pump->actions.empty());

    const auto metricCard = registry.findComponentByType("IndustrialMetricCard");
    assert(metricCard.has_value());
    assert(metricCard->id.value == "component.industrial.metric-card");

    const auto kit = registry.findKit("kit.pump-station.monitoring");
    assert(kit.has_value());
    assert(kit->components.size() == 2);
    // Kit 只按 id + version 聚合已有资产，每个引用都必须显式钉住版本。
    for (const auto& reference : kit->components) {
        assert(!reference.id.empty());
        assert(!reference.version.empty());
    }

    const auto templ = registry.findTemplate("template.pump-station.overview");
    assert(templ.has_value());
    assert(!templ->pages.empty());

    huayan::application::assets::AssetValidator validator;
    assert(validator.validateComponent(*pump).ok());
    assert(validator.validateComponent(*metricCard).ok());
    assert(validator.validateKit(*kit, registry).ok());
    assert(validator.validateTemplate(*templ, registry).ok());

    // 引用缺失必须失败关闭。
    auto missingComponentKit = *kit;
    missingComponentKit.components.front().id.value = "component.industrial.does-not-exist";
    assert(!validator.validateKit(missingComponentKit, registry).ok());

    // Component 版本错配必须失败关闭。
    auto mismatchedComponentKit = *kit;
    mismatchedComponentKit.components.front().version.value = "9.9.9";
    assert(!validator.validateKit(mismatchedComponentKit, registry).ok());

    // 未钉版本的引用必须失败关闭。
    auto unversionedComponentKit = *kit;
    unversionedComponentKit.components.front().version.value.clear();
    assert(!validator.validateKit(unversionedComponentKit, registry).ok());

    // 重复引用必须失败关闭。
    auto duplicateComponentKit = *kit;
    duplicateComponentKit.components.push_back(duplicateComponentKit.components.front());
    assert(!validator.validateKit(duplicateComponentKit, registry).ok());

    // Kit 版本错配必须失败关闭。
    auto mismatchedKitTemplate = *templ;
    mismatchedKitTemplate.requiredKits.front().version.value = "9.9.9";
    assert(!validator.validateTemplate(mismatchedKitTemplate, registry).ok());

    // Template 引用的 Kit 缺失必须失败关闭。
    auto missingKitTemplate = *templ;
    missingKitTemplate.requiredKits.front().id.value = "kit.does-not-exist";
    assert(!validator.validateTemplate(missingKitTemplate, registry).ok());

    // Template 页面组件版本错配必须失败关闭。
    auto mismatchedComponentTemplate = *templ;
    mismatchedComponentTemplate.pages.front().starterItems.front().version.value = "9.9.9";
    assert(!validator.validateTemplate(mismatchedComponentTemplate, registry).ok());

    // Template 页面重复引用必须失败关闭。
    auto duplicateStarterTemplate = *templ;
    duplicateStarterTemplate.pages.front().starterItems.push_back(
        duplicateStarterTemplate.pages.front().starterItems.front());
    assert(!validator.validateTemplate(duplicateStarterTemplate, registry).ok());

    const auto resolved = huayan::runtime::assets::resolveDefaultBuiltinIndustrialTemplate();
    assert(resolved.ok());
    assert(resolved.plan.has_value());
    assert(resolved.plan->templateId == "template.pump-station.overview");
    assert(resolved.plan->pages.size() == 1);
    assert(resolved.plan->pages.front().components.size() == 2);

    return 0;
}

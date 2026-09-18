// AssetRegistry / AssetValidator smoke test.
//
// 覆盖纯资产合同：身份、版本与 id + version 引用完整性。
// 模型语义（对象类型、方法、状态机）由模型体系唯一定义，资产层不再持有，
// 因此本测试不再断言 objectTypes / methods / stateMachines。见 ADR-HY-012。

#include <huayan/application/assets/AssetValidator.h>
#include <huayan/application/assets/IndustrialAssetCatalog.h>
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

    if (g_failures == 0) {
        std::printf("== ALL PASS ==\n");
        return 0;
    }
    std::printf("== FAILURES: %d ==\n", g_failures);
    return 1;
}

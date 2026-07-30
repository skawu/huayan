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
    assert(kit->objectTypes.size() == 1);
    assert(kit->methods.size() == 3);
    assert(kit->stateMachines.size() == 1);
    assert(kit->objectTypes.front().stateMachineRef == kit->stateMachines.front().id);

    const auto templ = registry.findTemplate("template.pump-station.overview");
    assert(templ.has_value());
    assert(!templ->pages.empty());

    huayan::application::assets::AssetValidator validator;
    assert(validator.validateComponent(*pump).ok());
    assert(validator.validateComponent(*metricCard).ok());
    assert(validator.validateKit(*kit, registry).ok());
    assert(validator.validateTemplate(*templ, registry).ok());

    auto unresolvedStateMachineKit = *kit;
    unresolvedStateMachineKit.objectTypes.front().stateMachineRef = "state-machine.missing";
    assert(!validator.validateKit(unresolvedStateMachineKit, registry).ok());

    auto mismatchedComponentKit = *kit;
    mismatchedComponentKit.components.front().version.value = "9.9.9";
    assert(!validator.validateKit(mismatchedComponentKit, registry).ok());

    auto mismatchedKitTemplate = *templ;
    mismatchedKitTemplate.requiredKits.front().version.value = "9.9.9";
    assert(!validator.validateTemplate(mismatchedKitTemplate, registry).ok());

    auto mismatchedComponentTemplate = *templ;
    mismatchedComponentTemplate.pages.front().starterItems.front().version.value = "9.9.9";
    assert(!validator.validateTemplate(mismatchedComponentTemplate, registry).ok());

    const auto resolved = huayan::runtime::assets::resolveDefaultBuiltinIndustrialTemplate();
    assert(resolved.ok());
    assert(resolved.plan.has_value());
    assert(resolved.plan->templateId == "template.pump-station.overview");
    assert(resolved.plan->pages.size() == 1);
    assert(resolved.plan->pages.front().components.size() == 2);

    return 0;
}

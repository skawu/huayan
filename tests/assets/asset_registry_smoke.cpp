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

    const auto templ = registry.findTemplate("template.pump-station.overview");
    assert(templ.has_value());
    assert(!templ->pages.empty());

    huayan::application::assets::AssetValidator validator;
    assert(validator.validateComponent(*pump).ok());
    assert(validator.validateComponent(*metricCard).ok());
    assert(validator.validateKit(*kit, registry).ok());
    assert(validator.validateTemplate(*templ, registry).ok());

    const auto resolved = huayan::runtime::assets::resolveDefaultBuiltinIndustrialTemplate();
    assert(resolved.ok());
    assert(resolved.plan.has_value());
    assert(resolved.plan->templateId == "template.pump-station.overview");
    assert(resolved.plan->pages.size() == 1);
    assert(resolved.plan->pages.front().components.size() == 2);

    return 0;
}

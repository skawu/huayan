#pragma once

#include <huayan/application/assets/IndustrialAssetCatalog.h>
#include <huayan/runtime/assets/RuntimeAssetPlan.h>

#include <string>
#include <string_view>

namespace huayan::runtime::assets {

[[nodiscard]] inline RuntimeAssetResolveResult resolveBuiltinIndustrialTemplate(std::string_view templateId)
{
    auto registry = huayan::application::assets::makeBuiltinIndustrialAssetRegistry();
    const auto templ = registry.findTemplate(templateId);

    RuntimeAssetResolveResult result;
    if (!templ.has_value()) {
        result.validation.add("runtime.template.missing",
                              "requested builtin template is not registered",
                              std::string{templateId});
        return result;
    }

    RuntimeAssetResolver resolver;
    return resolver.resolveTemplate(*templ, registry);
}

[[nodiscard]] inline RuntimeAssetResolveResult resolveDefaultBuiltinIndustrialTemplate()
{
    return resolveBuiltinIndustrialTemplate("template.pump-station.overview");
}

}  // namespace huayan::runtime::assets

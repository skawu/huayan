// hy-asset-service 单元测试 — 标准 C++ 资产目录（无 Qt，无 Qt6::Test）
// 验证 makeBuiltinDesignerAssetCatalogSnapshot() / 内置资产注册表产出的
// 组件 / 模板 / 套件与既有契约一致。
// 范式与 tests/assets/asset_registry_smoke.cpp 保持一致：手写 main + <cassert>。

#include <huayan/application/assets/DesignerAssetCatalog.h>
#include <huayan/application/assets/IndustrialAssetCatalog.h>
#include <huayan/domain/assets/Asset.h>

#include <cassert>

int main()
{
    using namespace huayan::application::assets;
    using namespace huayan::domain::assets;

    const auto registry = makeBuiltinIndustrialAssetRegistry();
    const auto snapshot = makeDesignerAssetCatalogSnapshot(registry);

    // 组件：2 个（与既有契约一致）
    assert(snapshot.components.size() == 2);
    bool foundPump = false;
    bool foundMetric = false;
    for (const auto& c : snapshot.components) {
        assert(!c.type.empty());
        assert(!c.name.empty());
        assert(!c.category.empty());
        assert(c.defaultWidth > 0 && c.defaultHeight > 0);
        if (c.id == "component.industrial.pump") foundPump = true;
        if (c.id == "component.industrial.metric-card") foundMetric = true;
    }
    assert(foundPump);
    assert(foundMetric);

    // 模板：>=1，泵站总览模板 kind=Project 且含 1 页
    assert(!snapshot.templates.empty());
    const auto tpl = registry.findTemplate("template.pump-station.overview");
    assert(tpl.has_value());
    assert(tpl->kind == TemplateKind::Project);
    assert(tpl->pages.size() == 1);

    // 套件：>=1，泵站监控套件含 2 个组件
    assert(!snapshot.kits.empty());
    const auto kit = registry.findKit("kit.pump-station.monitoring");
    assert(kit.has_value());
    assert(kit->components.size() == 2);

    return 0;
}

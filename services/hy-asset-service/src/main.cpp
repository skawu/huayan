// hy-asset-service — 标准 C++ CLI：打印内置工业资产目录（无 Qt 依赖）
// 复用 huayan::application::assets 资产层，对齐 designer / runtime 使用的同一数据源。
// 替代原先基于 Qt6::Core 的 AssetCatalogProvider（其依赖的 catalog.json 已从仓库移除）。

#include <huayan/application/assets/DesignerAssetCatalog.h>

#include <iostream>
#include <string>

int main()
{
    using namespace huayan::application::assets;
    const auto snapshot = makeBuiltinDesignerAssetCatalogSnapshot();

    std::cout << "=== Huayan Asset Catalog ===\n";
    std::cout << "components: " << snapshot.components.size() << "\n";
    std::cout << "templates:  " << snapshot.templates.size() << "\n";
    std::cout << "kits:       " << snapshot.kits.size() << "\n\n";

    std::cout << "--- Components (" << snapshot.components.size() << ") ---\n";
    for (const auto& c : snapshot.components) {
        std::cout << "  [COMPONENT] " << c.id
                  << " type=" << c.type
                  << " name=" << c.name
                  << " category=" << c.category;
        if (c.defaultWidth > 0)
            std::cout << " size=" << c.defaultWidth << "x" << c.defaultHeight;
        std::cout << " runtimeUri=" << c.runtimeEntryUri << "\n";
    }
    std::cout << "\n";

    std::cout << "--- Templates (" << snapshot.templates.size() << ") ---\n";
    for (const auto& t : snapshot.templates) {
        std::cout << "  [TEMPLATE] " << t.id
                  << " name=" << t.name
                  << " kind=" << t.kind
                  << " industry=" << t.industry << "\n";
    }
    std::cout << "\n";

    std::cout << "--- Kits (" << snapshot.kits.size() << ") ---\n";
    for (const auto& k : snapshot.kits)
        std::cout << "  [KIT] " << k.id << " name=" << k.name << "\n";
    std::cout << "\nDone.\n";

    return 0;
}

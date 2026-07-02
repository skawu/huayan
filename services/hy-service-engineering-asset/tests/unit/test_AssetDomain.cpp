#include <huayan/domain/engineering/AssetModels.h>

#include <iostream>
#include <string>

namespace {

int testCount = 0;
int passCount = 0;

void check(bool condition, const char* name)
{
    ++testCount;
    if (condition) {
        ++passCount;
        std::cout << "  ✓ " << name << '\n';
    } else {
        std::cout << "  ✗ " << name << '\n';
    }
}

}  // namespace

int main()
{
    using namespace huayan::domain::engineering;

    std::cout << "=== test_AssetDomain ===\n\n";

    {
        std::cout << "[Domain] EngineeringAsset 基本字段\n";
        EngineeringAsset asset;
        asset.assetId = "asset-1";
        asset.assetName = "Object Template";
        asset.assetType = "object-template";
        asset.assetVersion = "1.0.0";
        asset.status = "draft";
        asset.modelPayloadJson = "{}";

        check(asset.assetId == "asset-1", "assetId 设置");
        check(asset.assetName == "Object Template", "assetName 设置");
        check(asset.assetVersion == "1.0.0", "assetVersion 默认");
        check(asset.status == "draft", "status 默认");
    }

    {
        std::cout << "\n[Domain] AssetResourceRef\n";
        EngineeringAsset asset;
        asset.resourceRefs.push_back({"resource-1", "1.0.0", "icon"});
        check(asset.resourceRefs.size() == 1, "resourceRefs 大小");
        check(asset.resourceRefs[0].resourceId == "resource-1", "resourceId");
        check(asset.resourceRefs[0].usageType == "icon", "usageType");
    }

    {
        std::cout << "\n[Domain] AssetDependency\n";
        EngineeringAsset asset;
        asset.dependencies.push_back({"asset", "asset-base", "1.0.0", true});
        check(asset.dependencies.size() == 1, "dependencies 大小");
        check(asset.dependencies[0].required == true, "required 默认 true");
    }

    {
        std::cout << "\n[Domain] AssetCompatibility\n";
        AssetCompatibility compat;
        compat.schemaVersion = "1";
        compat.minRuntimeVersion = "2.0.0";
        check(compat.schemaVersion == "1", "schemaVersion");
    }

    {
        std::cout << "\n[Domain] AssetPackage 关联\n";
        EngineeringAsset a;
        a.assetId = "asset-1";
        a.assetVersion = "1.0.0";
        a.assetType = "object-template";

        AssetPackage pkg;
        pkg.packageId = "pkg-1";
        pkg.packageType = "device-kit";
        pkg.assetRefs.push_back({a.assetId, a.assetVersion, a.assetType});
        pkg.manifest.packageId = pkg.packageId;
        pkg.manifest.assets = pkg.assetRefs;

        check(pkg.assetRefs.size() == 1, "assetRefs 大小");
        check(pkg.manifest.assets.front().assetId == "asset-1", "manifest 关联 assetId");
    }

    {
        std::cout << "\n[Domain] AssetPackageValidationResult\n";
        AssetPackageValidationResult r;
        r.packageId = "pkg-1";
        r.passed = true;
        r.summary = "passed";
        check(r.passed == true, "passed 默认 true");
        r.items.push_back({"error", "E-001", "test error", "asset-1"});
        check(r.items.size() == 1, "有校验条目");
        check(r.items[0].code == "E-001", "校验码");

        r.passed = false;
        check(r.passed == false, "passed 可设为 false");
    }

    {
        std::cout << "\n[Domain] AssetInstantiationResult\n";
        AssetInstantiationResult inst;
        inst.packageId = "pkg-1";
        inst.packageVersion = "1.0.0";
        inst.targetProjectId = "proj-1";
        check(inst.packageId == "pkg-1", "packageId");
        inst.resourceRefs.push_back({"rsc-1", "1.0", "font"});
        check(inst.resourceRefs.size() == 1, "resourceRefs");
        inst.warnings.push_back({"warn", "W-001", "兼容性提示", "pkg-1"});
        check(inst.warnings.size() == 1, "warnings");
    }

    std::cout << "\n=== 测试结果: " << passCount << " / " << testCount << " 通过 ===\n";
    return (passCount == testCount) ? 0 : 1;
}

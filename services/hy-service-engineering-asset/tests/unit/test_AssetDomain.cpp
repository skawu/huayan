#include <huayan/domain/engineering/AssetModels.h>

#include <cassert>

int main()
{
    using namespace huayan::domain::engineering;

    EngineeringAsset asset;
    asset.assetId = "asset-1";
    asset.assetName = "Object Template";
    asset.assetType = "object-template";
    asset.assetVersion = "1.0.0";
    asset.status = "draft";
    asset.modelPayloadJson = "{}";
    asset.resourceRefs.push_back({"resource-1", "1.0.0", "icon"});
    asset.dependencies.push_back({"asset", "asset-base", "1.0.0", true});
    asset.compatibility.schemaVersion = "1";
    asset.metadata.createdBy = "tester";

    assert(asset.assetId == "asset-1");
    assert(asset.resourceRefs.size() == 1);
    assert(asset.dependencies.size() == 1);

    AssetPackage package;
    package.packageId = "package-1";
    package.packageType = "device-kit";
    package.assetRefs.push_back({asset.assetId, asset.assetVersion, asset.assetType});
    package.manifest.packageId = package.packageId;
    package.manifest.assets = package.assetRefs;

    assert(package.assetRefs.size() == 1);
    assert(package.manifest.assets.front().assetId == asset.assetId);

    AssetPackageValidationResult result;
    result.packageId = package.packageId;
    result.passed = true;
    assert(result.passed);

    return 0;
}

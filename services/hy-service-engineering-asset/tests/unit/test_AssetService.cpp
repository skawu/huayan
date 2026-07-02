#include "AssetServiceImpl.h"

#include <huayan/infrastructure/engineering/AssetRepository.h>

#include <cassert>
#include <filesystem>
#include <memory>
#include <stdexcept>
#include <string>

namespace {

std::filesystem::path makeTestRoot()
{
    auto root = std::filesystem::temp_directory_path() / "huayan-asset-service-test";
    std::filesystem::remove_all(root);
    std::filesystem::create_directories(root);
    return root;
}

huayan::service::engineeringasset::AssetServiceImpl makeService(const std::filesystem::path& root)
{
    auto repository = std::make_unique<huayan::infrastructure::engineering::AssetRepository>(root);
    return huayan::service::engineeringasset::AssetServiceImpl(std::move(repository));
}

bool containsCode(const std::string& message, const std::string& code)
{
    return message.find(code) != std::string::npos;
}

}  // namespace

int main()
{
    using huayan::domain::engineering::AssetManifestItem;

    const auto root = makeTestRoot();

    auto service = makeService(root);
    auto asset = service.createAsset("Object Template", "object-template", "{}", "tester");
    assert(!asset.assetId.empty());
    assert(asset.assetVersion == "1.0.0");
    assert(asset.status == "draft");
    assert(service.getAsset(asset.assetId).has_value());

    auto updated = service.updateAsset(asset.assetId, asset.assetVersion, "{}", "tester", "update");
    assert(updated.assetVersion == "1.0.1");

    bool conflictDetected = false;
    try {
        service.updateAsset(asset.assetId, "1.0.0", "{}", "tester", "stale update");
    } catch (const std::exception& ex) {
        conflictDetected = containsCode(ex.what(), "ASSET_VERSION_CONFLICT");
    }
    assert(conflictDetected);

    auto released = service.releaseAsset(updated.assetId, updated.assetVersion, "tester");
    assert(released.status == "released");

    bool stateConflictDetected = false;
    try {
        service.updateAsset(released.assetId, released.assetVersion, "{}", "tester", "update released");
    } catch (const std::exception& ex) {
        stateConflictDetected = containsCode(ex.what(), "ASSET_STATE_CONFLICT");
    }
    assert(stateConflictDetected);

    {
        auto reloaded = makeService(root);
        auto persisted = reloaded.getAsset(released.assetId);
        assert(persisted.has_value());
        assert(persisted->assetVersion == released.assetVersion);
        assert(persisted->status == "released");
    }

    auto package = service.createAssetPackage(
        "Device Kit",
        "device-kit",
        std::vector<AssetManifestItem>{{released.assetId, released.assetVersion, released.assetType}},
        "tester");
    assert(!package.packageId.empty());
    assert(package.assetRefs.size() == 1);

    auto validation = service.validateAssetPackage(package.packageId);
    assert(validation.passed);

    auto instantiation = service.instantiateAssetPackage(
        package.packageId,
        package.packageVersion,
        "project-1",
        "tester");
    assert(instantiation.packageId == package.packageId);
    assert(instantiation.targetProjectId == "project-1");

    {
        auto reloaded = makeService(root);
        auto persistedPackage = reloaded.getAssetPackage(package.packageId);
        assert(persistedPackage.has_value());
        assert(persistedPackage->assetRefs.size() == 1);
        assert(persistedPackage->manifest.assets.size() == 1);
    }

    std::filesystem::remove_all(root);
    return 0;
}

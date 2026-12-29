#include "AssetServiceImpl.h"

#include <chrono>
#include <map>
#include <random>
#include <set>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace huayan::service::engineeringasset {

namespace {

void requireNotEmpty(std::string_view value, const char* code)
{
    if (value.empty()) {
        throw std::runtime_error(code);
    }
}

bool isSupportedAssetType(std::string_view assetType)
{
    return assetType == "component-asset" || assetType == "object-template" ||
           assetType == "tag-template" || assetType == "page-template" ||
           assetType == "rule-template" || assetType == "alarm-template" ||
           assetType == "trend-template" || assetType == "adapter-template";
}

bool isSupportedPackageType(std::string_view packageType)
{
    return packageType == "asset-package" || packageType == "device-kit" ||
           packageType == "industry-template";
}

std::string randomId(std::string_view prefix)
{
    static std::random_device rd;
    static std::mt19937_64 gen(rd());
    static std::uniform_int_distribution<unsigned long long> dist;
    std::ostringstream out;
    out << prefix << '-' << std::hex << dist(gen);
    return out.str();
}

std::string makeAssetReferenceJson(
    const domain::engineering::AssetPackage& package,
    std::string_view targetProjectId)
{
    std::ostringstream out;
    out << "{\"packageId\":\"" << package.packageId
        << "\",\"packageVersion\":\"" << package.packageVersion
        << "\",\"targetProjectId\":\"" << targetProjectId << "\"}";
    return out.str();
}

std::string makeModelFragmentsJson(const domain::engineering::AssetPackage& package)
{
    std::ostringstream out;
    out << "{\"packageId\":\"" << package.packageId
        << "\",\"packageType\":\"" << package.packageType
        << "\",\"assetCount\":" << package.assetRefs.size() << '}';
    return out.str();
}

}  // namespace

AssetServiceImpl::AssetServiceImpl(
    std::unique_ptr<application::engineering::IAssetRepository> repository,
    std::shared_ptr<const DevPhysicalPreflightContext> physical)
    : m_repository(std::move(repository)), m_physical(std::move(physical))
{
    if (!m_repository) {
        throw std::invalid_argument("ASSET_PARAM_ERROR: repository is null");
    }
}

PhysicalPreflightResult AssetServiceImpl::preflightPhysicalAssetPackage(std::string_view opaqueGrantId) const noexcept
{
    if (!m_physical) return {PhysicalPreflightStatus::NotVerified, PhysicalPreflightError::SourceUnverified, {}};
    return m_physical->preflight(opaqueGrantId);
}

std::int64_t AssetServiceImpl::nowEpochSec()
{
    return std::chrono::duration_cast<std::chrono::seconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
}

std::string AssetServiceImpl::generateAssetId()
{
    return randomId("asset");
}

std::string AssetServiceImpl::generatePackageId()
{
    return randomId("asset-package");
}

std::string AssetServiceImpl::bumpPatchVersion(std::string_view version)
{
    int major = 0;
    int minor = 0;
    int patch = 0;
    char dot1 = 0;
    char dot2 = 0;
    std::istringstream input{std::string(version)};
    if ((input >> major >> dot1 >> minor >> dot2 >> patch) && dot1 == '.' && dot2 == '.') {
        return std::to_string(major) + "." + std::to_string(minor) + "." + std::to_string(patch + 1);
    }
    return "1.0.1";
}

domain::engineering::EngineeringAsset AssetServiceImpl::createAsset(
    std::string_view assetName,
    std::string_view assetType,
    std::string_view modelPayloadJson,
    std::string_view createdBy)
{
    requireNotEmpty(assetName, "ASSET_PARAM_ERROR: assetName is empty");
    requireNotEmpty(assetType, "ASSET_PARAM_ERROR: assetType is empty");
    requireNotEmpty(modelPayloadJson, "ASSET_PARAM_ERROR: modelPayloadJson is empty");
    requireNotEmpty(createdBy, "ASSET_PARAM_ERROR: createdBy is empty");
    if (!isSupportedAssetType(assetType)) {
        throw std::runtime_error("ASSET_TYPE_UNSUPPORTED: unsupported asset type");
    }

    const auto now = nowEpochSec();
    domain::engineering::EngineeringAsset asset;
    asset.assetId = generateAssetId();
    asset.assetName = std::string(assetName);
    asset.assetType = std::string(assetType);
    asset.assetVersion = "1.0.0";
    asset.status = "draft";
    asset.modelPayloadJson = std::string(modelPayloadJson);
    asset.compatibility.schemaVersion = "1";
    asset.metadata.createdBy = std::string(createdBy);
    asset.metadata.updatedBy = std::string(createdBy);
    asset.metadata.createdAt = now;
    asset.metadata.updatedAt = now;
    return m_repository->createAsset(asset);
}

domain::engineering::EngineeringAsset AssetServiceImpl::updateAsset(
    std::string_view assetId,
    std::string_view baseVersion,
    std::string_view modelPayloadJson,
    std::string_view updatedBy,
    std::string_view changeSummary)
{
    requireNotEmpty(assetId, "ASSET_PARAM_ERROR: assetId is empty");
    requireNotEmpty(baseVersion, "ASSET_PARAM_ERROR: baseVersion is empty");
    requireNotEmpty(modelPayloadJson, "ASSET_PARAM_ERROR: modelPayloadJson is empty");
    requireNotEmpty(updatedBy, "ASSET_PARAM_ERROR: updatedBy is empty");
    requireNotEmpty(changeSummary, "ASSET_PARAM_ERROR: changeSummary is empty");

    auto asset = m_repository->getAsset(assetId);
    if (!asset) {
        throw std::runtime_error("ASSET_NOT_FOUND: asset not found");
    }
    if (asset->status != "draft") {
        throw std::runtime_error("ASSET_STATE_CONFLICT: only draft asset can be updated");
    }

    asset->assetVersion = bumpPatchVersion(asset->assetVersion);
    asset->modelPayloadJson = std::string(modelPayloadJson);
    asset->metadata.updatedBy = std::string(updatedBy);
    asset->metadata.updatedAt = nowEpochSec();
    return m_repository->saveAsset(*asset, baseVersion);
}

std::optional<domain::engineering::EngineeringAsset> AssetServiceImpl::getAsset(
    std::string_view assetId) const
{
    return m_repository->getAsset(assetId);
}

std::vector<domain::engineering::EngineeringAsset> AssetServiceImpl::listAssets() const
{
    return m_repository->listAssets();
}

domain::engineering::EngineeringAsset AssetServiceImpl::releaseAsset(
    std::string_view assetId,
    std::string_view baseVersion,
    std::string_view releasedBy)
{
    requireNotEmpty(releasedBy, "ASSET_PARAM_ERROR: releasedBy is empty");
    auto asset = m_repository->getAsset(assetId);
    if (!asset) {
        throw std::runtime_error("ASSET_NOT_FOUND: asset not found");
    }
    asset->status = "released";
    asset->metadata.updatedBy = std::string(releasedBy);
    asset->metadata.updatedAt = nowEpochSec();
    return m_repository->saveAsset(*asset, baseVersion);
}

domain::engineering::EngineeringAsset AssetServiceImpl::deprecateAsset(
    std::string_view assetId,
    std::string_view baseVersion,
    std::string_view reason,
    std::string_view deprecatedBy)
{
    requireNotEmpty(reason, "ASSET_PARAM_ERROR: reason is empty");
    requireNotEmpty(deprecatedBy, "ASSET_PARAM_ERROR: deprecatedBy is empty");
    auto asset = m_repository->getAsset(assetId);
    if (!asset) {
        throw std::runtime_error("ASSET_NOT_FOUND: asset not found");
    }
    asset->status = "deprecated";
    asset->metadata.updatedBy = std::string(deprecatedBy);
    asset->metadata.updatedAt = nowEpochSec();
    return m_repository->saveAsset(*asset, baseVersion);
}

domain::engineering::AssetPackage AssetServiceImpl::createAssetPackage(
    std::string_view packageName,
    std::string_view packageType,
    const std::vector<domain::engineering::AssetManifestItem>& assetRefs,
    std::string_view createdBy)
{
    requireNotEmpty(packageName, "ASSET_PARAM_ERROR: packageName is empty");
    requireNotEmpty(packageType, "ASSET_PARAM_ERROR: packageType is empty");
    requireNotEmpty(createdBy, "ASSET_PARAM_ERROR: createdBy is empty");
    if (!isSupportedPackageType(packageType)) {
        throw std::runtime_error("ASSET_PACKAGE_INVALID: unsupported package type");
    }

    const auto now = nowEpochSec();
    domain::engineering::AssetPackage package;
    package.packageId = generatePackageId();
    package.packageName = std::string(packageName);
    package.packageType = std::string(packageType);
    package.packageVersion = "1.0.0";
    package.status = "draft";
    package.assetRefs = assetRefs;
    package.manifest.packageId = package.packageId;
    package.manifest.packageType = package.packageType;
    package.manifest.assets = assetRefs;
    package.manifest.createdAt = now;
    package.compatibility.schemaVersion = "1";
    package.metadata.createdBy = std::string(createdBy);
    package.metadata.updatedBy = std::string(createdBy);
    package.metadata.createdAt = now;
    package.metadata.updatedAt = now;
    return m_repository->createAssetPackage(package);
}

std::optional<domain::engineering::AssetPackage> AssetServiceImpl::getAssetPackage(
    std::string_view packageId) const
{
    return m_repository->getAssetPackage(packageId);
}

std::vector<domain::engineering::AssetPackage> AssetServiceImpl::listAssetPackages() const
{
    return m_repository->listAssetPackages();
}

domain::engineering::AssetPackageValidationResult AssetServiceImpl::validateAssetPackage(
    std::string_view packageId) const
{
    auto package = m_repository->getAssetPackage(packageId);
    if (!package) {
        domain::engineering::AssetPackageValidationResult result;
        result.packageId = std::string(packageId);
        result.passed = false;
        result.summary = "asset package not found";
        result.items.push_back({"error", "ASSET_PACKAGE_NOT_FOUND", "asset package not found", std::string(packageId)});
        return result;
    }
    return runPackageValidation(*package);
}

domain::engineering::AssetPackageValidationResult AssetServiceImpl::runPackageValidation(
    const domain::engineering::AssetPackage& package) const
{
    using domain::engineering::AssetManifestItem;
    using domain::engineering::AssetDependency;
    using domain::engineering::EngineeringAsset;

    domain::engineering::AssetPackageValidationResult result;
    result.packageId = package.packageId;
    const auto reject = [&](const char* code, const char* message, const std::string& sourceId) {
        result.passed = false;
        result.items.push_back({"error", code, message, sourceId});
    };

    if (package.packageId.empty() || package.packageName.empty() ||
        package.packageVersion.empty() || !isSupportedPackageType(package.packageType)) {
        reject("ASSET_PACKAGE_INVALID", "package identity, name, version or type is invalid",
               package.packageId);
    }
    if (package.status != "draft" && package.status != "released") {
        reject("ASSET_STATE_CONFLICT", "package state does not permit use", package.packageId);
    }
    if (package.manifest.manifestVersion != "1" ||
        package.manifest.packageId != package.packageId ||
        package.manifest.packageType != package.packageType) {
        reject("ASSET_MANIFEST_CONFLICT", "manifest identity or contract does not match package",
               package.packageId);
    }
    if (package.assetRefs.empty()) {
        reject("ASSET_PACKAGE_INVALID", "package asset references are empty", package.packageId);
    }
    // The two existing representations of the same membership must agree. No implicit
    // latest-version selection and no duplicate identity (even at different versions).
    const auto indexRefs = [&](const std::vector<AssetManifestItem>& refs) {
        std::map<std::string, const AssetManifestItem*> indexed;
        for (const auto& ref : refs) {
            if (ref.assetId.empty() || ref.assetVersion.empty() ||
                !isSupportedAssetType(ref.assetType)) {
                reject("ASSET_PACKAGE_INVALID", "asset reference id/version is empty or type invalid",
                       package.packageId);
                continue;
            }
            if (!indexed.emplace(ref.assetId, &ref).second) {
                reject("ASSET_MANIFEST_CONFLICT", "duplicate asset identity", ref.assetId);
            }
        }
        return indexed;
    };
    const auto assetRefs = indexRefs(package.assetRefs);
    const auto manifestRefs = indexRefs(package.manifest.assets);
    if (assetRefs.size() != manifestRefs.size()) {
        reject("ASSET_MANIFEST_CONFLICT", "manifest and package membership differ", package.packageId);
    }
    for (const auto& [id, ref] : assetRefs) {
        const auto it = manifestRefs.find(id);
        if (it == manifestRefs.end() || it->second->assetVersion != ref->assetVersion ||
            it->second->assetType != ref->assetType) {
            reject("ASSET_MANIFEST_CONFLICT", "manifest asset identity/version/type differs", id);
        }
    }

    // The repository port supplies versioned records, not physical resource paths or
    // a canonical digest/permission authority. Never accept asserted integrity as proof.
    if (!package.manifest.contentHash.empty()) {
        reject("ASSET_INTEGRITY_NOT_VERIFIED", "declared content hash cannot be verified by asset repository",
               package.packageId);
    }
    if (!package.resourceRefs.empty() || !package.manifest.resources.empty()) {
        reject("ASSET_RESOURCE_NOT_VERIFIED", "declared resources cannot be verified by asset repository",
               package.packageId);
    }

    std::vector<EngineeringAsset> assets;
    try {
        // AssetRepository returns a read-only snapshot under its mutex; all dependency
        // lookups below use this same snapshot rather than chasing changing versions.
        assets = m_repository->listAssets();
    } catch (const std::exception&) {
        reject("ASSET_REPOSITORY_READ_FAILED", "asset repository could not be read", package.packageId);
        result.summary = "failed";
        return result;
    }
    std::map<std::string, const EngineeringAsset*> indexedAssets;
    std::set<std::string> ambiguousAssets;
    for (const auto& asset : assets) {
        if (!indexedAssets.emplace(asset.assetId, &asset).second) {
            ambiguousAssets.insert(asset.assetId);
        }
    }
    const auto resolve = [&](const std::string& id, const std::string& version, bool required)
        -> const EngineeringAsset* {
        if (id.empty() || version.empty()) {
            reject("ASSET_PACKAGE_INVALID", "asset dependency id/version is empty", package.packageId);
            return nullptr;
        }
        if (ambiguousAssets.contains(id)) {
            reject("ASSET_MANIFEST_CONFLICT", "repository asset identity is ambiguous", id);
            return nullptr;
        }
        const auto found = indexedAssets.find(id);
        if (found == indexedAssets.end()) {
            if (required) {
                reject("ASSET_DEPENDENCY_MISSING", "asset reference not found", id);
            }
            return nullptr;
        }
        const auto* asset = found->second;
        if (asset->assetVersion != version) {
            reject("ASSET_VERSION_CONFLICT", "asset version mismatch", id);
            return nullptr;
        }
        if (!isSupportedAssetType(asset->assetType) ||
            (asset->status != "draft" && asset->status != "released")) {
            reject("ASSET_STATE_CONFLICT", "asset type or state does not permit use", id);
            return nullptr;
        }
        return asset;
    };
    const auto resolveDependency = [&](const AssetDependency& dependency) -> const EngineeringAsset* {
        if (dependency.dependencyType != "asset") {
            reject("ASSET_DEPENDENCY_UNSUPPORTED", "dependency type cannot be verified",
                   dependency.targetId);
            return nullptr;
        }
        return resolve(dependency.targetId, dependency.targetVersion, dependency.required);
    };

    // Walk the available records' dependency closure without recursion on untrusted
    // input. Check every pinned edge; optional missing assets are not a required edge.
    std::set<std::string> verifiedAssets;
    std::set<std::string> activeAssets;
    using Frame = std::pair<const EngineeringAsset*, std::size_t>;
    const auto visit = [&](const EngineeringAsset* root) {
        if (!root || verifiedAssets.contains(root->assetId)) {
            return;
        }
        std::vector<Frame> stack;
        const auto push = [&](const EngineeringAsset* asset) {
            if (!asset->resourceRefs.empty()) {
                reject("ASSET_RESOURCE_NOT_VERIFIED", "asset resources cannot be verified by asset repository",
                       asset->assetId);
            }
            activeAssets.insert(asset->assetId);
            stack.emplace_back(asset, 0);
        };
        push(root);
        while (!stack.empty()) {
            auto& [asset, next] = stack.back();
            if (next == asset->dependencies.size()) {
                activeAssets.erase(asset->assetId);
                verifiedAssets.insert(asset->assetId);
                stack.pop_back();
                continue;
            }
            const auto* dependency = resolveDependency(asset->dependencies[next++]);
            if (!dependency) {
                continue;
            }
            if (activeAssets.contains(dependency->assetId)) {
                reject("ASSET_DEPENDENCY_CYCLE", "asset dependency cycle", dependency->assetId);
            } else if (!verifiedAssets.contains(dependency->assetId)) {
                push(dependency);
            }
        }
    };
    for (const auto& ref : package.assetRefs) {
        const auto* asset = resolve(ref.assetId, ref.assetVersion, true);
        if (!asset) {
            continue;
        }
        if (asset->assetType != ref.assetType) {
            reject("ASSET_MANIFEST_CONFLICT", "asset type does not match reference", ref.assetId);
        }
        visit(asset);
    }
    for (const auto& dependency : package.manifest.dependencies) {
        visit(resolveDependency(dependency));
    }
    if (result.passed) {
        result.items.push_back({"warning", "ASSET_RECORD_VALIDATION_ONLY",
                                "repository record validation does not establish physical package integrity or permissions",
                                package.packageId});
    }

    result.summary = result.passed ? "passed" : "failed";
    return result;
}

domain::engineering::AssetInstantiationResult AssetServiceImpl::instantiateAssetPackage(
    std::string_view packageId,
    std::string_view packageVersion,
    std::string_view targetProjectId,
    std::string_view requestedBy) const
{
    requireNotEmpty(targetProjectId, "ASSET_PARAM_ERROR: targetProjectId is empty");
    requireNotEmpty(requestedBy, "ASSET_PARAM_ERROR: requestedBy is empty");
    auto package = m_repository->getAssetPackage(packageId);
    if (!package) {
        throw std::runtime_error("ASSET_PACKAGE_NOT_FOUND: package not found");
    }
    if (package->packageVersion != packageVersion) {
        throw std::runtime_error("ASSET_PACKAGE_VERSION_CONFLICT: package version conflict");
    }
    auto validation = runPackageValidation(*package);
    if (!validation.passed) {
        throw std::runtime_error("ASSET_INSTANTIATION_FAILED: package validation failed");
    }
    domain::engineering::AssetInstantiationResult result;
    result.packageId = package->packageId;
    result.packageVersion = package->packageVersion;
    result.targetProjectId = std::string(targetProjectId);
    result.assetReferenceJson = makeAssetReferenceJson(*package, targetProjectId);
    result.modelFragmentsJson = makeModelFragmentsJson(*package);
    result.resourceRefs = package->resourceRefs;
    result.warnings = std::move(validation.items);
    return result;
}

}  // namespace huayan::service::engineeringasset

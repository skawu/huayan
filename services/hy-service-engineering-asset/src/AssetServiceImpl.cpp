#include "AssetServiceImpl.h"

#include <chrono>
#include <random>
#include <sstream>
#include <stdexcept>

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
    std::unique_ptr<application::engineering::IAssetRepository> repository)
    : m_repository(std::move(repository))
{
    if (!m_repository) {
        throw std::invalid_argument("ASSET_PARAM_ERROR: repository is null");
    }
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
    domain::engineering::AssetPackageValidationResult result;
    result.packageId = package.packageId;
    result.passed = true;
    if (package.packageName.empty()) {
        result.passed = false;
        result.items.push_back({"error", "ASSET_PACKAGE_INVALID", "package name is empty", package.packageId});
    }
    if (package.packageType.empty()) {
        result.passed = false;
        result.items.push_back({"error", "ASSET_PACKAGE_INVALID", "package type is empty", package.packageId});
    }
    for (const auto& ref : package.assetRefs) {
        if (ref.assetId.empty()) {
            result.passed = false;
            result.items.push_back({"error", "ASSET_PACKAGE_INVALID", "asset reference id is empty", package.packageId});
            continue;
        }
        auto existing = m_repository->getAsset(ref.assetId);
        if (!existing) {
            result.passed = false;
            result.items.push_back({"error", "ASSET_DEPENDENCY_MISSING", "asset reference not found", ref.assetId});
        } else if (existing->assetVersion != ref.assetVersion) {
            result.passed = false;
            result.items.push_back({"error", "ASSET_VERSION_CONFLICT", "asset version mismatch", ref.assetId});
        }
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
    return result;
}

}  // namespace huayan::service::engineeringasset

#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace huayan::domain::engineering {

struct AssetResourceRef {
    std::string resourceId;
    std::string resourceVersion;
    std::string usageType;
};

struct AssetDependency {
    std::string dependencyType;
    std::string targetId;
    std::string targetVersion;
    bool required{true};
};

struct AssetCompatibility {
    std::string schemaVersion;
    std::string minRuntimeVersion;
    std::string maxRuntimeVersion;
};

struct AssetMetadata {
    std::string createdBy;
    std::string updatedBy;
    std::int64_t createdAt{0};
    std::int64_t updatedAt{0};
    std::vector<std::string> tags;
    std::string industry;
    std::string scenario;
};

struct EngineeringAsset {
    std::string assetId;
    std::string assetName;
    std::string assetType;
    std::string assetVersion;
    std::string status{"draft"};
    std::string modelPayloadJson;
    std::vector<AssetResourceRef> resourceRefs;
    std::vector<AssetDependency> dependencies;
    AssetCompatibility compatibility;
    AssetMetadata metadata;
};

struct AssetManifestItem {
    std::string assetId;
    std::string assetVersion;
    std::string assetType;
};

struct AssetManifest {
    std::string manifestVersion{"1"};
    std::string packageId;
    std::string packageType;
    std::vector<AssetManifestItem> assets;
    std::vector<AssetDependency> dependencies;
    std::vector<AssetResourceRef> resources;
    std::string contentHash;
    std::int64_t createdAt{0};
};

struct AssetPackageEntryPoint {
    std::string entryPointId;
    std::string entryPointName;
    std::string entryPointType;
};

struct AssetPackage {
    std::string packageId;
    std::string packageName;
    std::string packageType;
    std::string packageVersion;
    std::string status{"draft"};
    AssetManifest manifest;
    std::vector<AssetManifestItem> assetRefs;
    std::vector<AssetResourceRef> resourceRefs;
    std::vector<AssetPackageEntryPoint> entryPoints;
    AssetCompatibility compatibility;
    AssetMetadata metadata;
};

struct AssetValidationItem {
    std::string severity;
    std::string code;
    std::string message;
    std::string sourceId;
};

struct AssetPackageValidationResult {
    std::string packageId;
    bool passed{true};
    std::vector<AssetValidationItem> items;
    std::string summary;
};

struct AssetInstantiationResult {
    std::string packageId;
    std::string packageVersion;
    std::string targetProjectId;
    std::string assetReferenceJson;
    std::string modelFragmentsJson;
    std::vector<AssetResourceRef> resourceRefs;
    std::vector<AssetValidationItem> warnings;
};

}  // namespace huayan::domain::engineering

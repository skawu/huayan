#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace huayan::service::engineeringasset {

// B1 only: syntactic manifest and digest contract. No source, authorization,
// filesystem, schema/profile trust, content-type decoding or package acceptance.
enum class PhysicalManifestError {
    None, FormatUnsupported, SchemaInvalid, ResourceLimit, PathUnsafe,
    DuplicateIdentity, ContentMismatch, IoFailure
};
std::string_view physicalManifestErrorCode(PhysicalManifestError error) noexcept;

struct PhysicalResource {
    std::string path, kind, id, version, usageType;
    std::uint64_t bytes{};
    std::string sha256;
};
struct PhysicalDependency {
    std::string sourceKind, sourceId, packageId, packageVersion, packageDigest;
};

struct ParsedPhysicalManifest {
    std::string schemaVersion, packageId, packageVersion, packageType;
    std::string sourceKind, sourceId, licenseId, definitionProfile;
    std::uint32_t preflightVersion{};
    std::string componentSchema, kitSchema, templateSchema;
    std::vector<PhysicalResource> resources;
    std::vector<PhysicalDependency> dependencies;
    std::string rawManifestDigest, packageDigest;
};
struct PhysicalManifestParseResult {
    PhysicalManifestError error{PhysicalManifestError::None};
    std::optional<ParsedPhysicalManifest> manifest;
};

bool isPhysicalResourcePath(std::string_view path) noexcept;
PhysicalManifestParseResult parsePhysicalManifest(std::string_view bytes);
// Checks size and SHA-256 of provided bytes only. No disk or content semantics.
PhysicalManifestError verifyPhysicalResourceBytes(const PhysicalResource& resource,
                                                  std::string_view bytes);
} // namespace huayan::service::engineeringasset

#include "PackageServiceImpl.h"

#include "FormalRuntimePackageProducer.h"
#include "ReleaseAuthority.h"
#include "runtime_native/ReleaseRevisionSequence.h"
#include "runtime_native/RuntimePackageAdmission.h"

#include <rapidjson/document.h>

#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string_view>

namespace huayan::service::engineeringpackage {

namespace {

void requireNotEmpty(std::string_view value, const char* code)
{
    if (value.empty()) throw std::runtime_error(code);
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

std::string jsonEscape(const std::string& s)
{
    std::string out;
    out.reserve(s.size() + 4);
    for (char c : s) {
        switch (c) {
        case '"': out += "\\\""; break;
        case '\\': out += "\\\\"; break;
        case '\n': out += "\\n"; break;
        case '\r': out += "\\r"; break;
        case '\t': out += "\\t"; break;
        default: out += c; break;
        }
    }
    return out;
}

std::string readTextFile(const std::filesystem::path& p)
{
    std::ifstream in(p, std::ios::binary);
    if (!in) return {};
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

std::filesystem::path pathFromUtf8(std::string_view value)
{
    if (value.empty()) return {};
    const auto* begin = reinterpret_cast<const char8_t*>(value.data());
    return std::filesystem::path(std::u8string(begin, begin + value.size()));
}

std::string pathToUtf8(const std::filesystem::path& path)
{
    const auto value = path.u8string();
    return std::string(reinterpret_cast<const char*>(value.data()), value.size());
}

bool manifestMatchesRecord(const std::string& manifest,
                           const domain::engineering::RuntimePackage& record)
{
    namespace rt = huayan::infrastructure::runtime;
    rapidjson::Document doc;
    doc.Parse(manifest.data(), manifest.size());
    if (doc.HasParseError() || !doc.IsObject()) return false;
    const auto sourceIt = doc.FindMember("source");
    if (sourceIt == doc.MemberEnd() || !sourceIt->value.IsObject()) return false;
    const auto& source = sourceIt->value;
    const auto matches = [&source](const char* key, const std::string& expected) {
        const auto it = source.FindMember(key);
        return it != source.MemberEnd() && it->value.IsString()
            && std::string_view(it->value.GetString(), it->value.GetStringLength()) == expected;
    };
    const auto sequence = rt::readRevisionSequence(source, "projectRevision");
    return matches("projectId", record.projectId)
        && matches("releaseBaselineId", record.releaseBaselineId)
        && record.projectRevision > 0 && sequence
        && *sequence == static_cast<std::uint64_t>(record.projectRevision);
}

domain::engineering::PackageValidationResult validateFormalRecord(
    const domain::engineering::RuntimePackage& pkg,
    const std::filesystem::path& directory)
{
    namespace rt = huayan::infrastructure::runtime;
    domain::engineering::PackageValidationResult result;
    result.packageId = pkg.packageId;
    result.passed = false;
    const auto reject = [&result, &pkg](std::string code, std::string message) {
        result.items.push_back({"error", std::move(code), std::move(message), pkg.packageId});
    };

    if (pkg.formalPackageDir.empty()) {
        reject("PACKAGE_FORMAL_ADMISSION_UNAVAILABLE", "legacy summary is not a formal RuntimePackage");
        result.summary = "failed";
        return result;
    }
    if (directory.empty() || pkg.packageId.empty() || pkg.packageVersion.empty()
        || pkg.projectId.empty() || pkg.projectRevision <= 0 || pkg.snapshotId.empty()
        || pkg.releaseBaselineId.empty() || pkg.manifestJson.empty()
        || pkg.packageDigest.size() != 64 || pkg.contentHash != pkg.packageDigest) {
        reject("PACKAGE_FORMAL_RECORD_INVALID", "formal package record has missing or inconsistent identity");
        result.summary = "failed";
        return result;
    }
    for (const auto& ref : pkg.assetRefs) {
        if (ref.status == "missing") reject("PACKAGE_ASSET_MISSING", "asset missing: " + ref.assetId);
        if (ref.status == "version_conflict") {
            reject("PACKAGE_ASSET_VERSION_CONFLICT", "asset version mismatch: " + ref.assetId);
        }
    }
    if (!result.items.empty()) {
        result.summary = "failed";
        return result;
    }

    try {
        const rt::RuntimePackageAdmission native;
        const auto admitted = native.admit(directory);
        if (!admitted.admitted || !admitted.package) {
            reject("PACKAGE_FORMAL_ADMISSION_FAILED", "native RuntimePackage admission refused the directory");
            for (const auto& d : admitted.diagnostics) {
                result.items.push_back({"error", d.code, d.message, d.path});
            }
            result.summary = "failed";
            return result;
        }
        const auto& actual = *admitted.package;
        if (actual.packageId != pkg.packageId || actual.packageVersion != pkg.packageVersion
            || actual.snapshotId != pkg.snapshotId || actual.packageDigest != pkg.packageDigest
            || actual.manifestJson != pkg.manifestJson
            || !manifestMatchesRecord(actual.manifestJson, pkg)) {
            reject("PACKAGE_FORMAL_RECORD_MISMATCH", "verified package identity differs from repository record");
            result.summary = "failed";
            return result;
        }
    } catch (const std::exception& e) {
        reject("PACKAGE_FORMAL_ADMISSION_FAILED", e.what());
        result.summary = "failed";
        return result;
    }

    result.passed = true;
    result.summary = "passed";
    return result;
}

}  // namespace

PackageServiceImpl::PackageServiceImpl(
    std::unique_ptr<application::engineering::IPackageRepository> repository,
    std::unique_ptr<application::engineering::IProjectServiceClient> projectClient,
    std::unique_ptr<application::engineering::IAssetServiceClient> assetClient)
    : m_repository(std::move(repository))
    , m_projectClient(std::move(projectClient))
    , m_assetClient(std::move(assetClient))
{
    if (!m_repository)
        throw std::invalid_argument("PACKAGE_PARAM_ERROR: repository is null");
    if (!m_projectClient)
        throw std::invalid_argument("PACKAGE_PARAM_ERROR: projectClient is null");
    if (!m_assetClient)
        throw std::invalid_argument("PACKAGE_PARAM_ERROR: assetClient is null");
}

std::int64_t PackageServiceImpl::nowEpochSec()
{
    return std::chrono::duration_cast<std::chrono::seconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
}

std::string PackageServiceImpl::generatePackageId()
{
    return randomId("pkg");
}

std::string PackageServiceImpl::generateBuildId()
{
    return randomId("build");
}

std::string PackageServiceImpl::computeContentHash(const std::string& data)
{
    auto h = std::hash<std::string>{}(data);
    std::ostringstream oss;
    oss << std::hex << h;
    return oss.str();
}

std::string PackageServiceImpl::bumpPatchVersion(std::string_view version)
{
    int major = 0, minor = 0, patch = 0;
    char dot1 = 0, dot2 = 0;
    std::istringstream input{std::string(version)};
    if ((input >> major >> dot1 >> minor >> dot2 >> patch) && dot1 == '.' && dot2 == '.')
        return std::to_string(major) + "." + std::to_string(minor) + "." + std::to_string(patch + 1);
    return "1.0.1";
}

domain::engineering::PackageBuildResult PackageServiceImpl::buildRuntimePackage(
    std::string_view snapshotId,
    std::string_view idempotencyKey,
    std::string_view createdBy)
{
    requireNotEmpty(snapshotId, "PACKAGE_PARAM_ERROR: snapshotId is empty");
    requireNotEmpty(createdBy, "PACKAGE_PARAM_ERROR: createdBy is empty");

    // 幂等性检查
    if (!idempotencyKey.empty()) {
        auto existing = m_repository->findByIdempotencyKey(idempotencyKey);
        if (existing.has_value()) {
            domain::engineering::PackageBuildResult result;
            result.packageId = existing->packageId;
            result.packageVersion = existing->packageVersion;
            result.status = existing->status;
            result.contentHash = existing->contentHash;
            result.createdAt = existing->createdAt;
            result.updatedAt = existing->updatedAt;
            return result;
        }
    }

    const auto now = nowEpochSec();

    domain::engineering::PackageBuildRecord record;
    record.buildId = generateBuildId();
    record.status = "building";
    record.idempotencyKey = std::string(idempotencyKey);
    record.startedAt = now;
    m_repository->saveBuildRecord(record);

    try {
        // 1. 获取快照
        domain::engineering::ProjectSnapshot snapshot;
        try {
            snapshot = m_projectClient->getSnapshot(snapshotId);
        } catch (const std::exception&) {
            throw std::runtime_error("PACKAGE_SNAPSHOT_NOT_FOUND: snapshot not found");
        }

        // 2. 校验工程
        auto validation = m_projectClient->validateProject(snapshot.projectId);
        if (!validation.blockers.empty()) {
            record.status = "failed";
            record.errorCode = "PACKAGE_PROJECT_VALIDATION_FAILED";
            record.errorMessage = "project validation has blockers";
            record.finishedAt = nowEpochSec();
            m_repository->saveBuildRecord(record);

            domain::engineering::PackageBuildResult result;
            result.status = "failed";
            result.errorCode = "PACKAGE_PROJECT_VALIDATION_FAILED";
            result.errorMessage = "project validation has blockers";
            return result;
        }

        // 3. 校验资产引用
        std::vector<domain::engineering::PackageAssetVersionRef> assetRefs;
        for (const auto& ref : snapshot.assetReferences) {
            domain::engineering::PackageAssetVersionRef ar;
            ar.assetId = ref.assetId;
            ar.assetVersion = ref.assetVersion;
            ar.assetType = "component-asset";

            auto asset = m_assetClient->getAsset(ref.assetId);
            if (!asset.has_value()) {
                ar.status = "missing";
                assetRefs.push_back(std::move(ar));
                record.status = "failed";
                record.errorCode = "PACKAGE_ASSET_MISSING";
                record.errorMessage = "asset not found: " + ref.assetId;
                record.finishedAt = nowEpochSec();
                m_repository->saveBuildRecord(record);

                domain::engineering::PackageBuildResult result;
                result.status = "failed";
                result.errorCode = "PACKAGE_ASSET_MISSING";
                result.errorMessage = "asset not found: " + ref.assetId;
                return result;
            }
            if (asset->assetVersion != ref.assetVersion) {
                ar.status = "version_conflict";
                assetRefs.push_back(std::move(ar));
                record.status = "failed";
                record.errorCode = "PACKAGE_ASSET_VERSION_CONFLICT";
                record.errorMessage = "asset version mismatch: " + ref.assetId;
                record.finishedAt = nowEpochSec();
                m_repository->saveBuildRecord(record);

                domain::engineering::PackageBuildResult result;
                result.status = "failed";
                result.errorCode = "PACKAGE_ASSET_VERSION_CONFLICT";
                result.errorMessage = "asset version mismatch: " + ref.assetId;
                return result;
            }
            ar.status = "resolved";
            assetRefs.push_back(std::move(ar));
        }

        // 4. 构建 manifest JSON
        auto pkgId = generatePackageId();
        std::ostringstream manifestJson;
        manifestJson << "{"
            << "\"schemaVersion\":\"1\","
            << "\"packageId\":\"" << jsonEscape(pkgId) << "\","
            << "\"projectId\":\"" << jsonEscape(snapshot.projectId) << "\","
            << "\"projectRevision\":" << snapshot.revision << ","
            << "\"snapshotId\":\"" << jsonEscape(snapshot.snapshotId) << "\","
            << "\"idempotencyKey\":\"" << jsonEscape(std::string(idempotencyKey)) << "\","
            << "\"createdAt\":" << now
            << "}";

        // 5. 构建 model bundle JSON
        std::ostringstream bundleJson;
        bundleJson << "{"
            << "\"snapshotId\":\"" << jsonEscape(snapshot.snapshotId) << "\","
            << "\"projectId\":\"" << jsonEscape(snapshot.projectId) << "\","
            << "\"revision\":" << snapshot.revision << ","
            << "\"objectCount\":" << snapshot.model.objects.size() << ","
            << "\"createdAt\":" << snapshot.createdAt
            << "}";

        // 6. 计算 contentHash
        std::string contentData = manifestJson.str() + bundleJson.str();
        auto contentHash = computeContentHash(contentData);

        // 7. 创建 RuntimePackage
        domain::engineering::RuntimePackage pkg;
        pkg.packageId = pkgId;
        pkg.packageVersion = "1.0.0";
        pkg.status = "built";
        pkg.projectId = snapshot.projectId;
        pkg.projectRevision = snapshot.revision;
        pkg.snapshotId = std::string(snapshotId);
        pkg.idempotencyKey = std::string(idempotencyKey);
        pkg.contentHash = contentHash;
        pkg.assetRefs = std::move(assetRefs);
        pkg.modelBundleJson = bundleJson.str();
        pkg.manifestJson = manifestJson.str();
        pkg.createdBy = std::string(createdBy);
        pkg.createdAt = now;
        pkg.updatedAt = now;

        pkg = m_repository->createPackage(pkg);

        record.status = "built";
        record.packageId = pkg.packageId;
        record.finishedAt = nowEpochSec();
        m_repository->saveBuildRecord(record);

        domain::engineering::PackageBuildResult result;
        result.packageId = pkg.packageId;
        result.packageVersion = pkg.packageVersion;
        result.status = "built";
        result.contentHash = contentHash;
        result.createdAt = now;
        result.updatedAt = now;
        return result;

    } catch (const std::runtime_error& ex) {
        std::string msg(ex.what());
        record.status = "failed";
        record.finishedAt = nowEpochSec();

        auto colon = msg.find(':');
        if (colon != std::string::npos) {
            record.errorCode = msg.substr(0, colon);
            record.errorMessage = msg.substr(colon + 2);
        } else {
            record.errorCode = "PACKAGE_BUILD_FAILED";
            record.errorMessage = msg;
        }
        m_repository->saveBuildRecord(record);

        domain::engineering::PackageBuildResult result;
        result.status = "failed";
        result.errorCode = record.errorCode;
        result.errorMessage = record.errorMessage;
        return result;
    }
}

domain::engineering::PackageBuildResult PackageServiceImpl::buildFormalRuntimePackage(
    std::string_view canonicalSourceJson,
    std::string_view outputDir,
    const ReleaseApprovalRecord& approval)
{
    requireNotEmpty(canonicalSourceJson, "PACKAGE_PARAM_ERROR: canonicalSourceJson is empty");
    requireNotEmpty(outputDir, "PACKAGE_PARAM_ERROR: outputDir is empty");
    domain::engineering::PackageBuildResult result;
    // B1 (P0-G): a caller-controlled approval LABEL is not authorization. This service
    // deliberately holds NO signing private key, so it can never mint a valid release
    // bundle. Production publishing must go through the controlled signer
    // (--issue-approval -> --sign-release) and then
    // buildFormalRuntimePackageFromSignedBundle() / --publish-signed.
    (void)approval;
    result.status = "failed";
    result.errorCode = "RELEASE_APPROVAL_REQUIRED";
    result.errorMessage = "a release bundle signed by the controlled signer is required; "
                          "an operator-supplied approval label cannot authorize signing";
    return result;
}

domain::engineering::PackageBuildResult PackageServiceImpl::buildFormalRuntimePackageFromSignedBundle(
    std::string_view canonicalSourceJson,
    std::string_view outputDir,
    const ReleaseAuthorityBundle& bundle)
{
    requireNotEmpty(canonicalSourceJson, "PACKAGE_PARAM_ERROR: canonicalSourceJson is empty");
    requireNotEmpty(outputDir, "PACKAGE_PARAM_ERROR: outputDir is empty");

    const auto now = nowEpochSec();

    // P0-D (B.5): the production path uses the SAME conforming Producer that the
    // native #2966 RuntimePackageAdmission admits. No self-built verifier, no legacy
    // manifest fallback here — if the source cannot be packaged into the frozen
    // contract the result is fail-closed.
    const std::string source = std::string(canonicalSourceJson);
    // B1 verify-only: the signatures arrive from the controlled signer (out-of-process).
    // ReleaseAuthority::verify re-checks them with the embedded PUBLIC key; freeze()
    // additionally binds them to THIS exact source, so a replayed/tampered bundle is
    // rejected without this service ever loading a signing private key.
    if (!ReleaseAuthority::verify(bundle)) {
        domain::engineering::PackageBuildResult result;
        result.status = "failed";
        result.errorCode = "RELEASE_AUTHORITY_UNVERIFIED";
        result.errorMessage = "signed release bundle does not verify against the release authority";
        return result;
    }
    const auto r = m_formalProducer.produceFromSource(
        source, std::filesystem::path(outputDir), bundle.approval.approver, bundle);

    domain::engineering::PackageBuildResult result;
    result.createdAt = now;
    result.updatedAt = now;

    if (!r.ok) {
        result.status = "failed";
        // Propagate the Producer's specific code (candidate/unauthorized/binding/type/...)
        // instead of masking every failure as a generic build error.
        result.errorCode = r.errorCode.empty() ? "PACKAGE_FORMAL_BUILD_FAILED" : r.errorCode;
        result.errorMessage = r.error;
        return result;
    }

    std::error_code canonicalEc;
    const auto formalDir = std::filesystem::canonical(pathFromUtf8(r.packageDir), canonicalEc);
    if (canonicalEc) {
        result.status = "failed";
        result.errorCode = "PACKAGE_FORMAL_BUILD_FAILED";
        result.errorMessage = "cannot resolve formal package directory: " + canonicalEc.message();
        return result;
    }

    // Persist a RuntimePackage record so the release flow (get/validate/export) can
    // find it by the native packageId and carry the verifiable packageDigest forward.
    // E2: snapshotId / projectRevision / releaseBaselineId / formalPackageDir are
    // REQUIRED for runValidation() to pass and for export of the exact directory
    // package — without them the record can be "built" yet fail validation.
    domain::engineering::RuntimePackage pkg;
    pkg.packageId = r.packageId;
    pkg.packageVersion = "1.0.0";
    pkg.status = "built";
    pkg.projectId = r.projectId;
    pkg.projectRevision = static_cast<std::int64_t>(r.projectRevision);
    pkg.snapshotId = r.snapshotId;
    pkg.packageDigest = r.packageDigest;
    pkg.releaseBaselineId = r.releaseBaselineId;
    pkg.formalPackageDir = pathToUtf8(formalDir);
    pkg.contentHash = r.packageDigest;  // native integrity digest is the package content hash
    pkg.manifestJson = readTextFile(pathFromUtf8(r.manifestPath));
    // B1 (P0-G): the release author is the approver bound into the SIGNED bundle,
    // not a free parameter supplied by the caller.
    pkg.createdBy = bundle.approval.approver;
    pkg.createdAt = now;
    pkg.updatedAt = now;
    pkg = m_repository->createPackage(pkg);

    result.packageId = pkg.packageId;
    result.packageVersion = pkg.packageVersion;
    result.status = "built";
    result.contentHash = pkg.contentHash;
    result.packageDigest = pkg.packageDigest;
    result.createdAt = now;
    result.updatedAt = now;
    return result;
}

std::optional<domain::engineering::RuntimePackage> PackageServiceImpl::getRuntimePackage(
    std::string_view packageId) const
{
    return m_repository->getPackage(packageId);
}

std::vector<domain::engineering::RuntimePackage> PackageServiceImpl::listRuntimePackages() const
{
    return m_repository->listPackages();
}

domain::engineering::PackageValidationResult PackageServiceImpl::validateRuntimePackage(
    std::string_view packageId) const
{
    auto pkg = m_repository->getPackage(packageId);
    if (!pkg.has_value()) {
        domain::engineering::PackageValidationResult r;
        r.packageId = std::string(packageId);
        r.passed = false;
        r.items.push_back({"error", "PACKAGE_PARAM_ERROR", "package not found", std::string(packageId)});
        r.summary = "failed";
        return r;
    }
    return runValidation(*pkg);
}

domain::engineering::PackageValidationResult PackageServiceImpl::runValidation(
    const domain::engineering::RuntimePackage& pkg) const
{
    if (!pkg.formalPackageDir.empty()) {
        return validateFormalRecord(pkg, pathFromUtf8(pkg.formalPackageDir));
    }

    domain::engineering::PackageValidationResult result;
    result.packageId = pkg.packageId;
    result.passed = false;
    result.items.push_back({"error", "PACKAGE_FORMAL_ADMISSION_UNAVAILABLE",
        "legacy summary is not a formal RuntimePackage", pkg.packageId});

    if (pkg.packageId.empty()) {
        result.passed = false;
        result.items.push_back({"error", "PACKAGE_PARAM_ERROR", "packageId is empty", ""});
    }
    if (pkg.projectId.empty()) {
        result.passed = false;
        result.items.push_back({"error", "PACKAGE_PARAM_ERROR", "projectId is empty", pkg.packageId});
    }
    if (pkg.snapshotId.empty()) {
        result.passed = false;
        result.items.push_back({"error", "PACKAGE_PARAM_ERROR", "snapshotId is empty", pkg.packageId});
    }
    if (pkg.manifestJson.empty()) {
        result.passed = false;
        result.items.push_back({"error", "PACKAGE_PARAM_ERROR", "manifest is empty", pkg.packageId});
    }
    if (pkg.contentHash.empty()) {
        result.passed = false;
        result.items.push_back({"error", "PACKAGE_BUILD_FAILED", "contentHash is empty", pkg.packageId});
    }

    for (const auto& ref : pkg.assetRefs) {
        if (ref.status == "missing") {
            result.passed = false;
            result.items.push_back({"error", "PACKAGE_ASSET_MISSING",
                "asset missing: " + ref.assetId, ref.assetId});
        }
        if (ref.status == "version_conflict") {
            result.passed = false;
            result.items.push_back({"error", "PACKAGE_ASSET_VERSION_CONFLICT",
                "asset version mismatch: " + ref.assetId, ref.assetId});
        }
    }

    result.summary = result.passed ? "passed" : "failed";
    return result;
}

domain::engineering::PackageExportResult PackageServiceImpl::exportRuntimePackage(
    std::string_view packageId,
    std::string_view exportPath,
    std::string_view exportedBy)
{
    requireNotEmpty(exportPath, "PACKAGE_PARAM_ERROR: exportPath is empty");
    requireNotEmpty(exportedBy, "PACKAGE_PARAM_ERROR: exportedBy is empty");

    auto pkg = m_repository->getPackage(packageId);
    if (!pkg.has_value()) {
        domain::engineering::PackageExportResult r;
        r.packageId = std::string(packageId);
        r.success = false;
        return r;
    }

    // 路径逃逸检查：不允许绝对路径，不允许 ../ 逃逸
    auto fsPath = std::filesystem::path(exportPath);
    if (fsPath.is_absolute()) {
        domain::engineering::PackageExportResult r;
        r.packageId = std::string(packageId);
        r.success = false;
        throw std::runtime_error("PACKAGE_EXPORT_FAILED: absolute path not allowed");
    }
    auto normalized = fsPath.lexically_normal();
    if (normalized.string().find("..") != std::string::npos) {
        domain::engineering::PackageExportResult r;
        r.packageId = std::string(packageId);
        r.success = false;
        throw std::runtime_error("PACKAGE_EXPORT_FAILED: path traversal detected");
    }

    bool ok = false;
    if (!pkg->formalPackageDir.empty()) {
        const auto validation = runValidation(*pkg);
        if (!validation.passed) {
            throw std::runtime_error("PACKAGE_EXPORT_FAILED: formal package validation failed");
        }
        ok = m_repository->exportFormalDirectoryTo(
            *pkg, normalized, [&pkg](const std::filesystem::path& staged) {
                return validateFormalRecord(*pkg, staged).passed;
            });
        if (!ok) {
            throw std::runtime_error("PACKAGE_EXPORT_FAILED: cannot publish formal package");
        }
    } else {
        ok = m_repository->exportPackageTo(*pkg, normalized);
    }

    if (ok) {
        pkg->status = "exported";
        pkg->updatedAt = nowEpochSec();
        (void)m_repository->savePackage(*pkg, pkg->packageVersion);
    }

    domain::engineering::PackageExportResult result;
    result.packageId = std::string(packageId);
    result.exportPath = normalized.string();
    result.exportedAt = nowEpochSec();
    result.success = ok;
    return result;
}

domain::engineering::RuntimePackage PackageServiceImpl::archiveRuntimePackage(
    std::string_view packageId,
    std::string_view baseVersion,
    std::string_view archivedBy)
{
    requireNotEmpty(archivedBy, "PACKAGE_PARAM_ERROR: archivedBy is empty");
    auto pkg = m_repository->getPackage(packageId);
    if (!pkg.has_value())
        throw std::runtime_error("PACKAGE_PARAM_ERROR: package not found");

    pkg->status = "archived";
    pkg->updatedAt = nowEpochSec();
    return m_repository->savePackage(*pkg, baseVersion);
}

}  // namespace huayan::service::engineeringpackage

#include "FormalRuntimePackageProducer.h"

#include "ReleaseBaselineFreeze.h"
#include "runtime_native/FormalRuntimeProjection.h"
#include "runtime_native/RuntimePackageAdmission.h"
#include "runtime_native/PackageDirectoryCommit.h"

#include <rapidjson/document.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

#include <array>
#include <atomic>
#include <chrono>
#include <exception>
#include <fstream>
#include <set>
#include <sstream>
#include <vector>

namespace huayan::service::engineeringpackage {

namespace {

using huayan::infrastructure::runtime::RuntimePackageAdmission;

// #3102 R10：Windows 下 path::string() 是本地 ANSI 字节，中文目录会变成 '?'。
// Producer 的结果路径必须回传 UTF-8，供上层 QString/Qml 无损重建。
std::string utf8Path(const std::filesystem::path& p)
{
    const std::u8string u8 = p.u8string();
    return std::string(reinterpret_cast<const char*>(u8.data()), u8.size());
}

std::string readFile(const std::filesystem::path& p)
{
    std::ifstream in(p, std::ios::binary);
    if (!in) return {};
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

bool writeFile(const std::filesystem::path& p, const std::string& content)
{
    std::ofstream out(p, std::ios::binary | std::ios::trunc);
    if (!out) return false;
    out.write(content.data(), static_cast<std::streamsize>(content.size()));
    out.close();
    return out.good();
}

const rapidjson::Value* memberOf(const rapidjson::Value& object, const char* key)
{
    if (!object.IsObject()) return nullptr;
    const auto it = object.FindMember(key);
    return it == object.MemberEnd() ? nullptr : &it->value;
}

std::string stringOf(const rapidjson::Value& object, const char* key)
{
    const rapidjson::Value* value = memberOf(object, key);
    if (value == nullptr || !value->IsString()) return {};
    return std::string(value->GetString(), value->GetStringLength());
}

std::string uniqueSuffix()
{
    static std::atomic<unsigned long long> counter{0};
    const auto now = std::chrono::steady_clock::now().time_since_epoch().count();
    std::ostringstream out;
    out << now << '-' << counter.fetch_add(1);
    return out.str();
}

FormalPackageResult failure(const std::string& code, const std::string& message)
{
    FormalPackageResult r;
    r.errorCode = code;
    r.error = message;
    return r;
}

}  // namespace

FormalPackageResult FormalRuntimePackageProducer::produce(
    const std::filesystem::path& projectPath,
    const std::filesystem::path& outputDir,
    const std::string& createdBy,
    const ReleaseAuthorityBundle& authority)
{
    const std::string source = readFile(projectPath);
    if (source.empty())
        return failure("PACKAGE_PROJECT_UNREADABLE", "cannot read project: " + projectPath.string());
    return produceFromSource(source, outputDir, createdBy, authority);
}

FormalPackageResult FormalRuntimePackageProducer::produceFromSource(
    const std::string& source,
    const std::filesystem::path& outputDir,
    const std::string& createdBy,
    const ReleaseAuthorityBundle& authority)
{
    using namespace huayan::infrastructure::runtime;

    rapidjson::Document doc;
    doc.Parse(source.c_str());
    if (doc.HasParseError() || !doc.IsObject())
        return failure("PACKAGE_PROJECT_INVALID_JSON", "project is not a valid JSON object");

    const rapidjson::Value* metadata = memberOf(doc, "metadata");
    const rapidjson::Value* content = memberOf(doc, "content");
    if (metadata == nullptr || content == nullptr)
        return failure("PACKAGE_PROJECT_SHAPE_INVALID",
                       "project-document requires metadata and content envelopes");

    const std::string projectId = stringOf(*metadata, "id");
    if (projectId.empty())
        return failure("PACKAGE_PROJECT_SHAPE_INVALID", "metadata.id must be a non-empty string");

    // ---- E1: real, content-complete ReleaseBaseline freeze (fail-closed) ----
    const ReleaseBaselineResult frozen = ReleaseBaselineFreeze::freeze(source, createdBy, authority);
    if (!frozen.ok) {
        FormalPackageResult r = failure(frozen.errorCode, frozen.errorMessage);
        if (frozen.candidate) {
            r.errorCode = "PACKAGE_CANDIDATE_NOT_RELEASED";
            r.error = "revision is a draft candidate (sequence==0); not a released baseline";
        }
        return r;
    }
    const ReleaseBaselineRecord& baseline = frozen.record;

    // ---- ONE deterministic projection for the signed source ----
    // The same header is used by native admission. Unsupported non-empty source
    // semantics fail here; legal ordinary bindings keep all signed execution
    // fields in resources/project.json and their /1 projection here.
    huayan::infrastructure::runtime::RuntimeFormalProjectionResult projection;
    if (!huayan::infrastructure::runtime::buildFormalRuntimeProjection(
            doc, projectId, baseline.sequence, baseline.revisionId, baseline.baselineId,
            createdBy, projection)) {
        return failure(projection.errorCode, projection.errorMessage);
    }

    const std::string snapshotId = baseline.revisionId + "-snapshot";

    rapidjson::StringBuffer snapBuf;
    rapidjson::Writer<rapidjson::StringBuffer> snapW(snapBuf);
    projection.snapshot.Accept(snapW);
    const std::string snapshotJson(snapBuf.GetString(), snapBuf.GetSize());
    const std::string snapshotSha = RuntimePackageAdmission::sha256Hex(snapshotJson);

    rapidjson::StringBuffer catalogBuf;
    rapidjson::Writer<rapidjson::StringBuffer> catalogW(catalogBuf);
    projection.tagCatalog.Accept(catalogW);
    const std::string tagCatalogJson(catalogBuf.GetString(), catalogBuf.GetSize());
    const std::string tagCatalogSha = RuntimePackageAdmission::sha256Hex(tagCatalogJson);

    auto makeEnv = [&](rapidjson::Value::AllocatorType& alc) -> rapidjson::Value {
        rapidjson::Value a(rapidjson::kArrayType);
        for (const auto& e : projection.environmentRequirements) {
            rapidjson::Value o(rapidjson::kObjectType);
            o.AddMember("requirementKey", rapidjson::Value(e.requirementKey.c_str(), alc), alc);
            o.AddMember("kind", rapidjson::Value(e.kind.c_str(), alc), alc);
            o.AddMember("contract", rapidjson::Value(e.contract.c_str(), alc), alc);
            a.PushBack(o, alc);
        }
        return a;
    };

    const std::string baselineJson = frozen.recordJson;
    const std::string baselineSha = RuntimePackageAdmission::sha256Hex(baselineJson);
    // The canonical project source is the ONLY honest source of presentation pages for
    // the Runtime UI. Carry it as an integrity-covered resource so --package-dir can
    // render the same pages/items the Designer saved (no fabricated UI, no re-read race).
    const std::string projectSourceSha = RuntimePackageAdmission::sha256Hex(source);

    // ---- integrity facts using the NATIVE formula (single digest authority) ----
    RuntimePackageIntegrityFacts facts;
    facts.packageId = projectId + "-" + baseline.revisionId;
    facts.packageVersion = "1.0.0";
    facts.projectId = projectId;
    facts.projectRevision = baseline.sequence;
    facts.releaseBaselineId = baseline.baselineId;
    facts.snapshotId = snapshotId;
    facts.runtimeProduct = "Huayan Runtime";
    facts.runtimeContract = "huayan.runtime/1";
    facts.entries.push_back(RuntimePackageIntegrityEntry{
        "runtime-snapshot.json", static_cast<std::uint64_t>(snapshotJson.size()), snapshotSha});
    facts.entries.push_back(RuntimePackageIntegrityEntry{
        "resources/tag-catalog.json", static_cast<std::uint64_t>(tagCatalogJson.size()), tagCatalogSha});
    facts.entries.push_back(RuntimePackageIntegrityEntry{
        "resources/release-baseline.json", static_cast<std::uint64_t>(baselineJson.size()), baselineSha});
    facts.entries.push_back(RuntimePackageIntegrityEntry{
        "resources/project.json", static_cast<std::uint64_t>(source.size()), projectSourceSha});
    for (const auto& d : baseline.dependencies)
        facts.dependencies.push_back({d.id, d.version, d.sha256});
    for (const auto& e : projection.environmentRequirements)
        facts.environmentRequirements.push_back({e.requirementKey, e.kind, e.contract});
    const std::string packageDigest = RuntimePackageAdmission::packageDigestHex(facts);

    // ---- runtime-package-manifest/1 (exactly 10 members) ----
    rapidjson::Document man(rapidjson::kObjectType);
    auto& ma = man.GetAllocator();
    man.AddMember("contract", rapidjson::Value("huayan.runtime-package-manifest/1", ma), ma);
    rapidjson::Value pkg(rapidjson::kObjectType);
    pkg.AddMember("id", rapidjson::Value(facts.packageId.c_str(), ma), ma);
    pkg.AddMember("version", rapidjson::Value("1.0.0", ma), ma);
    man.AddMember("package", pkg, ma);
    rapidjson::Value src(rapidjson::kObjectType);
    src.AddMember("projectId", rapidjson::Value(projectId.c_str(), ma), ma);
    src.AddMember("projectRevision", rapidjson::Value().SetUint64(baseline.sequence), ma);
    src.AddMember("releaseBaselineId", rapidjson::Value(baseline.baselineId.c_str(), ma), ma);
    man.AddMember("source", src, ma);
    rapidjson::Value rt(rapidjson::kObjectType);
    rt.AddMember("product", rapidjson::Value("Huayan Runtime", ma), ma);
    rt.AddMember("contract", rapidjson::Value("huayan.runtime/1", ma), ma);
    man.AddMember("runtime", rt, ma);
    rapidjson::Value snapRef(rapidjson::kObjectType);
    snapRef.AddMember("snapshotId", rapidjson::Value(snapshotId.c_str(), ma), ma);
    snapRef.AddMember("path", rapidjson::Value("runtime-snapshot.json", ma), ma);
    snapRef.AddMember("size", rapidjson::Value().SetUint64(static_cast<std::uint64_t>(snapshotJson.size())), ma);
    snapRef.AddMember("sha256", rapidjson::Value(snapshotSha.c_str(), ma), ma);
    man.AddMember("snapshot", snapRef, ma);
    rapidjson::Value integ(rapidjson::kObjectType);
    integ.AddMember("algorithm", rapidjson::Value("SHA-256", ma), ma);
    integ.AddMember("contract", rapidjson::Value("huayan.runtime-package-integrity/1", ma), ma);
    integ.AddMember("packageDigest", rapidjson::Value(packageDigest.c_str(), ma), ma);
    man.AddMember("integrity", integ, ma);

    rapidjson::Value deps(rapidjson::kArrayType);
    for (const auto& d : baseline.dependencies) {
        rapidjson::Value o(rapidjson::kObjectType);
        o.AddMember("id", rapidjson::Value(d.id.c_str(), ma), ma);
        o.AddMember("version", rapidjson::Value(d.version.c_str(), ma), ma);
        o.AddMember("sha256", rapidjson::Value(d.sha256.c_str(), ma), ma);
        deps.PushBack(o, ma);
    }
    man.AddMember("dependencies", deps, ma);

    rapidjson::Value resources(rapidjson::kArrayType);
    auto addResource = [&](const std::string& path, const std::string& json) {
        rapidjson::Value o(rapidjson::kObjectType);
        o.AddMember("path", rapidjson::Value(path.c_str(), ma), ma);
        o.AddMember("size", rapidjson::Value().SetUint64(static_cast<std::uint64_t>(json.size())), ma);
        o.AddMember("sha256", rapidjson::Value(RuntimePackageAdmission::sha256Hex(json).c_str(), ma), ma);
        resources.PushBack(o, ma);
    };
    addResource("resources/tag-catalog.json", tagCatalogJson);
    addResource("resources/release-baseline.json", baselineJson);
    addResource("resources/project.json", source);
    man.AddMember("resources", resources, ma);

    man.AddMember("adapters", rapidjson::Value(rapidjson::kArrayType), ma);
    man.AddMember("environmentRequirements", makeEnv(ma), ma);

    rapidjson::StringBuffer manBuf;
    rapidjson::Writer<rapidjson::StringBuffer> manW(manBuf);
    man.Accept(manW);
    const std::string manifestJson(manBuf.GetString(), manBuf.GetSize());

    // ---- atomic whole-package commit: owned staging -> no-replace rename ----
    std::error_code ec;
    if (outputDir.filename().empty() || outputDir.filename() == "." || outputDir.filename() == "..")
        return failure("PACKAGE_COMMIT_FAILED", "invalid package output directory");
    const auto existing = std::filesystem::symlink_status(outputDir, ec);
    if (ec && ec != std::errc::no_such_file_or_directory)
        return failure("PACKAGE_COMMIT_FAILED", "cannot inspect output path: " + ec.message());
    if (existing.type() != std::filesystem::file_type::not_found)
        return failure("PACKAGE_OUTPUT_EXISTS",
                       "output path already exists; refusing to overwrite: " + utf8Path(outputDir));

    std::filesystem::path parent = outputDir.parent_path();
    if (parent.empty()) parent = ".";
    std::filesystem::create_directories(parent, ec);
    if (ec)
        return failure("PACKAGE_COMMIT_FAILED", "cannot create output parent: " + ec.message());
    auto staging = parent / outputDir.filename();
    staging += ".staging-" + uniqueSuffix();
    OwnedPackageStage stage(staging, ec);
    if (ec)
        return failure("PACKAGE_COMMIT_FAILED", "cannot acquire staging directory: " + ec.message());
    if (!std::filesystem::create_directory(staging / "resources", ec) || ec)
        return failure("PACKAGE_COMMIT_FAILED", "cannot create staging resources");
    const bool written =
        writeFile(staging / "runtime-snapshot.json", snapshotJson)
        && writeFile(staging / "resources" / "tag-catalog.json", tagCatalogJson)
        && writeFile(staging / "resources" / "release-baseline.json", baselineJson)
        && writeFile(staging / "resources" / "project.json", source)
        && writeFile(staging / "manifest.json", manifestJson);
    if (!written)
        return failure("PACKAGE_COMMIT_FAILED", "cannot write package files to staging");

    // Verify the exact bytes produced, not target-specific installed dependencies.
    try {
        if (readFile(staging / "manifest.json") != manifestJson)
            return failure("PACKAGE_COMMIT_FAILED", "staged manifest mismatch");
        for (const auto& entry : facts.entries) {
            if (RuntimePackageAdmission::sha256FileHex(staging / entry.path) != entry.sha256)
                return failure("PACKAGE_COMMIT_FAILED", "staged package digest mismatch: " + entry.path);
        }
    } catch (const std::exception& e) {
        return failure("PACKAGE_COMMIT_FAILED", "staged package verification failed: " + std::string(e.what()));
    }

    ec = renameDirectoryNoReplace(staging, outputDir);
    if (ec)
        return failure("PACKAGE_COMMIT_FAILED",
                       "cannot publish package without replacement: " + ec.message());
    stage.release();

    FormalPackageResult result;
    result.ok = true;
    result.packageDir = utf8Path(outputDir);
    result.manifestPath = utf8Path(outputDir / "manifest.json");
    result.snapshotPath = utf8Path(outputDir / "runtime-snapshot.json");
    result.tagCatalogPath = utf8Path(outputDir / "resources" / "tag-catalog.json");
    result.packageId = facts.packageId;
    result.projectId = projectId;
    result.packageDigest = packageDigest;
    result.releaseBaselineId = baseline.baselineId;
    result.releaseBaselineRecordJson = baselineJson;
    result.snapshotId = snapshotId;
    result.projectRevision = baseline.sequence;
    return result;
}

}  // namespace huayan::service::engineeringpackage

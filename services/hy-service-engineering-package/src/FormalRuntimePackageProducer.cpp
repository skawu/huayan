#include "FormalRuntimePackageProducer.h"

#include "ReleaseBaselineFreeze.h"
#include "runtime_native/RuntimePackageAdmission.h"

#include <rapidjson/document.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

#include <array>
#include <atomic>
#include <chrono>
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

struct TagDef {
    std::string name;
    std::string dataType;
    std::string unit;
    std::string description;
};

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
    out.flush();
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

bool hasString(const rapidjson::Value& object, const char* key)
{
    const rapidjson::Value* value = memberOf(object, key);
    return value != nullptr && value->IsString();
}

double numberOf(const rapidjson::Value& object, const char* key)
{
    const rapidjson::Value* value = memberOf(object, key);
    return (value != nullptr && value->IsNumber()) ? value->GetDouble() : 0.0;
}

std::string uniqueSuffix()
{
    static std::atomic<unsigned long long> counter{0};
    const auto now = std::chrono::steady_clock::now().time_since_epoch().count();
    std::ostringstream out;
    out << now << '-' << counter.fetch_add(1);
    return out.str();
}

std::string jsonEscape(const std::string& s)
{
    std::string out;
    out.reserve(s.size() + 4);
    for (const char c : s) {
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

    // ---- typed tag catalog (the Runtime's ONLY honest tag-type source) ----
    std::vector<TagDef> tags;
    std::set<std::string> tagNames;
    const rapidjson::Value* data = memberOf(*content, "data");
    if (data != nullptr) {
        const rapidjson::Value* tagArray = memberOf(*data, "tags");
        if (tagArray != nullptr && tagArray->IsArray()) {
            for (const auto& tag : tagArray->GetArray()) {
                if (!tag.IsObject()) continue;
                TagDef def;
                def.name = stringOf(tag, "name");
                def.dataType = stringOf(tag, "dataType");
                def.unit = stringOf(tag, "unit");
                def.description = stringOf(tag, "description");
                if (def.name.empty())
                    return failure("PACKAGE_TAG_DEFINITION_INVALID",
                                   "content.data.tags entry has no non-empty string name");
                if (def.dataType.empty())
                    return failure("PACKAGE_TAG_TYPE_MISSING",
                                   "tag '" + def.name + "' has no dataType; refusing a typeless package");
                if (!tagNames.insert(def.name).second)
                    return failure("PACKAGE_TAG_DEFINITION_INVALID",
                                   "duplicate tag definition: " + def.name);
                tags.push_back(std::move(def));
            }
        }
    }

    // ---- objects + bindings from presentation pages (typed, no asserts) ----
    rapidjson::Document snap(rapidjson::kObjectType);
    auto& alloc = snap.GetAllocator();
    rapidjson::Value objects(rapidjson::kArrayType);
    rapidjson::Value bindings(rapidjson::kArrayType);
    bool needsMqtt = false;

    const rapidjson::Value* presentation = memberOf(*content, "presentation");
    const rapidjson::Value* pages = presentation ? memberOf(*presentation, "pages") : nullptr;
    if (pages != nullptr && pages->IsArray()) {
        for (const auto& page : pages->GetArray()) {
            const rapidjson::Value* items = memberOf(page, "items");
            if (items == nullptr || !items->IsArray()) continue;
            for (const auto& item : items->GetArray()) {
                if (!item.IsObject()) continue;
                rapidjson::Value obj(rapidjson::kObjectType);
                if (hasString(item, "id"))
                    obj.AddMember("id", rapidjson::Value(stringOf(item, "id").c_str(), alloc), alloc);
                if (hasString(item, "type"))
                    obj.AddMember("type", rapidjson::Value(stringOf(item, "type").c_str(), alloc), alloc);
                if (hasString(item, "assetId"))
                    obj.AddMember("assetId", rapidjson::Value(stringOf(item, "assetId").c_str(), alloc), alloc);
                rapidjson::Value geo(rapidjson::kObjectType);
                geo.AddMember("x", numberOf(item, "x"), alloc)
                    .AddMember("y", numberOf(item, "y"), alloc)
                    .AddMember("width", numberOf(item, "width"), alloc)
                    .AddMember("height", numberOf(item, "height"), alloc);
                obj.AddMember("geometry", geo, alloc);

                const rapidjson::Value* models = memberOf(item, "bindingModels");
                if (models != nullptr && models->IsArray()) {
                    for (const auto& bm : models->GetArray()) {
                        if (!bm.IsObject()) continue;
                        rapidjson::Value b(rapidjson::kObjectType);
                        if (hasString(bm, "id"))
                            b.AddMember("id", rapidjson::Value(stringOf(bm, "id").c_str(), alloc), alloc);
                        const std::string srcType = stringOf(bm, "sourceType");
                        b.AddMember("sourceType", rapidjson::Value(srcType.c_str(), alloc), alloc);
                        if (hasString(bm, "sourceRef"))
                            b.AddMember("sourceRef", rapidjson::Value(stringOf(bm, "sourceRef").c_str(), alloc), alloc);
                        if (hasString(bm, "targetProperty"))
                            b.AddMember("targetProperty",
                                        rapidjson::Value(stringOf(bm, "targetProperty").c_str(), alloc), alloc);
                        const rapidjson::Value* enabledValue = memberOf(bm, "enabled");
                        const bool enabled =
                            (enabledValue != nullptr && enabledValue->IsBool()) ? enabledValue->GetBool() : true;
                        b.AddMember("enabled", enabled, alloc);
                        if (enabled && srcType == "tag") {
                            const std::string ref = stringOf(bm, "sourceRef");
                            if (ref.empty())
                                return failure("PACKAGE_BINDING_INVALID",
                                               "enabled tag binding has no sourceRef");
                            if (tagNames.find(ref) == tagNames.end())
                                return failure("PACKAGE_BINDING_TAG_UNRESOLVED",
                                               "binding references undeclared tag '" + ref + "'");
                            needsMqtt = true;
                        }
                        bindings.PushBack(b, alloc);
                    }
                }
                objects.PushBack(obj, alloc);
            }
        }
    }

    // ---- dataConnections from content.data.dataSources (honest, no fabrication) ----
    rapidjson::Value dataConnections(rapidjson::kArrayType);
    if (data != nullptr) {
        const rapidjson::Value* sources = memberOf(*data, "dataSources");
        if (sources != nullptr && sources->IsArray()) {
            for (const auto& ds : sources->GetArray()) {
                if (!ds.IsObject()) continue;
                rapidjson::Value dc(rapidjson::kObjectType);
                if (hasString(ds, "id"))
                    dc.AddMember("id", rapidjson::Value(stringOf(ds, "id").c_str(), alloc), alloc);
                if (hasString(ds, "type"))
                    dc.AddMember("type", rapidjson::Value(stringOf(ds, "type").c_str(), alloc), alloc);
                if (hasString(ds, "endpoint"))
                    dc.AddMember("endpoint", rapidjson::Value(stringOf(ds, "endpoint").c_str(), alloc), alloc);
                dataConnections.PushBack(dc, alloc);
            }
        }
    }

    std::vector<std::array<std::string, 3>> envVec;
    if (needsMqtt) envVec.push_back({"huayan.mqtt", "mqtt", "huayan.mqtt/1"});

    auto makeEnv = [&](rapidjson::Value::AllocatorType& alc) -> rapidjson::Value {
        rapidjson::Value a(rapidjson::kArrayType);
        for (const auto& e : envVec) {
            rapidjson::Value o(rapidjson::kObjectType);
            o.AddMember("requirementKey", rapidjson::Value(e[0].c_str(), alc), alc);
            o.AddMember("kind", rapidjson::Value(e[1].c_str(), alc), alc);
            o.AddMember("contract", rapidjson::Value(e[2].c_str(), alc), alc);
            a.PushBack(o, alc);
        }
        return a;
    };

    // ---- runtime-snapshot/1 (exactly 8 members; frozen schema unchanged) ----
    const std::string snapshotId = baseline.revisionId + "-snapshot";
    snap.AddMember("contract", rapidjson::Value("huayan.runtime-snapshot/1", alloc), alloc);
    snap.AddMember("snapshotId", rapidjson::Value(snapshotId.c_str(), alloc), alloc);
    rapidjson::Value snapSource(rapidjson::kObjectType);
    snapSource.AddMember("projectId", rapidjson::Value(projectId.c_str(), alloc), alloc);
    snapSource.AddMember("projectRevision", rapidjson::Value().SetUint64(baseline.sequence), alloc);
    snapSource.AddMember("releaseBaselineId", rapidjson::Value(baseline.baselineId.c_str(), alloc), alloc);
    snap.AddMember("source", snapSource, alloc);
    snap.AddMember("runtimeMarker", rapidjson::Value(("huayan-runtime@" + createdBy).c_str(), alloc), alloc);
    snap.AddMember("objects", objects, alloc);
    snap.AddMember("bindings", bindings, alloc);
    snap.AddMember("dataConnections", dataConnections, alloc);
    snap.AddMember("environmentRequirements", makeEnv(alloc), alloc);

    rapidjson::StringBuffer snapBuf;
    rapidjson::Writer<rapidjson::StringBuffer> snapW(snapBuf);
    snap.Accept(snapW);
    const std::string snapshotJson(snapBuf.GetString(), snapBuf.GetSize());
    const std::string snapshotSha = RuntimePackageAdmission::sha256Hex(snapshotJson);

    // ---- resources/tag-catalog.json (carries real tag types inside the package) ----
    std::ostringstream catalog;
    catalog << "{\"contract\":\"huayan.tag-catalog/1\",\"tags\":[";
    for (std::size_t i = 0; i < tags.size(); ++i) {
        if (i > 0) catalog << ',';
        catalog << "{\"name\":\"" << jsonEscape(tags[i].name) << "\",\"dataType\":\""
                << jsonEscape(tags[i].dataType) << "\",\"unit\":\"" << jsonEscape(tags[i].unit)
                << "\",\"description\":\"" << jsonEscape(tags[i].description) << "\"}";
    }
    catalog << "]}";
    const std::string tagCatalogJson = catalog.str();
    const std::string tagCatalogSha = RuntimePackageAdmission::sha256Hex(tagCatalogJson);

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
    for (const auto& e : envVec) facts.environmentRequirements.push_back({e[0], e[1], e[2]});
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

    // ---- atomic whole-package commit: staging dir -> single visible rename ----
    std::error_code ec;
    if (std::filesystem::exists(outputDir, ec))
        return failure("PACKAGE_OUTPUT_EXISTS",
                       "output path already exists; refusing to overwrite: " + outputDir.string());

    std::filesystem::path parent = outputDir.parent_path();
    if (parent.empty()) parent = ".";
    const std::filesystem::path staging =
        parent / (outputDir.filename().string() + ".staging-" + uniqueSuffix());

    std::filesystem::create_directories(staging / "resources", ec);
    if (ec) {
        std::filesystem::remove_all(staging, ec);
        return failure("PACKAGE_COMMIT_FAILED", "cannot create staging dir: " + staging.string());
    }
    const bool written =
        writeFile(staging / "runtime-snapshot.json", snapshotJson)
        && writeFile(staging / "resources" / "tag-catalog.json", tagCatalogJson)
        && writeFile(staging / "resources" / "release-baseline.json", baselineJson)
        && writeFile(staging / "resources" / "project.json", source)
        && writeFile(staging / "manifest.json", manifestJson);
    if (!written) {
        std::filesystem::remove_all(staging, ec);
        return failure("PACKAGE_COMMIT_FAILED", "cannot write package files to staging");
    }

    std::filesystem::rename(staging, outputDir, ec);
    if (ec) {
        std::filesystem::remove_all(staging, ec);
        return failure("PACKAGE_COMMIT_FAILED",
                       "cannot atomically publish package directory: " + outputDir.string());
    }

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

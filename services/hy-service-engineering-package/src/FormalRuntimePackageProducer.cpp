#include "FormalRuntimePackageProducer.h"
#include "sha256_util.h"

#include <rapidjson/document.h>
#include <rapidjson/prettywriter.h>
#include <rapidjson/stringbuffer.h>

#include <fstream>
#include <sstream>

namespace huayan::service::engineeringpackage {

namespace {

std::string readFile(const std::filesystem::path& p) {
    std::ifstream in(p, std::ios::binary);
    if (!in) return {};
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

bool writeFile(const std::filesystem::path& p, const std::string& content) {
    std::ofstream out(p, std::ios::binary);
    if (!out) return false;
    out << content;
    return true;
}

std::string toJsonString(const rapidjson::Value& v) {
    rapidjson::StringBuffer buf;
    rapidjson::PrettyWriter<rapidjson::StringBuffer> w(buf);
    v.Accept(w);
    return {buf.GetString(), buf.GetSize()};
}

// Compact, deterministic serialization used for integrity digests.
std::string toCanonicalJson(const rapidjson::Value& v) {
    rapidjson::StringBuffer buf;
    rapidjson::Writer<rapidjson::StringBuffer> w(buf);
    v.Accept(w);
    return {buf.GetString(), buf.GetSize()};
}

}  // namespace

FormalPackageResult FormalRuntimePackageProducer::produce(
    const std::filesystem::path& projectPath,
    const std::filesystem::path& outputDir,
    const std::string& createdBy) {
    FormalPackageResult result;

    const std::string source = readFile(projectPath);
    if (source.empty()) {
        result.error = "cannot read project: " + projectPath.string();
        return result;
    }

    rapidjson::Document doc;
    doc.Parse(source.c_str());
    if (doc.HasParseError() || !doc.IsObject()) {
        result.error = "project is not valid JSON";
        return result;
    }

    const auto& meta = doc.HasMember("metadata") ? doc["metadata"] : doc;
    const auto& rev = doc.HasMember("revision") ? doc["revision"] : doc;
    const auto& content = doc.HasMember("content") ? doc["content"] : doc;

    std::string projectId = meta.HasMember("id") ? meta["id"].GetString() : "";
    std::string projectName = meta.HasMember("name") ? meta["name"].GetString() : "";
    std::string revisionId = rev.HasMember("revisionId") ? rev["revisionId"].GetString() : "";
    int sequence = rev.HasMember("sequence") && rev["sequence"].IsInt() ? rev["sequence"].GetInt() : 0;
    std::string parentRevision =
        (rev.HasMember("parentRevision") && rev["parentRevision"].IsString())
            ? rev["parentRevision"].GetString()
            : "";

    // ---- Extract objects + bindings from presentation pages ----
    rapidjson::Document snap(rapidjson::kObjectType);
    auto& alloc = snap.GetAllocator();

    rapidjson::Value objects(rapidjson::kArrayType);
    rapidjson::Value bindings(rapidjson::kArrayType);
    rapidjson::Value tags(rapidjson::kArrayType);

    bool needsMqtt = false;
    std::string releaseBaselineId = "release-" + revisionId;

    const auto& presentation =
        (content.HasMember("presentation") && content["presentation"].IsObject())
            ? content["presentation"]
            : content;
    if (presentation.HasMember("pages") && presentation["pages"].IsArray()) {
        for (const auto& page : presentation["pages"].GetArray()) {
            if (!page.IsObject() || !page.HasMember("items") || !page["items"].IsArray()) continue;
            for (const auto& item : page["items"].GetArray()) {
                if (!item.IsObject()) continue;
                rapidjson::Value obj(rapidjson::kObjectType);
                obj.AddMember("id", rapidjson::Value(item["id"].GetString(), alloc), alloc);
                if (item.HasMember("type"))
                    obj.AddMember("type", rapidjson::Value(item["type"].GetString(), alloc), alloc);
                if (item.HasMember("assetId"))
                    obj.AddMember("assetId", rapidjson::Value(item["assetId"].GetString(), alloc), alloc);
                double x = item.HasMember("x") && item["x"].IsNumber() ? item["x"].GetDouble() : 0;
                double y = item.HasMember("y") && item["y"].IsNumber() ? item["y"].GetDouble() : 0;
                double w = item.HasMember("width") && item["width"].IsNumber() ? item["width"].GetDouble() : 0;
                double h = item.HasMember("height") && item["height"].IsNumber() ? item["height"].GetDouble() : 0;
                obj.AddMember("geometry", rapidjson::Value().SetObject()
                    .AddMember("x", x, alloc).AddMember("y", y, alloc)
                    .AddMember("width", w, alloc).AddMember("height", h, alloc), alloc);

                if (item.HasMember("bindingModels") && item["bindingModels"].IsArray()) {
                    for (const auto& bm : item["bindingModels"].GetArray()) {
                        if (!bm.IsObject()) continue;
                        rapidjson::Value b(rapidjson::kObjectType);
                        b.AddMember("id", rapidjson::Value(bm["id"].GetString(), alloc), alloc);
                        std::string srcType = bm.HasMember("sourceType") ? bm["sourceType"].GetString() : "";
                        b.AddMember("sourceType", rapidjson::Value(srcType.c_str(), alloc), alloc);
                        std::string srcRef = bm.HasMember("sourceRef") ? bm["sourceRef"].GetString() : "";
                        b.AddMember("sourceRef", rapidjson::Value(srcRef.c_str(), alloc), alloc);
                        std::string tgt = bm.HasMember("targetProperty") ? bm["targetProperty"].GetString() : "";
                        b.AddMember("targetProperty", rapidjson::Value(tgt.c_str(), alloc), alloc);
                        if (bm.HasMember("sourcePath"))
                            b.AddMember("sourcePath", rapidjson::Value(bm["sourcePath"].GetString(), alloc), alloc);
                        bool enabled = bm.HasMember("enabled") && bm["enabled"].IsBool() ? bm["enabled"].GetBool() : true;
                        b.AddMember("enabled", enabled, alloc);
                        if (bm.HasMember("transformExpression"))
                            b.AddMember("transform", rapidjson::Value(bm["transformExpression"].GetString(), alloc), alloc);
                        if (enabled && srcType == "tag") needsMqtt = true;
                        bindings.PushBack(b, alloc);
                    }
                }
                objects.PushBack(obj, alloc);
            }
        }
    }

    if (content.HasMember("data") && content["data"].IsObject()) {
        const auto& data = content["data"];
        if (data.HasMember("tags") && data["tags"].IsArray()) {
            for (const auto& t : data["tags"].GetArray()) {
                if (!t.IsObject()) continue;
                rapidjson::Value tag(rapidjson::kObjectType);
                tag.AddMember("name", rapidjson::Value(t["name"].GetString(), alloc), alloc);
                if (t.HasMember("dataType"))
                    tag.AddMember("dataType", rapidjson::Value(t["dataType"].GetString(), alloc), alloc);
                tags.PushBack(tag, alloc);
            }
        }
    }

    // ---- environment requirements (general, not S0-specific) ----
    rapidjson::Value envReqs(rapidjson::kArrayType);
    if (needsMqtt) {
        rapidjson::Value r(rapidjson::kObjectType);
        r.AddMember("requirementKey", rapidjson::Value("huayan.mqtt", alloc), alloc);
        r.AddMember("kind", rapidjson::Value("mqtt", alloc), alloc);
        r.AddMember("contract", rapidjson::Value("huayan.mqtt/1", alloc), alloc);
        envReqs.PushBack(r, alloc);
    }

    // ---- assemble runtime-snapshot/1 ----
    snap.AddMember("contract", rapidjson::Value("runtime-snapshot/1", alloc), alloc);
    snap.AddMember("snapshotId", rapidjson::Value((revisionId + "-snapshot").c_str(), alloc), alloc);
    snap.AddMember("source", rapidjson::Value().SetObject()
        .AddMember("projectId", rapidjson::Value(projectId.c_str(), alloc), alloc)
        .AddMember("projectRevision", rapidjson::Value(revisionId.c_str(), alloc), alloc)
        .AddMember("releaseBaselineId", rapidjson::Value(releaseBaselineId.c_str(), alloc), alloc), alloc);
    snap.AddMember("runtimeMarker", rapidjson::Value("huayan-runtime", alloc), alloc);
    snap.AddMember("objects", objects, alloc);
    snap.AddMember("bindings", bindings, alloc);
    snap.AddMember("tags", tags, alloc);
    snap.AddMember("environmentRequirements", envReqs, alloc);

    const std::string snapshotJson = toJsonString(snap);
    const std::string snapshotSha = sha256Hex(snapshotJson);

    // ---- runtime-package-manifest/1 ----
    rapidjson::Document man(rapidjson::kObjectType);
    auto& ma = man.GetAllocator();
    man.AddMember("contract", rapidjson::Value("runtime-package-manifest/1", alloc), ma);
    rapidjson::Value pkg(rapidjson::kObjectType);
    pkg.AddMember("id", rapidjson::Value((projectId + "-" + revisionId).c_str(), ma), ma);
    pkg.AddMember("version", rapidjson::Value("1.0.0", ma), ma);
    man.AddMember("package", pkg, ma);
    man.AddMember("source", rapidjson::Value().SetObject()
        .AddMember("projectId", rapidjson::Value(projectId.c_str(), ma), ma)
        .AddMember("projectRevision", rapidjson::Value(revisionId.c_str(), ma), ma)
        .AddMember("releaseBaselineId", rapidjson::Value(releaseBaselineId.c_str(), ma), ma), ma);
    man.AddMember("runtime", rapidjson::Value().SetObject()
        .AddMember("product", rapidjson::Value("huayan-runtime", ma), ma)
        .AddMember("contract", rapidjson::Value("runtime-package-manifest/1", ma), ma), ma);
    rapidjson::Value snapRef(rapidjson::kObjectType);
    snapRef.AddMember("snapshotId", rapidjson::Value((revisionId + "-snapshot").c_str(), ma), ma);
    snapRef.AddMember("path", rapidjson::Value("runtime-snapshot.json", ma), ma);
    snapRef.AddMember("size", static_cast<int64_t>(snapshotJson.size()), ma);
    snapRef.AddMember("sha256", rapidjson::Value(snapshotSha.c_str(), ma), ma);
    man.AddMember("snapshot", snapRef, ma);
    rapidjson::Value envReqManifest(rapidjson::kArrayType);
    // envReqs was moved into snap; read the array back from the snapshot.
    for (auto& v : snap["environmentRequirements"].GetArray())
        envReqManifest.PushBack(rapidjson::Value(v, ma), ma);
    man.AddMember("environmentRequirements", envReqManifest, ma);

    // Canonical core = manifest WITHOUT the integrity field, compact, deterministic.
    // packageDigest is SHA-256(core + "\n" + snapshotJson), verified on admission.
    const std::string coreJson = toCanonicalJson(man);
    const std::string digest = sha256Hex(coreJson + "\n" + snapshotJson);

    rapidjson::Value integrity(rapidjson::kObjectType);
    integrity.AddMember("algorithm", rapidjson::Value("SHA-256", ma), ma);
    integrity.AddMember("contract", rapidjson::Value("runtime-package-manifest/1", ma), ma);
    integrity.AddMember("packageDigest", rapidjson::Value(digest.c_str(), ma), ma);
    man.AddMember("integrity", integrity, ma);

    const std::string manifestJson = toJsonString(man);

    std::error_code ec;
    std::filesystem::create_directories(outputDir, ec);
    if (ec) {
        result.error = "cannot create output dir: " + outputDir.string();
        return result;
    }
    const std::filesystem::path manifestPath = outputDir / "manifest.json";
    const std::filesystem::path snapshotPath = outputDir / "runtime-snapshot.json";
    if (!writeFile(manifestPath, manifestJson) || !writeFile(snapshotPath, snapshotJson)) {
        result.error = "cannot write package files";
        return result;
    }

    result.ok = true;
    result.packageDir = outputDir.string();
    result.manifestPath = manifestPath.string();
    result.snapshotPath = snapshotPath.string();
    result.packageId = projectId + "-" + revisionId;
    result.projectId = projectId;
    result.snapshotSha256 = snapshotSha;
    result.packageDigest = digest;
    return result;
}

}  // namespace huayan::service::engineeringpackage

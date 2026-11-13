#include "FormalRuntimePackageAdmission.h"
#include "sha256_util.h"

#include <rapidjson/document.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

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

std::string toCanonicalJson(const rapidjson::Value& v) {
    rapidjson::StringBuffer buf;
    rapidjson::Writer<rapidjson::StringBuffer> w(buf);  // compact, deterministic
    v.Accept(w);
    return {buf.GetString(), buf.GetSize()};
}

std::string readField(const rapidjson::Value& v, const char* key) {
    if (v.HasMember(key) && v[key].IsString()) return v[key].GetString();
    return "";
}

}  // namespace

PackageVerification FormalRuntimePackageAdmission::verifyPackage(
    const std::filesystem::path& manifestPath,
    const std::filesystem::path& snapshotPath) const {
    PackageVerification out;
    const std::string manifestJson = readFile(manifestPath);
    const std::string snapshotJson = readFile(snapshotPath);
    if (manifestJson.empty() || snapshotJson.empty()) {
        out.error = "missing package files";
        return out;
    }
    rapidjson::Document m, s;
    m.Parse(manifestJson.c_str());
    s.Parse(snapshotJson.c_str());
    if (m.HasParseError() || s.HasParseError()) {
        out.error = "package files not valid JSON";
        return out;
    }
    if (!m.HasMember("snapshot") || !m["snapshot"].HasMember("sha256")) {
        out.error = "manifest missing snapshot sha256";
        return out;
    }
    const std::string snapshotSha = sha256Hex(snapshotJson);
    if (snapshotSha != m["snapshot"]["sha256"].GetString()) {
        out.error = "snapshot sha256 mismatch (tampered snapshot)";
        return out;
    }
    if (!m.HasMember("integrity") || !m["integrity"].HasMember("packageDigest")) {
        out.error = "manifest missing packageDigest";
        return out;
    }
    rapidjson::Document core;
    core.CopyFrom(m, core.GetAllocator());
    if (core.HasMember("integrity")) core.RemoveMember("integrity");
    const std::string recomputed = sha256Hex(toCanonicalJson(core) + "\n" + snapshotJson);
    if (recomputed != m["integrity"]["packageDigest"].GetString()) {
        out.error = "packageDigest mismatch (tampered manifest)";
        return out;
    }
    out.ok = true;
    out.packageId = readField(m.HasMember("package") ? m["package"] : m, "id");
    if (m.HasMember("source")) {
        out.projectId = readField(m["source"], "projectId");
        out.projectRevision = readField(m["source"], "projectRevision");
    }
    out.snapshotSha256 = snapshotSha;
    out.packageDigest = recomputed;
    return out;
}

EnvironmentResolution FormalRuntimePackageAdmission::resolveEnvironment(
    const std::filesystem::path& manifestPath,
    const std::filesystem::path& bindingSetPath,
    const std::string& runtimeProfileId) const {
    EnvironmentResolution out;
    const std::string manifestJson = readFile(manifestPath);
    const std::string setJson = readFile(bindingSetPath);
    if (manifestJson.empty() || setJson.empty()) {
        out.error = "missing manifest or binding set";
        return out;
    }
    rapidjson::Document m, b;
    m.Parse(manifestJson.c_str());
    b.Parse(setJson.c_str());
    if (m.HasParseError() || b.HasParseError()) {
        out.error = "manifest or binding set not valid JSON";
        return out;
    }
    if (!m.HasMember("environmentRequirements") || !m["environmentRequirements"].IsArray()) {
        out.error = "manifest has no environmentRequirements";
        return out;
    }
    if (!b.HasMember("bindings") || !b["bindings"].IsArray()) {
        out.error = "binding set has no bindings";
        return out;
    }
    const auto& reqs = m["environmentRequirements"].GetArray();
    const auto& binds = b["bindings"].GetArray();
    out.bindingSetId = readField(b, "bindingSetId");

    rapidjson::Document resolved(rapidjson::kArrayType);
    auto& alloc = resolved.GetAllocator();
    bool allResolved = reqs.Empty() ? true : true;  // empty requirements => nothing to resolve
    for (const auto& req : reqs) {
        std::string key = readField(req, "requirementKey");
        std::string kind = readField(req, "kind");
        bool found = false;
        for (const auto& bind : binds) {
            if (readField(bind, "requirementKey") == key && readField(bind, "kind") == kind) {
                bool enabled = bind.HasMember("enabled") && bind["enabled"].IsBool()
                                   ? bind["enabled"].GetBool()
                                   : true;
                if (!enabled) { continue; }
                rapidjson::Value copy(rapidjson::kObjectType);
                copy.AddMember("requirementKey", rapidjson::Value(key.c_str(), alloc), alloc);
                copy.AddMember("kind", rapidjson::Value(kind.c_str(), alloc), alloc);
                if (bind.HasMember("nonSecretValues"))
                    copy.AddMember("nonSecretValues", rapidjson::Value(bind["nonSecretValues"], alloc), alloc);
                resolved.PushBack(copy, alloc);
                found = true;
                break;
            }
        }
        if (!found) {
            allResolved = false;
            out.error = "unresolved environment requirement: " + key + "/" + kind;
        }
    }
    if (!allResolved) return out;
    out.ok = true;
    out.nonSecretDigest = sha256Hex(toCanonicalJson(resolved));
    return out;
}

AdmissionState FormalRuntimePackageAdmission::activate(
    const std::filesystem::path& manifestPath,
    const EnvironmentResolution& env,
    const std::filesystem::path& activationPath,
    const std::string& runtimeProfileId) const {
    const std::string manifestJson = readFile(manifestPath);
    rapidjson::Document m;
    m.Parse(manifestJson.c_str());

    rapidjson::Document act(rapidjson::kObjectType);
    auto& a = act.GetAllocator();
    act.AddMember("packageId", rapidjson::Value(readField(m.HasMember("package") ? m["package"] : m, "id").c_str(), a), a);
    act.AddMember("bindingSetId", rapidjson::Value(env.bindingSetId.c_str(), a), a);
    std::string revision = m.HasMember("source") ? readField(m["source"], "projectRevision") : "";
    act.AddMember("projectRevision", rapidjson::Value(revision.c_str(), a), a);
    act.AddMember("runtimeProfileId", rapidjson::Value(runtimeProfileId.c_str(), a), a);
    act.AddMember("nonSecretDigest", rapidjson::Value(env.nonSecretDigest.c_str(), a), a);

    rapidjson::StringBuffer buf;
    rapidjson::Writer<rapidjson::StringBuffer> w(buf);
    act.Accept(w);
    std::ofstream out(activationPath, std::ios::binary);
    if (!out) return AdmissionState::RecoveryRequired;
    out << std::string(buf.GetString(), buf.GetSize());
    return AdmissionState::ActivationCommitted;
}

AdmissionState FormalRuntimePackageAdmission::recover(
    const std::filesystem::path& manifestPath,
    const std::filesystem::path& snapshotPath,
    const std::filesystem::path& bindingSetPath,
    const std::filesystem::path& activationPath,
    const std::string& runtimeProfileId) const {
    const auto verify = verifyPackage(manifestPath, snapshotPath);
    if (!verify.ok) return AdmissionState::CandidateRejected;
    const auto env = resolveEnvironment(manifestPath, bindingSetPath, runtimeProfileId);
    if (!env.ok) return AdmissionState::RecoveryRequired;

    const std::string prevJson = readFile(activationPath);
    if (prevJson.empty()) return AdmissionState::RecoveryRequired;
    rapidjson::Document prev, cur;
    prev.Parse(prevJson.c_str());
    if (prev.HasParseError()) return AdmissionState::RecoveryRequired;

    // Compare provenance: same binding set, same revision, same resolved non-secret digest.
    const std::string manifestJson = readFile(manifestPath);
    rapidjson::Document m;
    m.Parse(manifestJson.c_str());
    std::string revision = m.HasMember("source") ? readField(m["source"], "projectRevision") : "";
    bool match = readField(prev, "bindingSetId") == env.bindingSetId &&
                 readField(prev, "projectRevision") == revision &&
                 readField(prev, "nonSecretDigest") == env.nonSecretDigest &&
                 readField(prev, "runtimeProfileId") == runtimeProfileId;
    return match ? AdmissionState::RecoverySucceeded : AdmissionState::RecoveryRequired;
}

}  // namespace huayan::service::engineeringpackage

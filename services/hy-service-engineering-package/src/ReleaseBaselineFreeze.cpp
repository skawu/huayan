#include "ReleaseBaselineFreeze.h"

#include "runtime_native/ReleaseRevisionSequence.h"
#include "runtime_native/RuntimePackageAdmission.h"

#include <huayan/foundation/schema/SchemaRegistry.h>

#include <rapidjson/document.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

#include <algorithm>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

namespace huayan::service::engineeringpackage {

namespace {

using huayan::infrastructure::runtime::RuntimePackageAdmission;

std::string nowIso8601Utc()
{
    const auto now = std::chrono::system_clock::now();
    const std::time_t t = std::chrono::system_clock::to_time_t(now);
    std::tm tm{};
#if defined(_WIN32)
    gmtime_s(&tm, &t);
#else
    gmtime_r(&t, &tm);
#endif
    std::ostringstream out;
    out << std::put_time(&tm, "%Y-%m-%dT%H:%M:%SZ");
    return out.str();
}

const rapidjson::Value* member(const rapidjson::Value& object, const char* key)
{
    if (!object.IsObject()) {
        return nullptr;
    }
    const auto it = object.FindMember(key);
    return it == object.MemberEnd() ? nullptr : &it->value;
}

bool stringMember(const rapidjson::Value& object, const char* key, std::string& out)
{
    const rapidjson::Value* value = member(object, key);
    if (value == nullptr || !value->IsString()) {
        return false;
    }
    out.assign(value->GetString(), value->GetStringLength());
    return true;
}

void appendJsonEscaped(std::string& out, const std::string& s)
{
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
}

// A formal release approver must be a recognized authority, not a hand-set local
// "unverified" marker. The producer's frozenBy argument is NOT the authority; the
// authority is the committedBy recorded by the real revision (see freeze()).
bool isUnverifiedAuthority(const std::string& by)
{
    std::string low;
    low.reserve(by.size());
    for (char c : by) {
        low.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
    }
    return low.find("unverified") != std::string::npos;
}

// Reject forged/offline revisions whose committedAt is in the future (beyond a
// small clock-skew slack). Strict ISO-8601 UTC ("...Z") only.
bool isFutureTimestamp(const std::string& iso)
{
    if (iso.size() < 20 || iso.back() != 'Z') {
        return false;
    }
    std::tm tm{};
    std::istringstream in(iso.substr(0, 19));
    in >> std::get_time(&tm, "%Y-%m-%dT%H:%M:%S");
    if (in.fail()) {
        return false;
    }
    const std::time_t t = std::mktime(&tm);
    const std::time_t now = std::time(nullptr);
    return std::difftime(t, now) > 86400.0;
}

// Deterministic (key-sorted) serialization of a JSON value. Used ONLY to derive
// contentDigest; it is not a package integrity digest and never replaces the
// native canonicalIntegrityBytes.
void writeCanonical(const rapidjson::Value& value, std::string& out)
{
    if (value.IsObject()) {
        std::vector<std::pair<std::string, const rapidjson::Value*>> members;
        members.reserve(value.MemberCount());
        for (auto it = value.MemberBegin(); it != value.MemberEnd(); ++it) {
            members.emplace_back(std::string(it->name.GetString(), it->name.GetStringLength()),
                                 &it->value);
        }
        std::sort(members.begin(), members.end(),
                  [](const auto& a, const auto& b) { return a.first < b.first; });
        out += '{';
        bool first = true;
        for (const auto& entry : members) {
            if (!first) {
                out += ',';
            }
            first = false;
            out += '"';
            appendJsonEscaped(out, entry.first);
            out += "\":";
            writeCanonical(*entry.second, out);
        }
        out += '}';
    } else if (value.IsArray()) {
        out += '[';
        bool first = true;
        for (const auto& element : value.GetArray()) {
            if (!first) {
                out += ',';
            }
            first = false;
            writeCanonical(element, out);
        }
        out += ']';
    } else {
        rapidjson::StringBuffer buffer;
        rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
        value.Accept(writer);
        out.append(buffer.GetString(), buffer.GetSize());
    }
}

std::string frozenFactBytes(const ReleaseBaselineRecord& r)
{
    std::ostringstream out;
    out << "huayan.release-baseline/1"
        << "|projectId=" << r.projectId
        << "|revisionId=" << r.revisionId
        << "|sequence=" << r.sequence
        << "|committedAt=" << r.committedAt
        << "|committedBy=" << r.committedBy
        << "|revisionAuthoritySignature=" << r.revisionAuthoritySignature
        << "|approvalDecision=" << r.approval.decision
        << "|approvalAuthorityId=" << r.approval.authorityId
        << "|approvalSignature=" << r.approvalSignature
        << "|sourceDigest=" << r.sourceDigest
        << "|contentDigest=" << r.contentDigest
        << "|deps=";
    for (const auto& d : r.dependencies) {
        out << d.id << ':' << d.version << ':' << d.sha256 << ';';
    }
    return out.str();
}

void fail(ReleaseBaselineResult& result, std::string code, std::string message)
{
    result.ok = false;
    result.errorCode = std::move(code);
    result.errorMessage = std::move(message);
}

}  // namespace

ReleaseBaselineResult ReleaseBaselineFreeze::freeze(std::string_view canonicalSource,
                                                    const std::string& frozenBy,
                                                    const ReleaseAuthorityBundle& authority)
{
    ReleaseBaselineResult result;

    rapidjson::Document doc;
    doc.Parse(canonicalSource.data(), canonicalSource.size());
    if (doc.HasParseError() || !doc.IsObject()) {
        fail(result, "RELEASE_BASELINE_INVALID_JSON", "project is not a valid JSON object");
        return result;
    }

    const rapidjson::Value* metadata = member(doc, "metadata");
    const rapidjson::Value* revision = member(doc, "revision");
    const rapidjson::Value* content = member(doc, "content");
    if (metadata == nullptr || revision == nullptr || content == nullptr) {
        fail(result, "RELEASE_BASELINE_SHAPE_INVALID",
             "project-document requires metadata, revision and content envelopes");
        return result;
    }

    // B1: derive the signature-excluded source digest up front. The authority signs
    // over this digest, so tampering the source (or its own signature) invalidates it.
    const std::string sourceDigest = ReleaseAuthority::canonicalSourceDigest(canonicalSource);

    ReleaseBaselineRecord record;
    if (!stringMember(*metadata, "id", record.projectId) || record.projectId.empty()) {
        fail(result, "RELEASE_BASELINE_SHAPE_INVALID", "metadata.id must be a non-empty string");
        return result;
    }
    if (!stringMember(*revision, "revisionId", record.revisionId) || record.revisionId.empty()) {
        fail(result, "RELEASE_BASELINE_UNAUTHORIZED",
             "revision.revisionId is missing; an unidentified revision cannot be frozen");
        return result;
    }
    const auto sequence =
        huayan::infrastructure::runtime::readRevisionSequence(*revision, "sequence");
    if (!sequence.has_value()) {
        fail(result, "RELEASE_BASELINE_SHAPE_INVALID",
             "revision.sequence must be an exact non-negative int64");
        return result;
    }
    record.sequence = *sequence;
    if (record.sequence == 0) {
        // Draft: this is a Candidate, not a released Baseline. Do NOT fabricate one.
        result.candidate = true;
        fail(result, "RELEASE_BASELINE_CANDIDATE_DRAFT",
             "revision.sequence==0 is a draft candidate, not a released baseline");
        return result;
    }
    if (!stringMember(*revision, "committedAt", record.committedAt) || record.committedAt.empty()
        || !stringMember(*revision, "committedBy", record.committedBy)
        || record.committedBy.empty()) {
        fail(result, "RELEASE_BASELINE_UNAUTHORIZED",
             "committed revision must carry committedAt and committedBy");
        return result;
    }
    // A hand-set "unverified" marker is not a release authorization. The producer's
    // frozenBy argument is ignored; the authority is the revision's committedBy.
    if (isUnverifiedAuthority(record.committedBy)) {
        fail(result, "RELEASE_BASELINE_UNAUTHORIZED",
             "committedBy is not a recognized release authority (unverified marker rejected)");
        return result;
    }
    if (isFutureTimestamp(record.committedAt)) {
        fail(result, "RELEASE_BASELINE_UNAUTHORIZED",
             "committedAt is in the future; offline/forged revision rejected");
        return result;
    }

    // B1 trusted authority: the signed facts arrive as a separate trusted input (the
    // `authority` bundle) minted by the managed repository/release service — never
    // embedded in the editable .hy. We (1) verify the bundle's signatures against the
    // embedded trust anchor, then (2) require the source's facts to MATCH the signed
    // bundle. Editing committedBy/sequence/source in the .hy cannot reproduce a valid
    // signature, and a stale signature won't match the (changed) source, so the review
    // #3097/5887252885 forgery is closed.
    if (!ReleaseAuthority::verifyRevision(authority.revision, authority.revisionSignature)) {
        fail(result, "RELEASE_BASELINE_REVISION_UNSIGNED",
             "revision signature is invalid; not signed by the managed release authority");
        return result;
    }
    if (authority.revision.projectId != record.projectId
        || authority.revision.revisionId != record.revisionId
        || authority.revision.sequence != record.sequence
        || authority.revision.committedAt != record.committedAt
        || authority.revision.committedBy != record.committedBy
        || authority.revision.sourceDigest != sourceDigest) {
        fail(result, "RELEASE_BASELINE_REVISION_MISMATCH",
             "signed revision facts do not match the frozen source (tampered revision)");
        return result;
    }

    if (!ReleaseAuthority::verifyApproval(authority.approval, authority.approvalSignature)) {
        fail(result, "RELEASE_BASELINE_APPROVAL_INVALID",
             "ReleaseApproval signature is invalid; not verifiable against the release authority");
        return result;
    }
    if (authority.approval.projectId != record.projectId
        || authority.approval.revisionId != record.revisionId
        || authority.approval.sourceDigest != sourceDigest
        || authority.approval.decision != "approved") {
        fail(result, "RELEASE_BASELINE_APPROVAL_MISMATCH",
             "signed ReleaseApproval facts do not match the frozen source (tampered approval)");
        return result;
    }

    // A formal release cannot treat missing/failed schema validation as success.
    // SchemaRegistry returns Skipped when HUAYAN_SCHEMA_DIR is absent and
    // SchemaLoadError when the file cannot be loaded. Those statuses may be
    // tolerated by non-release services, but they MUST fail closed here.
    std::string schemaDetail;
    const auto schemaStatus = huayan::foundation::schema::validateDocument(
        "project-document.schema.json", canonicalSource, schemaDetail);
    if (schemaStatus != huayan::foundation::schema::SchemaCheckStatus::Valid) {
        const bool unavailable =
            schemaStatus == huayan::foundation::schema::SchemaCheckStatus::Skipped
            || schemaStatus == huayan::foundation::schema::SchemaCheckStatus::SchemaLoadError;
        fail(result, unavailable ? "RELEASE_BASELINE_SCHEMA_UNAVAILABLE"
                                 : "RELEASE_BASELINE_SCHEMA_INVALID",
             std::string("canonical project schema validation is required: ")
                 + huayan::foundation::schema::schemaCheckStatusName(schemaStatus) + " "
                 + schemaDetail);
        return result;
    }
    record.schemaStatus = huayan::foundation::schema::schemaCheckStatusName(schemaStatus);

    // External references are the only EXTERNAL versioned dependency owner. Without
    // their resolved content we must fail closed rather than emit an empty
    // "real model" that silently drops declared dependencies.
    const rapidjson::Value* references = member(doc, "references");
    if (references != nullptr && references->IsArray() && !references->Empty()) {
        for (const auto& ref : references->GetArray()) {
            std::string id;
            std::string version;
            if (!ref.IsObject() || !stringMember(ref, "id", id) || id.empty()
                || !stringMember(ref, "version", version) || version.empty()) {
                fail(result, "RELEASE_BASELINE_REFERENCE_UNRESOLVED",
                     "reference must declare a non-empty id and exact version");
                return result;
            }
            const rapidjson::Value* integrity = member(ref, "integrity");
            std::string digest;
            if (integrity == nullptr || !integrity->IsObject()
                || !stringMember(*integrity, "value", digest) || digest.size() != 64) {
                fail(result, "RELEASE_BASELINE_REFERENCE_UNRESOLVED",
                     "reference '" + id + "' has no resolved 64-hex integrity digest");
                return result;
            }
            record.dependencies.push_back({id, version, digest});
        }
    }

    record.sourceDigest = sourceDigest;
    std::string canonicalContent;
    writeCanonical(*content, canonicalContent);
    record.contentDigest = RuntimePackageAdmission::sha256Hex(canonicalContent);

    record.baselineId = "bl-" + RuntimePackageAdmission::sha256Hex(frozenFactBytes(record));
    record.frozenAt = nowIso8601Utc();
    // The approver is the revision's committedBy (a real committer), never the
    // producer's frozenBy argument (which would let a local CLI claim authority).
    record.frozenBy = record.committedBy;

    // B1: persist the verified authority provenance so verify() can re-check it and
    // so the produced package carries a real, signed release record (not a marker).
    record.revisionAuthoritySignature = authority.revisionSignature;
    record.approval = authority.approval;
    record.approvalSignature = authority.approvalSignature;

    result.ok = true;
    result.record = record;

    // Stable, reviewable record JSON (also used as the in-package resource).
    rapidjson::StringBuffer buffer;
    rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
    writer.StartObject();
    writer.Key("contract"); writer.String(record.contract.c_str());
    writer.Key("baselineId"); writer.String(record.baselineId.c_str());
    writer.Key("projectId"); writer.String(record.projectId.c_str());
    writer.Key("revisionId"); writer.String(record.revisionId.c_str());
    writer.Key("sequence"); writer.Uint64(record.sequence);
    writer.Key("committedAt"); writer.String(record.committedAt.c_str());
    writer.Key("committedBy"); writer.String(record.committedBy.c_str());
    writer.Key("sourceDigest"); writer.String(record.sourceDigest.c_str());
    writer.Key("contentDigest"); writer.String(record.contentDigest.c_str());
    writer.Key("schemaStatus"); writer.String(record.schemaStatus.c_str());
    writer.Key("frozenAt"); writer.String(record.frozenAt.c_str());
    writer.Key("frozenBy"); writer.String(record.frozenBy.c_str());
    writer.Key("revisionAuthoritySignature"); writer.String(record.revisionAuthoritySignature.c_str());
    writer.Key("releaseApproval");
    writer.StartObject();
    writer.Key("approver"); writer.String(record.approval.approver.c_str());
    writer.Key("decision"); writer.String(record.approval.decision.c_str());
    writer.Key("authorityId"); writer.String(record.approval.authorityId.c_str());
    writer.Key("signature"); writer.String(record.approvalSignature.c_str());
    writer.EndObject();
    writer.Key("dependencies");
    writer.StartArray();
    for (const auto& d : record.dependencies) {
        writer.StartObject();
        writer.Key("id"); writer.String(d.id.c_str());
        writer.Key("version"); writer.String(d.version.c_str());
        writer.Key("sha256"); writer.String(d.sha256.c_str());
        writer.EndObject();
    }
    writer.EndArray();
    writer.EndObject();
    result.recordJson.assign(buffer.GetString(), buffer.GetSize());
    return result;
}

bool ReleaseBaselineFreeze::verify(const ReleaseBaselineRecord& record,
                                   std::string_view canonicalSource,
                                   std::string& detail)
{
    detail.clear();
    // Reconstruct the trusted bundle from the recorded (signed) facts and re-freeze.
    // The signatures are re-verified here, so a tampered record is rejected.
    ReleaseRevisionFacts signedRevision{record.projectId, record.revisionId, record.sequence,
                                        record.committedAt, record.committedBy, record.sourceDigest};
    ReleaseAuthorityBundle bundle{signedRevision, record.revisionAuthoritySignature,
                                  record.approval, record.approvalSignature};
    ReleaseBaselineResult refrozen = freeze(canonicalSource, record.frozenBy, bundle);
    if (!refrozen.ok) {
        detail = "re-freeze failed: " + refrozen.errorCode + " " + refrozen.errorMessage;
        return false;
    }
    const auto& now = refrozen.record;
    if (record.baselineId != now.baselineId) {
        detail = "baselineId mismatch: recorded=" + record.baselineId + " recomputed=" + now.baselineId;
        return false;
    }
    if (record.sourceDigest != now.sourceDigest || record.contentDigest != now.contentDigest) {
        detail = "content digest mismatch against the frozen source";
        return false;
    }
    if (record.projectId != now.projectId || record.revisionId != now.revisionId
        || record.sequence != now.sequence) {
        detail = "project/revision facts mismatch";
        return false;
    }
    // B1: re-verify the recorded authority signatures against the recorded facts. This
    // catches a tampered baseline record whose baselineId was somehow preserved.
    ReleaseRevisionFacts revFacts{record.projectId, record.revisionId, record.sequence,
                                 record.committedAt, record.committedBy, record.sourceDigest};
    if (!ReleaseAuthority::verifyRevision(revFacts, record.revisionAuthoritySignature)) {
        detail = "revision authority signature does not match the recorded facts";
        return false;
    }
    ReleaseApprovalFacts appFacts{record.projectId, record.revisionId, record.sourceDigest,
                                 record.approval.approver, record.approval.decision,
                                 record.approval.authorityId};
    if (!ReleaseAuthority::verifyApproval(appFacts, record.approvalSignature)) {
        detail = "release approval signature does not match the recorded facts";
        return false;
    }
    return true;
}

}  // namespace huayan::service::engineeringpackage

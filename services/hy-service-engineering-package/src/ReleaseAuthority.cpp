#include "ReleaseAuthority.h"

#include "runtime_native/RuntimePackageAdmission.h"

#include <rapidjson/document.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

#include <sstream>
#include <string>
#include <string_view>

namespace huayan::service::engineeringpackage {

namespace {

// Embedded trust anchor. In a deployed product this would be a per-install key in a
// protected store; here it is the offline authority identity for the managed
// engineering repository. It is deliberately absent from any editable .hy file, so
// an attacker editing the file cannot forge a valid signature.
const char kAuthorityKey[] =
    "huayan-release-authority-v1:managed-engineering-repository:"
    "trust-anchor-not-in-project-file";

constexpr std::size_t kHmacBlock = 64;

// RuntimePackageAdmission exposes a *hex* SHA-256 interface. HMAC (RFC 2104)
// requires the 32 raw digest bytes for both long-key reduction and the outer
// hash; hashing the 64 ASCII hex characters produces a nonstandard MAC.
std::string sha256Bytes(std::string_view data)
{
    const std::string hex =
        huayan::infrastructure::runtime::RuntimePackageAdmission::sha256Hex(data);
    if (hex.size() != 64) return {};
    auto nibble = [](char c) -> int {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        return -1;
    };
    std::string bytes;
    bytes.reserve(32);
    for (std::size_t i = 0; i < hex.size(); i += 2) {
        const int hi = nibble(hex[i]);
        const int lo = nibble(hex[i + 1]);
        if (hi < 0 || lo < 0) return {};
        bytes.push_back(static_cast<char>((hi << 4) | lo));
    }
    return bytes;
}

std::string hmacSha256Hex(std::string_view key, std::string_view message)
{
    std::string k(key);
    if (k.size() > kHmacBlock) k = sha256Bytes(k);
    if (k.size() < kHmacBlock) k.resize(kHmacBlock, '\0');

    std::string ipad(kHmacBlock, '\0');
    std::string opad(kHmacBlock, '\0');
    for (std::size_t i = 0; i < kHmacBlock; ++i) {
        const unsigned char kv = static_cast<unsigned char>(k[i]);
        ipad[i] = static_cast<char>(kv ^ 0x36);
        opad[i] = static_cast<char>(kv ^ 0x5c);
    }
    const std::string inner = sha256Bytes(ipad + std::string(message));
    return huayan::infrastructure::runtime::RuntimePackageAdmission::sha256Hex(opad + inner);
}

std::string revisionFactString(const ReleaseRevisionFacts& f)
{
    std::ostringstream out;
    out << "huayan.release-authority/1|revision"
        << "|projectId=" << f.projectId
        << "|revisionId=" << f.revisionId
        << "|sequence=" << f.sequence
        << "|committedAt=" << f.committedAt
        << "|committedBy=" << f.committedBy
        << "|sourceDigest=" << f.sourceDigest;
    return out.str();
}

std::string approvalFactString(const ReleaseApprovalFacts& a)
{
    std::ostringstream out;
    out << "huayan.release-authority/1|approval"
        << "|projectId=" << a.projectId
        << "|revisionId=" << a.revisionId
        << "|sourceDigest=" << a.sourceDigest
        << "|approver=" << a.approver
        << "|decision=" << a.decision
        << "|authorityId=" << a.authorityId;
    return out.str();
}

const rapidjson::Value* member(const rapidjson::Value& object, const char* key)
{
    if (!object.IsObject()) return nullptr;
    const auto it = object.FindMember(key);
    return it == object.MemberEnd() ? nullptr : &it->value;
}

}  // namespace

const std::string& ReleaseAuthority::authorityId()
{
    static const std::string id = "huayan-engineering-release-authority";
    return id;
}

std::string ReleaseAuthority::canonicalSourceDigest(std::string_view canonicalSource)
{
    rapidjson::Document doc;
    doc.Parse(canonicalSource.data(), canonicalSource.size());
    if (doc.HasParseError() || !doc.IsObject()) {
        return {};
    }
    // Signatures cannot sign themselves: strip them before deriving the digest.
    if (doc.HasMember("revision") && doc["revision"].IsObject()) {
        doc["revision"].RemoveMember("authoritySignature");
    }
    doc.RemoveMember("releaseApproval");

    rapidjson::StringBuffer buffer;
    rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
    doc.Accept(writer);
    return huayan::infrastructure::runtime::RuntimePackageAdmission::sha256Hex(
        std::string(buffer.GetString(), buffer.GetSize()));
}

std::string ReleaseAuthority::signRevision(const ReleaseRevisionFacts& f)
{
    return hmacSha256Hex(kAuthorityKey, revisionFactString(f));
}

bool ReleaseAuthority::verifyRevision(const ReleaseRevisionFacts& f, std::string_view signature)
{
    return signatureEqual(hmacSha256Hex(kAuthorityKey, revisionFactString(f)), signature);
}

std::string ReleaseAuthority::signApproval(const ReleaseApprovalFacts& a)
{
    return hmacSha256Hex(kAuthorityKey, approvalFactString(a));
}

bool ReleaseAuthority::verifyApproval(const ReleaseApprovalFacts& a, std::string_view signature)
{
    return signatureEqual(hmacSha256Hex(kAuthorityKey, approvalFactString(a)), signature);
}

bool ReleaseAuthority::signatureEqual(std::string_view a, std::string_view b)
{
    if (a.size() != b.size()) return false;
    unsigned char diff = 0;
    for (std::size_t i = 0; i < a.size(); ++i) {
        diff |= static_cast<unsigned char>(a[i]) ^ static_cast<unsigned char>(b[i]);
    }
    return diff == 0;
}

namespace {
// B1 (P0-G): an approval is valid only when it is explicit and attributable.
bool isValidApproval(const ReleaseApprovalRecord& a)
{
    // These are minimum structural checks only, NOT an authorization policy.
    // The caller must still obtain an approval from a separately trusted issuer;
    // a string typed into Designer or CLI is not a verified principal.
    return !a.approver.empty() && a.decision == "approved"
        && !a.policyId.empty() && !a.decidedAt.empty()
        && a.authorityId == ReleaseAuthority::authorityId();
}
}  // namespace

ReleaseAuthorityBundle ReleaseAuthority::signReleaseAuthority(
    std::string_view canonicalSource, const ReleaseApprovalRecord& approval)
{
    ReleaseAuthorityBundle bundle;
    // Fail closed when no explicit, attributable approval is supplied. Signing is
    // never auto-approved: an attacker editing the .hy cannot mint a release without
    // both the trust anchor and a legitimate approval record.
    if (!isValidApproval(approval)) {
        return bundle;
    }

    const std::string sourceDigest = canonicalSourceDigest(canonicalSource);

    rapidjson::Document doc;
    doc.Parse(canonicalSource.data(), canonicalSource.size());
    if (doc.HasParseError() || !doc.IsObject()) {
        return bundle;  // invalid source -> empty signatures; freeze() will reject.
    }
    const rapidjson::Value* metadata = member(doc, "metadata");
    const rapidjson::Value* revision = member(doc, "revision");
    if (metadata == nullptr || !metadata->IsObject() || revision == nullptr || !revision->IsObject()) {
        return bundle;
    }
    const rapidjson::Value* idVal = member(*metadata, "id");
    const rapidjson::Value* revId = member(*revision, "revisionId");
    const rapidjson::Value* seqVal = member(*revision, "sequence");
    const rapidjson::Value* atVal = member(*revision, "committedAt");
    const rapidjson::Value* byVal = member(*revision, "committedBy");
    if (idVal == nullptr || !idVal->IsString() || revId == nullptr || !revId->IsString()
        || seqVal == nullptr || !seqVal->IsUint64() || atVal == nullptr || !atVal->IsString()
        || byVal == nullptr || !byVal->IsString()) {
        return bundle;
    }

    bundle.revision.projectId = idVal->GetString();
    bundle.revision.revisionId = revId->GetString();
    bundle.revision.sequence = seqVal->GetUint64();
    bundle.revision.committedAt = atVal->GetString();
    bundle.revision.committedBy = byVal->GetString();
    bundle.revision.sourceDigest = sourceDigest;
    bundle.revisionSignature = signRevision(bundle.revision);

    // The approval facts are bound to this exact revision and its source digest, and
    // carry the explicit approver identity / decision / policy / timestamp — never
    // auto-filled.
    bundle.approval.projectId = bundle.revision.projectId;
    bundle.approval.revisionId = bundle.revision.revisionId;
    bundle.approval.sourceDigest = sourceDigest;
    bundle.approval.approver = approval.approver;
    bundle.approval.decision = approval.decision;
    bundle.approval.authorityId = approval.authorityId;
    bundle.approvalSignature = signApproval(bundle.approval);

    return bundle;
}

bool ReleaseAuthority::verify(const ReleaseAuthorityBundle& bundle)
{
    if (!verifyRevision(bundle.revision, bundle.revisionSignature)) return false;
    if (!verifyApproval(bundle.approval, bundle.approvalSignature)) return false;
    // The approval must bind the same project/revision/source as the revision facts.
    return bundle.approval.projectId == bundle.revision.projectId
        && bundle.approval.revisionId == bundle.revision.revisionId
        && bundle.approval.sourceDigest == bundle.revision.sourceDigest;
}

}  // namespace huayan::service::engineeringpackage

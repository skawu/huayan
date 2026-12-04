#include "ReleaseAuthority.h"

#include "runtime_native/ReleaseAuthorityCrypto.h"
#include "runtime_native/ReleaseRevisionSequence.h"
#include "runtime_native/RuntimePackageAdmission.h"

#include <rapidjson/document.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

#include <optional>
#include <sstream>
#include <string>
#include <string_view>

namespace huayan::service::engineeringpackage {

namespace {

// PRIVATE signing key, held ONLY by the controlled release signer. Never embedded in
// Runtime/Designer/Producer binaries. Until loadSigningKey() is called with a valid
// PEM, every sign*() fails closed (returns empty) — verification is always available
// via the embedded PUBLIC key, signing is never.
std::optional<std::string> gSigningKeyPem;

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

bool ReleaseAuthority::loadSigningKey(std::string_view privateKeyPem)
{
    // Validate the key by attempting to parse it; reject garbage fail-closed.
    BIO* bio = BIO_new_mem_buf(privateKeyPem.data(), static_cast<int>(privateKeyPem.size()));
    if (!bio) return false;
    EVP_PKEY* pkey = PEM_read_bio_PrivateKey(bio, nullptr, nullptr, nullptr);
    BIO_free_all(bio);
    if (!pkey) {
        gSigningKeyPem.reset();
        return false;
    }
    EVP_PKEY_free(pkey);
    gSigningKeyPem = std::string(privateKeyPem);
    return true;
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
    if (!gSigningKeyPem) return {};  // fail closed: no controlled signer key loaded
    return huayan::infrastructure::runtime::ecdsaSignSha256(
        *gSigningKeyPem,
        huayan::infrastructure::runtime::releaseRevisionFactString(
            f.projectId, f.revisionId, f.sequence, f.committedAt, f.committedBy, f.sourceDigest));
}

bool ReleaseAuthority::verifyRevision(const ReleaseRevisionFacts& f, std::string_view signature)
{
    return huayan::infrastructure::runtime::ecdsaVerifySha256(
        huayan::infrastructure::runtime::kReleaseAuthorityPublicKeyPem(),
        huayan::infrastructure::runtime::releaseRevisionFactString(
            f.projectId, f.revisionId, f.sequence, f.committedAt, f.committedBy, f.sourceDigest),
        signature);
}

std::string ReleaseAuthority::signApproval(const ReleaseApprovalFacts& a)
{
    if (!gSigningKeyPem) return {};  // fail closed
    return huayan::infrastructure::runtime::ecdsaSignSha256(
        *gSigningKeyPem,
        huayan::infrastructure::runtime::releaseApprovalFactString(
            a.projectId, a.revisionId, a.sourceDigest, a.approver, a.decision, a.authorityId));
}

bool ReleaseAuthority::verifyApproval(const ReleaseApprovalFacts& a, std::string_view signature)
{
    return huayan::infrastructure::runtime::ecdsaVerifySha256(
        huayan::infrastructure::runtime::kReleaseAuthorityPublicKeyPem(),
        huayan::infrastructure::runtime::releaseApprovalFactString(
            a.projectId, a.revisionId, a.sourceDigest, a.approver, a.decision, a.authorityId),
        signature);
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
    // both the trust anchor (controlled signer private key) and a legitimate approval.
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
    const auto sequence =
        huayan::infrastructure::runtime::readRevisionSequence(*revision, "sequence");
    const rapidjson::Value* atVal = member(*revision, "committedAt");
    const rapidjson::Value* byVal = member(*revision, "committedBy");
    if (idVal == nullptr || !idVal->IsString() || revId == nullptr || !revId->IsString()
        || !sequence.has_value() || atVal == nullptr || !atVal->IsString()
        || byVal == nullptr || !byVal->IsString()) {
        return bundle;
    }

    bundle.revision.projectId = idVal->GetString();
    bundle.revision.revisionId = revId->GetString();
    bundle.revision.sequence = *sequence;
    bundle.revision.committedAt = atVal->GetString();
    bundle.revision.committedBy = byVal->GetString();
    bundle.revision.sourceDigest = sourceDigest;
    bundle.revisionSignature = signRevision(bundle.revision);
    if (bundle.revisionSignature.empty()) return bundle;  // no signing key loaded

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
    if (bundle.approvalSignature.empty()) return bundle;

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

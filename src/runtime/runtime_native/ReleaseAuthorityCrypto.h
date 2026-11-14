#pragma once

// Asymmetric release-authority cryptography for B1 (P0-G).
//
// Why asymmetric (ECDSA P-256 / SHA-256) instead of the prior HMAC: with HMAC the
// SAME key signs and verifies, so any binary that can *verify* a release can also
// *forge* one. That makes "controlled signer" impossible — the verifier (Runtime)
// would hold the signing secret. With asymmetric keys the Runtime/Designer/Producer
// embed ONLY the PUBLIC verification key (not a secret) and can NEVER sign; the
// PRIVATE signing key is held exclusively by the controlled release signer
// (out-of-process, e.g. a sealed CI job / HSM), so editing any .hy cannot produce
// a valid release signature.
//
// The PEM keys below are DEV placeholders. In production they are rotated to managed
// secrets: the public key stays embedded (safe), the private key is never embedded
// and is loaded by the signer from a secret store / file at sign time only.

#include <cstdint>
#include <openssl/bio.h>
#include <openssl/err.h>
#include <openssl/evp.h>
#include <openssl/pem.h>
#include <string>
#include <string_view>
#include <vector>

namespace huayan::infrastructure::runtime {

// PUBLIC release-authority verification key (safe to embed / ship).
inline const char* kReleaseAuthorityPublicKeyPem()
{
    return
        "-----BEGIN PUBLIC KEY-----\n"
        "MFkwEwYHKoZIzj0CAQYIKoZIzj0DAQcDQgAEgDM4a5eflLGql83eTeQgOtT73+vn\n"
        "xUBwLlYbulsYhi5RPMJ6dmPxOTCaZbRGJnHf3rHqSrM7ZFURNAQ3Wu5SDA==\n"
        "-----END PUBLIC KEY-----\n";
}

// PUBLIC approver verification key: the controlled signer uses it to verify that an
// approval ticket was actually signed by a recognized approver (the "trusted
// approval source"), not just typed into a CLI flag.
inline const char* kApproverPublicKeyPem()
{
    return
        "-----BEGIN PUBLIC KEY-----\n"
        "MFkwEwYHKoZIzj0CAQYIKoZIzj0DAQcDQgAE+0+dAkHnJoyPjZihAuX/TMv6lcVj\n"
        "YM8nlI84EMlMM+wX6Bb/DP236p+78xvk9Oqj/F6XL1Oaufc4BdE9du2bug==\n"
        "-----END PUBLIC KEY-----\n";
}

inline std::string toHex(const std::vector<unsigned char>& bytes)
{
    static const char* d = "0123456789abcdef";
    std::string out;
    out.reserve(bytes.size() * 2);
    for (unsigned char b : bytes) {
        out.push_back(d[b >> 4]);
        out.push_back(d[b & 0xF]);
    }
    return out;
}

inline std::vector<unsigned char> fromHex(std::string_view hex)
{
    auto nib = [](char c) -> int {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    };
    std::vector<unsigned char> out;
    out.reserve(hex.size() / 2);
    for (std::size_t i = 0; i + 1 < hex.size(); i += 2) {
        const int hi = nib(hex[i]);
        const int lo = nib(hex[i + 1]);
        if (hi < 0 || lo < 0) return {};
        out.push_back(static_cast<unsigned char>((hi << 4) | lo));
    }
    return out;
}

// ECDSA P-256 over SHA-256. `privateKeyPem` is a PEM EC private key. Returns a
// hex-encoded signature, or empty on any failure (fail-closed).
inline std::string ecdsaSignSha256(std::string_view privateKeyPem, std::string_view message)
{
    BIO* bio = BIO_new_mem_buf(privateKeyPem.data(), static_cast<int>(privateKeyPem.size()));
    if (!bio) return {};
    EVP_PKEY* pkey = PEM_read_bio_PrivateKey(bio, nullptr, nullptr, nullptr);
    BIO_free_all(bio);
    if (!pkey) return {};

    EVP_MD_CTX* ctx = EVP_MD_CTX_new();
    std::string sigHex;
    if (ctx && EVP_DigestSignInit(ctx, nullptr, EVP_sha256(), nullptr, pkey) == 1) {
        size_t siglen = 0;
        if (EVP_DigestSign(ctx, nullptr, &siglen,
                           reinterpret_cast<const unsigned char*>(message.data()), message.size()) == 1) {
            std::vector<unsigned char> sig(siglen);
            if (EVP_DigestSign(ctx, sig.data(), &siglen,
                               reinterpret_cast<const unsigned char*>(message.data()), message.size()) == 1) {
                sig.resize(siglen);
                sigHex = toHex(sig);
            }
        }
    }
    EVP_MD_CTX_free(ctx);
    EVP_PKEY_free(pkey);
    return sigHex;
}

// True iff `signatureHex` is a valid ECDSA P-256/SHA-256 signature over `message`
// by `publicKeyPem`. Empty signature => false.
inline bool ecdsaVerifySha256(std::string_view publicKeyPem, std::string_view message,
                              std::string_view signatureHex)
{
    if (signatureHex.empty()) return false;
    const auto sig = fromHex(signatureHex);
    if (sig.empty()) return false;

    BIO* bio = BIO_new_mem_buf(publicKeyPem.data(), static_cast<int>(publicKeyPem.size()));
    if (!bio) return false;
    EVP_PKEY* pkey = PEM_read_bio_PUBKEY(bio, nullptr, nullptr, nullptr);
    BIO_free_all(bio);
    if (!pkey) return false;

    EVP_MD_CTX* ctx = EVP_MD_CTX_new();
    int ok = 0;
    if (ctx && EVP_DigestVerifyInit(ctx, nullptr, EVP_sha256(), nullptr, pkey) == 1) {
        ok = EVP_DigestVerify(ctx, sig.data(), sig.size(),
                              reinterpret_cast<const unsigned char*>(message.data()), message.size());
    }
    EVP_MD_CTX_free(ctx);
    EVP_PKEY_free(pkey);
    return ok == 1;
}

// Canonical fact strings signed by the release authority. Defined ONCE here so the
// signer (ReleaseAuthority) and the verifier (native admission) build byte-identical
// messages — a format drift would invalidate every signature.
inline std::string releaseRevisionFactString(std::string_view projectId, std::string_view revisionId,
                                             std::uint64_t sequence, std::string_view committedAt,
                                             std::string_view committedBy, std::string_view sourceDigest)
{
    std::string out = "huayan.release-authority/1|revision";
    out += "|projectId="; out += projectId;
    out += "|revisionId="; out += revisionId;
    out += "|sequence="; out += std::to_string(sequence);
    out += "|committedAt="; out += committedAt;
    out += "|committedBy="; out += committedBy;
    out += "|sourceDigest="; out += sourceDigest;
    return out;
}

inline std::string releaseApprovalFactString(std::string_view projectId, std::string_view revisionId,
                                             std::string_view sourceDigest, std::string_view approver,
                                             std::string_view decision, std::string_view authorityId)
{
    std::string out = "huayan.release-authority/1|approval";
    out += "|projectId="; out += projectId;
    out += "|revisionId="; out += revisionId;
    out += "|sourceDigest="; out += sourceDigest;
    out += "|approver="; out += approver;
    out += "|decision="; out += decision;
    out += "|authorityId="; out += authorityId;
    return out;
}


// An approval TICKET is a pre-release credential, not the frozen release-baseline
// schema. Its approver signature must bind policyId and decidedAt as well as the
// exact revision and source digest. Using the older releaseApprovalFactString
// here would leave policy and date editable after the approver had signed.
// Length-prefix every field so delimiter characters inside a field cannot
// change which policy or principal was signed.
inline std::string releaseApprovalTicketFactString(
    std::string_view projectId, std::string_view revisionId,
    std::string_view sourceDigest, std::string_view approver,
    std::string_view decision, std::string_view authorityId,
    std::string_view policyId, std::string_view decidedAt)
{
    std::string out = "huayan.release-approval-ticket/2";
    const auto append = [&](std::string_view name, std::string_view value) {
        out += "|";
        out += name;
        out += "=";
        out += std::to_string(value.size());
        out += ":";
        out.append(value.data(), value.size());
    };
    append("projectId", projectId);
    append("revisionId", revisionId);
    append("sourceDigest", sourceDigest);
    append("approver", approver);
    append("decision", decision);
    append("authorityId", authorityId);
    append("policyId", policyId);
    append("decidedAt", decidedAt);
    return out;
}

}  // namespace huayan::infrastructure::runtime

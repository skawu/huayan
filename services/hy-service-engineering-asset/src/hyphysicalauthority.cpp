#include "hyphysicalauthority.h"
#include "hyrootedphysicalreader.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <limits>
#include <memory>
#include <string_view>

#include <openssl/bio.h>
#include <openssl/bn.h>
#include <openssl/ec.h>
#include <openssl/ecdsa.h>
#include <openssl/evp.h>
#include <openssl/obj_mac.h>
#include <openssl/objects.h>
#include <openssl/opensslv.h>
#include <openssl/pem.h>
#if OPENSSL_VERSION_NUMBER >= 0x30000000L
#include <openssl/core_names.h>
#endif

#if defined(__linux__)
#include <cerrno>
#include <fcntl.h>
#include <linux/capability.h>
#include <linux/magic.h>
#include <sys/syscall.h>
#include <sys/vfs.h>
#include <unistd.h>
#endif

namespace huayan::service::engineeringasset {
namespace {
using Bytes = std::vector<unsigned char>;
using Err = AuthorityError;
constexpr auto readScope = "physical-preflight-read";
constexpr auto installation = "installation";
constexpr auto devDomain = "DEV";

bool id(std::string_view s) noexcept {
    if (s.empty() || s.size() > 128) return false;
    auto first = [](unsigned char c) { return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'); };
    return first(static_cast<unsigned char>(s.front())) && std::all_of(s.begin(), s.end(), [&](unsigned char c) {
        return first(c) || c == '.' || c == '_' || c == '-';
    });
}
bool version(std::string_view s) noexcept {
    for (int i = 0; i < 3; ++i) {
        const auto dot = s.find('.');
        if ((i < 2 && dot == std::string_view::npos) || (i == 2 && dot != std::string_view::npos)) return false;
        const auto part = s.substr(0, dot);
        if (part.empty() || (part.size() > 1 && part.front() == '0')) return false;
        std::uint32_t n{};
        const auto parse = std::from_chars(part.data(), part.data() + part.size(), n);
        if (parse.ec != std::errc{} || parse.ptr != part.data() + part.size() || n > 2147483647U) return false;
        if (i < 2) s.remove_prefix(dot + 1);
    }
    return true;
}
int nibble(unsigned char c) noexcept {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
}
bool digest(std::string_view s) noexcept {
    return s.size() == 64 && std::all_of(s.begin(), s.end(), [](unsigned char c) { return nibble(c) >= 0; });
}
bool domain(std::string_view s) noexcept { return s == "DEV" || s == "PRODUCTION"; }
bool source(std::string_view s) noexcept { return s == installation || s == "organization" || s == "local"; }
void appendAscii(Bytes& b, std::string_view v) { b.insert(b.end(), v.begin(), v.end()); }
void n32(Bytes& b, std::uint32_t n) {
    for (int shift = 24; shift >= 0; shift -= 8) b.push_back(static_cast<unsigned char>(n >> shift));
}
void u64(Bytes& b, std::uint64_t n) {
    for (int shift = 56; shift >= 0; shift -= 8) b.push_back(static_cast<unsigned char>(n >> shift));
}
void sfield(Bytes& b, std::string_view s) {
    n32(b, static_cast<std::uint32_t>(s.size()));
    appendAscii(b, s);
}
void dfield(Bytes& b, std::string_view d) {
    for (std::size_t i = 0; i < d.size(); i += 2)
        b.push_back(static_cast<unsigned char>((nibble(d[i]) << 4) | nibble(d[i + 1])));
}
Bytes prefix(std::string_view domainTag) {
    Bytes b; b.reserve(1024); appendAscii(b, domainTag); b.push_back(0); return b;
}

using Key = std::unique_ptr<EVP_PKEY, decltype(&EVP_PKEY_free)>;
using Bio = std::unique_ptr<BIO, decltype(&BIO_free)>;
using KeyContext = std::unique_ptr<EVP_PKEY_CTX, decltype(&EVP_PKEY_CTX_free)>;
using DigestContext = std::unique_ptr<EVP_MD_CTX, decltype(&EVP_MD_CTX_free)>;
using Signature = std::unique_ptr<ECDSA_SIG, decltype(&ECDSA_SIG_free)>;

bool p256(EVP_PKEY* key) noexcept {
#if OPENSSL_VERSION_NUMBER >= 0x30000000L
    if (EVP_PKEY_is_a(key, "EC") != 1) return false;
    std::array<char, 80> group{};
    std::size_t n{};
    if (EVP_PKEY_get_utf8_string_param(key, OSSL_PKEY_PARAM_GROUP_NAME, group.data(), group.size(), &n) != 1 || n >= group.size()) return false;
    const std::string_view name(group.data(), n);
    return name == "prime256v1" || name == "secp256r1" || name == "P-256";
#else
    if (EVP_PKEY_base_id(key) != EVP_PKEY_EC) return false;
    const EC_KEY* ec = EVP_PKEY_get0_EC_KEY(key);
    return ec && EC_KEY_get0_group(ec) && EC_GROUP_get_curve_name(EC_KEY_get0_group(ec)) == NID_X9_62_prime256v1;
#endif
}
Key publicKey(std::string_view pem) {
    Key failure(nullptr, EVP_PKEY_free);
    if (pem.size() > 8192 || (!pem.starts_with("-----BEGIN PUBLIC KEY-----\n") &&
                              !pem.starts_with("-----BEGIN PUBLIC KEY-----\r\n"))) return failure;
    // Exactly one public PEM record, no unrelated or private record accepted.
    const auto end = pem.find("-----END PUBLIC KEY-----");
    if (end == std::string_view::npos || pem.find("-----BEGIN", 1) != std::string_view::npos) return failure;
    const auto suffix = pem.substr(end + std::string_view("-----END PUBLIC KEY-----").size());
    if (!std::all_of(suffix.begin(), suffix.end(), [](char c) { return c == ' ' || c == '\r' || c == '\n' || c == '\t'; })) return failure;
    Bio bio(BIO_new_mem_buf(pem.data(), static_cast<int>(pem.size())), BIO_free);
    if (!bio) return failure;
    Key key(PEM_read_bio_PUBKEY(bio.get(), nullptr, nullptr, nullptr), EVP_PKEY_free);
    if (!key || !p256(key.get())) return failure;
    KeyContext check(EVP_PKEY_CTX_new(key.get(), nullptr), EVP_PKEY_CTX_free);
    if (!check || EVP_PKEY_public_check(check.get()) != 1) return failure;
    return key;
}
bool distinctKeys(EVP_PKEY* a, EVP_PKEY* b) noexcept {
#if OPENSSL_VERSION_NUMBER >= 0x30000000L
    return EVP_PKEY_eq(a, b) == 0;
#else
    return EVP_PKEY_cmp(a, b) == 0;
#endif
}
bool verify(EVP_PKEY* key, const Bytes& data, const Bytes& sig) noexcept {
    if (sig.empty() || sig.size() > 72) return false;
    const auto* begin = sig.data();
    const auto* pos = begin;
    Signature decoded(d2i_ECDSA_SIG(nullptr, &pos, static_cast<long>(sig.size())), ECDSA_SIG_free);
    if (!decoded || pos != begin + sig.size()) return false;
    const BIGNUM *r{}, *s{};
    ECDSA_SIG_get0(decoded.get(), &r, &s);
    if (!r || !s || BN_is_negative(r) || BN_is_zero(r) || BN_is_negative(s) || BN_is_zero(s)) return false;
    const int length = i2d_ECDSA_SIG(decoded.get(), nullptr);
    if (length <= 0 || static_cast<std::size_t>(length) != sig.size()) return false;
    std::array<unsigned char, 72> canonical{};
    auto* out = canonical.data();
    if (i2d_ECDSA_SIG(decoded.get(), &out) != length || !std::equal(sig.begin(), sig.end(), canonical.begin())) return false;
    DigestContext ctx(EVP_MD_CTX_new(), EVP_MD_CTX_free);
    return ctx && EVP_DigestVerifyInit(ctx.get(), nullptr, EVP_sha256(), nullptr, key) == 1 &&
        EVP_DigestVerify(ctx.get(), sig.data(), sig.size(), data.data(), data.size()) == 1;
}

#if defined(__linux__)
// Identity maps of the initial user namespace are an explicitly narrow,
// demonstrable qualification. An ambiguous mapping is NOT VERIFIED; no claim
// is made about the actual physical host's identity from a parent UID alone.
bool initialIdentityMap(const char* path) noexcept {
    int fd = open(path, O_RDONLY | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK);
    if (fd < 0) return false;
    struct statfs fs{};
    bool ok = fstatfs(fd, &fs) == 0 && fs.f_type == PROC_SUPER_MAGIC;
    std::array<char, 4096> buf{};
    std::size_t used = 0;
    if (ok) {
        for (;;) {
            if (used == buf.size()) { ok = false; break; }
            const ssize_t n = read(fd, buf.data() + used, buf.size() - used);
            if (n < 0 && errno == EINTR) continue;
            if (n < 0) { ok = false; break; }
            if (n == 0) break;
            used += static_cast<std::size_t>(n);
        }
    }
    close(fd);
    if (!ok) return false;
    std::string_view raw(buf.data(), used);
    auto ws = [](char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; };
    std::array<std::uint64_t, 3> v{};
    for (auto& x : v) {
        while (!raw.empty() && ws(raw.front())) raw.remove_prefix(1);
        if (raw.empty() || raw.front() < '0' || raw.front() > '9') return false;
        const auto parse = std::from_chars(raw.data(), raw.data() + raw.size(), x);
        if (parse.ec != std::errc{}) return false;
        raw.remove_prefix(static_cast<std::size_t>(parse.ptr - raw.data()));
        if (!raw.empty() && !ws(raw.front())) return false;
    }
    while (!raw.empty() && ws(raw.front())) raw.remove_prefix(1);
    return raw.empty() && v[0] == 0 && v[1] == 0 && v[2] == 4294967295ULL;
}
bool noCapabilities() noexcept {
#if defined(SYS_capget)
    __user_cap_header_struct hdr{_LINUX_CAPABILITY_VERSION_3, 0};
    std::array<__user_cap_data_struct, _LINUX_CAPABILITY_U32S_3> data{};
    if (syscall(SYS_capget, &hdr, data.data()) != 0) return false;
    return std::all_of(data.begin(), data.end(), [](const auto& d) {
        return d.effective == 0 && d.permitted == 0 && d.inheritable == 0;
    });
#else
    return false;
#endif
}
#endif

DevGrantVerification fail(Err e) noexcept { return {e, std::nullopt}; }

} // namespace

std::optional<Bytes> canonicalOriginPayload(const OriginBinding& o) {
    if (!id(o.originId) || !id(o.issuerKeyId) || !domain(o.trustDomain) || !source(o.sourceKind) ||
        !id(o.sourceId) || !id(o.packageId) || !version(o.packageVersion) ||
        !digest(o.rawManifestDigest) || !digest(o.packageDigest) || !o.issuedAtUtcSeconds) return std::nullopt;
    auto b = prefix("HUAYAN-ASSET-ORIGIN-V1");
    for (const auto& s : {o.originId, o.issuerKeyId, o.trustDomain, o.sourceKind, o.sourceId, o.packageId, o.packageVersion}) sfield(b, s);
    dfield(b, o.rawManifestDigest); dfield(b, o.packageDigest); u64(b, o.issuedAtUtcSeconds);
    return b;
}
std::optional<Bytes> canonicalReadGrantPayload(const ReadGrant& g) {
    if (!id(g.grantId) || !id(g.issuerKeyId) || !domain(g.trustDomain) || !id(g.originId) ||
        !source(g.sourceKind) || !id(g.sourceId) || !id(g.rootId) || !id(g.subjectId) || !id(g.packageId) ||
        !version(g.packageVersion) || !digest(g.rawManifestDigest) || !digest(g.packageDigest) ||
        g.scope != readScope || !digest(g.policyRevisionDigest) || !g.issuedAtUtcSeconds ||
        g.expiresAtUtcSeconds <= g.issuedAtUtcSeconds || g.expiresAtUtcSeconds - g.issuedAtUtcSeconds > 300) return std::nullopt;
    auto b = prefix("HUAYAN-ASSET-READ-GRANT-V1");
    for (const auto& s : {g.grantId, g.issuerKeyId, g.trustDomain, g.originId, g.sourceKind, g.sourceId,
                          g.rootId, g.subjectId, g.packageId, g.packageVersion}) sfield(b, s);
    dfield(b, g.rawManifestDigest); dfield(b, g.packageDigest); sfield(b, g.scope); dfield(b, g.policyRevisionDigest);
    u64(b, g.issuedAtUtcSeconds); u64(b, g.expiresAtUtcSeconds);
    return b;
}

std::optional<std::string> devPolicyRevisionDigest(const DevTrustConfig& p) noexcept {
    try {
        constexpr std::size_t maxEntries=4096;
        if (!digest(p.definitionProfileDigest) || p.keys.empty() || p.keys.size()>128 ||
            p.roots.empty() || p.roots.size()>maxEntries || p.rootRegistrationDigests.size()!=p.roots.size() || p.subjects.empty() ||
            p.subjects.size()>maxEntries) return std::nullopt;
        auto b=prefix("HUAYAN-ASSET-DEV-POLICY-GENERATION-V1");
        dfield(b,p.definitionProfileDigest);
        auto ids=[&](const auto& entries) {
            if (entries.size()>maxEntries) return false;
            n32(b,static_cast<std::uint32_t>(entries.size()));
            for (const auto& entry:entries) {
                if (!id(entry)) return false;
                sfield(b,entry);
            }
            return true;
        };
        n32(b,static_cast<std::uint32_t>(p.keys.size()));
        for (const auto& [issuer,key]:p.keys) {
            if (!id(issuer) || (key.role!=DevKeyRole::Origin && key.role!=DevKeyRole::ReadGrant) ||
                key.sourceIds.empty()) return std::nullopt;
            auto publicPart=publicKey(key.publicKeyPem);
            if (!publicPart) return std::nullopt;
            // Canonical SPKI DER binds the actual public key, not PEM formatting.
            const int length=i2d_PUBKEY(publicPart.get(),nullptr);
            if (length<=0 || length>8192) return std::nullopt;
            Bytes der(static_cast<std::size_t>(length)); auto* out=der.data();
            if (i2d_PUBKEY(publicPart.get(),&out)!=length) return std::nullopt;
            sfield(b,issuer);
            sfield(b,key.role==DevKeyRole::Origin ? "origin" : readScope);
            sfield(b,{reinterpret_cast<const char*>(der.data()),der.size()});
            if (!ids(key.sourceIds)) return std::nullopt;
        }
        n32(b,static_cast<std::uint32_t>(p.roots.size()));
        for (const auto& [root,sourceId]:p.roots) {
            const auto registration=p.rootRegistrationDigests.find(root);
            if (!id(root) || !id(sourceId) || registration==p.rootRegistrationDigests.end() ||
                !digest(registration->second)) return std::nullopt;
            sfield(b,root);sfield(b,sourceId);dfield(b,registration->second);
        }
        n32(b,static_cast<std::uint32_t>(p.subjects.size()));
        std::size_t groupBudget=65536;
        for (const auto& [subject,binding]:p.subjects) {
            if (!id(subject) || !binding.uid || !binding.gid ||
                binding.uid==UINT32_MAX || binding.gid==UINT32_MAX ||
                binding.supplementaryGroups.size()>groupBudget) return std::nullopt;
            groupBudget-=binding.supplementaryGroups.size();
            sfield(b,subject);n32(b,binding.uid);n32(b,binding.gid);
            n32(b,static_cast<std::uint32_t>(binding.supplementaryGroups.size()));
            for (const auto group:binding.supplementaryGroups) {
                if (!group || group==UINT32_MAX) return std::nullopt;
                n32(b,group);
            }
        }
        if (!ids(p.revokedOrigins) || !ids(p.revokedGrants) || !ids(p.revokedKeys)) return std::nullopt;
        std::array<unsigned char,32> hash{}; unsigned length{};
        if (EVP_Digest(b.data(),b.size(),hash.data(),&length,EVP_sha256(),nullptr)!=1 || length!=hash.size())
            return std::nullopt;
        constexpr std::string_view hex="0123456789abcdef";
        std::string result;result.reserve(64);
        for (const auto byte:hash) {result.push_back(hex[byte>>4]);result.push_back(hex[byte&15]);}
        return result;
    } catch (...) { return std::nullopt; }
}

std::optional<DevSubjectBinding> currentDevSubject() noexcept {
#if defined(__linux__)
    try {
        if (!initialIdentityMap("/proc/thread-self/uid_map") || !initialIdentityMap("/proc/thread-self/gid_map") || !noCapabilities()) return std::nullopt;
        uid_t ru{}, eu{}, su{};
        gid_t rg{}, eg{}, sg{};
        if (getresuid(&ru, &eu, &su) != 0 || getresgid(&rg, &eg, &sg) != 0 || !eu || !eg ||
            ru != eu || su != eu || rg != eg || sg != eg || eu != geteuid() || eg != getegid() ||
            eu == std::numeric_limits<uid_t>::max() || eg == std::numeric_limits<gid_t>::max() ||
            !currentLinuxFilesystemIdentityMatches(static_cast<std::uint32_t>(eu),static_cast<std::uint32_t>(eg))) return std::nullopt;
        const int count = getgroups(0, nullptr);
        if (count < 0 || count > 65536) return std::nullopt;
        std::vector<gid_t> groups(static_cast<std::size_t>(count));
        if (getgroups(count, groups.data()) != count) return std::nullopt;
        DevSubjectBinding result{static_cast<std::uint32_t>(eu), static_cast<std::uint32_t>(eg), {}};
        for (auto g : groups) {
            if (!g || g == std::numeric_limits<gid_t>::max()) return std::nullopt;
            result.supplementaryGroups.insert(static_cast<std::uint32_t>(g));
        }
        // Detect observable changes while taking identity; we never elevate.
        uid_t ru2{}, eu2{}, su2{}; gid_t rg2{}, eg2{}, sg2{};
        std::vector<gid_t> groups2(groups.size());
        if (getresuid(&ru2,&eu2,&su2) != 0 || getresgid(&rg2,&eg2,&sg2) != 0 ||
            ru2 != ru || eu2 != eu || su2 != su || rg2 != rg || eg2 != eg || sg2 != sg ||
            eu != geteuid() || eg != getegid() ||
            getgroups(count,groups2.data()) != count || groups2 != groups ||
            !currentLinuxFilesystemIdentityMatches(static_cast<std::uint32_t>(eu),static_cast<std::uint32_t>(eg)) || !noCapabilities() ||
            !initialIdentityMap("/proc/thread-self/uid_map") || !initialIdentityMap("/proc/thread-self/gid_map"))
            return std::nullopt;
        return result;
    } catch (...) { return std::nullopt; }
#else
    return std::nullopt;
#endif
}

std::string_view authorityErrorCode(AuthorityError error) noexcept {
    switch (error) {
        case Err::None: return "NONE";
        case Err::SourceUnverified: return "SOURCE_UNVERIFIED";
        case Err::AccessDenied: return "ACCESS_DENIED";
        case Err::GrantExpired: return "GRANT_EXPIRED";
        case Err::AuthorityRevoked: return "AUTHORITY_REVOKED";
        case Err::ContentMismatch: return "CONTENT_MISMATCH";
        case Err::IoFailure: return "IO_FAILURE";
    }
    return "SOURCE_UNVERIFIED";
}

DevGrantVerification verifyDevGrant(const DevTrustPolicyProvider& provider, std::string_view opaqueGrantId) noexcept {
    try {
        const auto steady = std::chrono::steady_clock::now();
        const auto wall = std::chrono::system_clock::now();
        const auto wallSeconds = std::chrono::floor<std::chrono::seconds>(wall.time_since_epoch());
        if (wallSeconds.count() < 0) return fail(Err::GrantExpired);
        const auto utc = static_cast<std::uint64_t>(wallSeconds.count());
        // Provider is installed by trusted composition, not by the caller.
        if (!id(opaqueGrantId)) return fail(Err::AccessDenied);
        const auto supplied = provider.current();
        if (!supplied) return fail(Err::SourceUnverified);
        // Own an immutable value snapshot so a subsequent policy update cannot
        // silently alter the initial transaction's record of authority.
        const auto p = std::make_shared<const DevTrustConfig>(*supplied);
        if (!digest(p->policyRevisionDigest) || !digest(p->definitionProfileDigest)) return fail(Err::SourceUnverified);
        const auto gi = p->grants.find(std::string(opaqueGrantId));
        if (gi == p->grants.end()) return fail(Err::AccessDenied);
        const auto& g = gi->second;
        if (g.grantId != opaqueGrantId || g.trustDomain != devDomain || g.sourceKind != installation || g.scope != readScope)
            return fail(Err::SourceUnverified);
        if (p->revokedGrants.contains(g.grantId) || p->revokedOrigins.contains(g.originId) || p->revokedKeys.contains(g.issuerKeyId))
            return fail(Err::AuthorityRevoked);
        if (g.policyRevisionDigest != p->policyRevisionDigest) return fail(Err::SourceUnverified);
        if (g.expiresAtUtcSeconds <= g.issuedAtUtcSeconds || g.expiresAtUtcSeconds - g.issuedAtUtcSeconds > 300) return fail(Err::GrantExpired);
        const auto oi = p->origins.find(g.originId);
        if (oi == p->origins.end()) return fail(Err::SourceUnverified);
        const auto& o = oi->second;
        if (o.originId != g.originId || o.trustDomain != devDomain || o.sourceKind != installation || o.sourceId != g.sourceId ||
            o.packageId != g.packageId || o.packageVersion != g.packageVersion || o.rawManifestDigest != g.rawManifestDigest ||
            o.packageDigest != g.packageDigest || o.issuedAtUtcSeconds > g.issuedAtUtcSeconds || o.issuerKeyId == g.issuerKeyId)
            return fail(Err::SourceUnverified);
        if (p->revokedKeys.contains(o.issuerKeyId)) return fail(Err::AuthorityRevoked);
        const auto actualRevision=devPolicyRevisionDigest(*p);
        if (!actualRevision || *actualRevision!=p->policyRevisionDigest) return fail(Err::SourceUnverified);
        const auto ok = p->keys.find(o.issuerKeyId), gk = p->keys.find(g.issuerKeyId);
        if (ok == p->keys.end() || gk == p->keys.end() || ok->second.role != DevKeyRole::Origin || gk->second.role != DevKeyRole::ReadGrant ||
            !ok->second.sourceIds.contains(g.sourceId) || !gk->second.sourceIds.contains(g.sourceId)) return fail(Err::SourceUnverified);
        const auto root = p->roots.find(g.rootId);
        const auto sub = p->subjects.find(g.subjectId);
        if (root == p->roots.end() || root->second != g.sourceId || sub == p->subjects.end()) return fail(Err::AccessDenied);
        const auto originPayload = canonicalOriginPayload(o), grantPayload = canonicalReadGrantPayload(g);
        if (!originPayload || !grantPayload) return fail(Err::SourceUnverified);
        auto originKey = publicKey(ok->second.publicKeyPem), grantKey = publicKey(gk->second.publicKeyPem);
        if (!originKey || !grantKey || !distinctKeys(originKey.get(), grantKey.get()) ||
            !verify(originKey.get(), *originPayload, o.signature) || !verify(grantKey.get(), *grantPayload, g.signature))
            return fail(Err::SourceUnverified);

        if (o.issuedAtUtcSeconds > utc || g.issuedAtUtcSeconds > utc || utc >= g.expiresAtUtcSeconds) return fail(Err::GrantExpired);
        // Keep the remaining original wall grant duration on a non-extendable
        // monotonic clock. Quantisation to seconds cannot add a second.
        const auto left = std::chrono::seconds(g.expiresAtUtcSeconds - utc) - (wall.time_since_epoch() - wallSeconds);
        const auto expires = steady + std::chrono::duration_cast<std::chrono::steady_clock::duration>(left);
        const auto actual = currentDevSubject();
        if (!actual || *actual != sub->second) return fail(Err::AccessDenied);
        const auto nowWall = std::chrono::system_clock::now();
        const auto nowSeconds = std::chrono::floor<std::chrono::seconds>(nowWall.time_since_epoch()).count();
        if (nowWall < wall || nowSeconds < 0 || static_cast<std::uint64_t>(nowSeconds) >= g.expiresAtUtcSeconds ||
            std::chrono::steady_clock::now() >= expires) return fail(Err::GrantExpired);
        return {Err::None, VerifiedDevGrant{o, g, *actual, wall, steady, expires, p}};
    } catch (...) { return fail(Err::IoFailure); }
}
AuthorityError verifyDevManifest(const VerifiedDevGrant& v, const ParsedPhysicalManifest& m) noexcept {
    const auto& g = v.grant;
    if (g.trustDomain != devDomain || g.sourceKind != installation || m.sourceKind != g.sourceKind || m.sourceId != g.sourceId)
        return Err::SourceUnverified;
    if (m.packageId != g.packageId || m.packageVersion != g.packageVersion || m.rawManifestDigest != g.rawManifestDigest || m.packageDigest != g.packageDigest)
        return Err::ContentMismatch;
    return Err::None;
}
AuthorityError recheckDevGrant(const DevTrustPolicyProvider& provider, const VerifiedDevGrant& original) noexcept {
    try {
        if (!original.policy) return Err::SourceUnverified;
        const auto t = std::chrono::steady_clock::now();
        const auto w = std::chrono::system_clock::now();
        if (t < original.startedSteady || t >= original.expiresSteady || w < original.startedWall) return Err::GrantExpired;
        auto latest = verifyDevGrant(provider, original.grant.grantId);
        if (!latest.grant) return latest.error;
        const auto& v = *latest.grant;
        if (!v.policy || *v.policy != *original.policy || v.origin != original.origin || v.grant != original.grant || v.subject != original.subject)
            return Err::AuthorityRevoked;
        if (v.startedWall < original.startedWall || v.startedSteady >= original.expiresSteady ||
            std::chrono::steady_clock::now() >= original.expiresSteady || std::chrono::system_clock::now() < original.startedWall)
            return Err::GrantExpired;
        return Err::None;
    } catch (...) { return Err::IoFailure; }
}

} // namespace huayan::service::engineeringasset

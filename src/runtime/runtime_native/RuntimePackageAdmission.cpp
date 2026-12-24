// ─────────────────────────────────────────────────────────────────────────────
// Provenance (P0-E4): vendored from PR #2966 HEAD 93d1e38a
//   services/hy-service-runtime-engine/src/RuntimePackageAdmission.cpp
// Sole delta vs upstream is compile-only (no schema/digest/trust change):
//   * split 5 comma-declared `auto` statements that mixed optional<string> and
//     optional<uint64_t> (MSVC C3538) into separate declarations;
//   * internal helpers renamed Entry -> RtpEntry / Sha256 -> RtpSha256 to satisfy
//     the repo class-name-uniqueness gate.
// This is the SINGLE home of the native admission authority (compiled once via the
// `hy_runtime_package_native` library), not re-vendored/recompiled per target.
// ─────────────────────────────────────────────────────────────────────────────
#include "RuntimePackageAdmission.h"

#include "FormalRuntimeProjection.h"
#include "ReleaseRevisionSequence.h"
#include "ReleaseSourceDigest.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iterator>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string_view>
#include <tuple>

#include <rapidjson/document.h>

#include "ReleaseAuthorityCrypto.h"

namespace huayan::infrastructure::runtime {
namespace {

constexpr std::uintmax_t kMaxManifestBytes = 1024 * 1024;
constexpr std::uintmax_t kMaxSnapshotBytes = 16 * 1024 * 1024;
constexpr std::size_t kMaxResources = 4096;
constexpr std::size_t kMaxDependencies = 512;
constexpr std::size_t kMaxAdapters = 256;
constexpr std::size_t kMaxEnvironmentRequirements = 256;
constexpr std::uintmax_t kMaxResourceBytes = 256ULL * 1024ULL * 1024ULL;

struct RtpSha256 {
    std::array<std::uint32_t, 8> state{
        0x6a09e667U, 0xbb67ae85U, 0x3c6ef372U, 0xa54ff53aU,
        0x510e527fU, 0x9b05688cU, 0x1f83d9abU, 0x5be0cd19U};
    std::array<std::uint8_t, 64> block{};
    std::uint64_t totalBytes{0};
    std::size_t used{0};
    static constexpr std::array<std::uint32_t, 64> k{
        0x428a2f98U,0x71374491U,0xb5c0fbcfU,0xe9b5dba5U,0x3956c25bU,0x59f111f1U,0x923f82a4U,0xab1c5ed5U,
        0xd807aa98U,0x12835b01U,0x243185beU,0x550c7dc3U,0x72be5d74U,0x80deb1feU,0x9bdc06a7U,0xc19bf174U,
        0xe49b69c1U,0xefbe4786U,0x0fc19dc6U,0x240ca1ccU,0x2de92c6fU,0x4a7484aaU,0x5cb0a9dcU,0x76f988daU,
        0x983e5152U,0xa831c66dU,0xb00327c8U,0xbf597fc7U,0xc6e00bf3U,0xd5a79147U,0x06ca6351U,0x14292967U,
        0x27b70a85U,0x2e1b2138U,0x4d2c6dfcU,0x53380d13U,0x650a7354U,0x766a0abbU,0x81c2c92eU,0x92722c85U,
        0xa2bfe8a1U,0xa81a664bU,0xc24b8b70U,0xc76c51a3U,0xd192e819U,0xd6990624U,0xf40e3585U,0x106aa070U,
        0x19a4c116U,0x1e376c08U,0x2748774cU,0x34b0bcb5U,0x391c0cb3U,0x4ed8aa4aU,0x5b9cca4fU,0x682e6ff3U,
        0x748f82eeU,0x78a5636fU,0x84c87814U,0x8cc70208U,0x90befffaU,0xa4506cebU,0xbef9a3f7U,0xc67178f2U};

    static std::uint32_t rotr(std::uint32_t x, unsigned n) { return (x >> n) | (x << (32U - n)); }

    void transform(const std::uint8_t* p) {
        std::array<std::uint32_t, 64> w{};
        for (std::size_t i = 0; i < 16; ++i) {
            w[i] = (static_cast<std::uint32_t>(p[i * 4]) << 24U)
                 | (static_cast<std::uint32_t>(p[i * 4 + 1]) << 16U)
                 | (static_cast<std::uint32_t>(p[i * 4 + 2]) << 8U)
                 | static_cast<std::uint32_t>(p[i * 4 + 3]);
        }
        for (std::size_t i = 16; i < 64; ++i) {
            const auto s0 = rotr(w[i - 15], 7) ^ rotr(w[i - 15], 18) ^ (w[i - 15] >> 3U);
            const auto s1 = rotr(w[i - 2], 17) ^ rotr(w[i - 2], 19) ^ (w[i - 2] >> 10U);
            w[i] = w[i - 16] + s0 + w[i - 7] + s1;
        }
        auto a=state[0], b=state[1], c=state[2], d=state[3];
        auto e=state[4], f=state[5], g=state[6], h=state[7];
        for (std::size_t i=0;i<64;++i) {
            const auto s1=rotr(e,6)^rotr(e,11)^rotr(e,25);
            const auto ch=(e&f)^((~e)&g);
            const auto t1=h+s1+ch+k[i]+w[i];
            const auto s0=rotr(a,2)^rotr(a,13)^rotr(a,22);
            const auto maj=(a&b)^(a&c)^(b&c);
            const auto t2=s0+maj;
            h=g; g=f; f=e; e=d+t1; d=c; c=b; b=a; a=t1+t2;
        }
        state[0]+=a; state[1]+=b; state[2]+=c; state[3]+=d;
        state[4]+=e; state[5]+=f; state[6]+=g; state[7]+=h;
    }

    void update(const std::uint8_t* data, std::size_t size) {
        totalBytes += size;
        while (size > 0) {
            const auto n = std::min<std::size_t>(64 - used, size);
            std::copy_n(data, n, block.data() + used);
            used += n; data += n; size -= n;
            if (used == 64) { transform(block.data()); used = 0; }
        }
    }

    std::array<std::uint8_t, 32> finish() {
        const auto bitLength = totalBytes * 8ULL;
        const std::uint8_t one = 0x80, zero = 0;
        update(&one, 1);
        while (used != 56) update(&zero, 1);
        std::array<std::uint8_t, 8> len{};
        for (int i = 0; i < 8; ++i) len[7 - i] = static_cast<std::uint8_t>(bitLength >> (i * 8));
        update(len.data(), len.size());
        std::array<std::uint8_t, 32> out{};
        for (std::size_t i = 0; i < 8; ++i) {
            out[i*4] = static_cast<std::uint8_t>(state[i] >> 24U);
            out[i*4+1] = static_cast<std::uint8_t>(state[i] >> 16U);
            out[i*4+2] = static_cast<std::uint8_t>(state[i] >> 8U);
            out[i*4+3] = static_cast<std::uint8_t>(state[i]);
        }
        return out;
    }
};

struct RtpEntry { std::string path; std::uint64_t size{}; std::string digest; };
struct SnapshotDescriptor { std::string snapshotId; RtpEntry entry; };

std::string hex(const std::array<std::uint8_t,32>& bytes) {
    std::ostringstream os; os << std::hex << std::setfill('0');
    for (auto b : bytes) os << std::setw(2) << static_cast<unsigned>(b);
    return os.str();
}

void reject(RuntimePackageAdmissionResult& r, std::string code,
            std::string message, std::string path = {}) {
    r.diagnostics.push_back({std::move(code), std::move(message), std::move(path)});
}

bool memberCount(const rapidjson::Value& o, rapidjson::SizeType expected) {
    return o.IsObject() && o.MemberCount() == expected;
}
const rapidjson::Value* memberObject(const rapidjson::Value& o, const char* name) {
    auto it = o.FindMember(name); return it != o.MemberEnd() && it->value.IsObject() ? &it->value : nullptr;
}
const rapidjson::Value* memberArray(const rapidjson::Value& o, const char* name) {
    auto it = o.FindMember(name); return it != o.MemberEnd() && it->value.IsArray() ? &it->value : nullptr;
}
std::optional<std::string> memberString(const rapidjson::Value& o, const char* name) {
    auto it = o.FindMember(name); if (it == o.MemberEnd() || !it->value.IsString()) return std::nullopt;
    return std::string(it->value.GetString(), it->value.GetStringLength());
}
std::optional<std::uint64_t> memberUint64(const rapidjson::Value& o, const char* name) {
    auto it = o.FindMember(name); if (it == o.MemberEnd() || !it->value.IsUint64()) return std::nullopt;
    return it->value.GetUint64();
}

bool isLowerRtpSha256(std::string_view s) {
    return s.size() == 64 && std::all_of(s.begin(), s.end(), [](unsigned char c) {
        return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
    });
}
std::string lowerAscii(std::string s) {
    for (char& c : s) if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return s;
}
bool exactVersion(std::string_view v) {
    if (v.empty() || lowerAscii(std::string(v)) == "latest") return false;
    return v.find_first_of("*^~<>= ") == std::string_view::npos;
}
bool isRequirementKey(std::string_view value) {
    return !value.empty() && std::all_of(value.begin(), value.end(), [](unsigned char c) {
        return std::isalnum(c) || c == '.' || c == '_' || c == '-';
    });
}
bool isNormalizedRelativePath(std::string_view p) {
    if (p.empty() || p.front() == '/' || p.find('\\') != std::string_view::npos) return false;
    if (p.size() >= 2 && std::isalpha(static_cast<unsigned char>(p[0])) && p[1] == ':') return false;
    std::string part; std::istringstream in{std::string(p)};
    while (std::getline(in, part, '/')) if (part.empty() || part == "." || part == "..") return false;
    return true;
}
std::string readBounded(const std::filesystem::path& path, std::uintmax_t maxBytes) {
    std::error_code ec; const auto sz = std::filesystem::file_size(path, ec);
    if (ec || sz > maxBytes) throw std::runtime_error("file size outside admission bound");
    std::ifstream in(path, std::ios::binary); if (!in) throw std::runtime_error("cannot open file");
    // #3102 R07：file_size 与读取之间文件可能增长；按块读取时再次强制上界，
    // 避免 TOCTOU 把超限内容整体读入内存。
    std::string bytes;
    bytes.reserve(static_cast<std::size_t>(std::min(sz, maxBytes)));
    char chunk[8192];
    while (in) {
        in.read(chunk, static_cast<std::streamsize>(sizeof(chunk)));
        const std::streamsize n = in.gcount();
        if (n > 0) {
            if (static_cast<std::uintmax_t>(bytes.size()) + static_cast<std::uintmax_t>(n) > maxBytes)
                throw std::runtime_error("file grew past admission bound during read");
            bytes.append(chunk, static_cast<std::size_t>(n));
        }
    }
    if (in.bad()) throw std::runtime_error("file read failed");
    if (bytes.size() >= 3 && static_cast<unsigned char>(bytes[0]) == 0xef
        && static_cast<unsigned char>(bytes[1]) == 0xbb
        && static_cast<unsigned char>(bytes[2]) == 0xbf) {
        throw std::runtime_error("UTF-8 BOM is not permitted in canonical package JSON");
    }
    return bytes;
}
bool safeContainedRegularFile(const std::filesystem::path& root, const std::string& rel) {
    std::error_code ec; const auto rootCanonical = std::filesystem::weakly_canonical(root, ec); if (ec) return false;
    auto current = root;
    for (const auto& part : std::filesystem::path(rel)) {
        current /= part; if (std::filesystem::is_symlink(current, ec) || ec) return false;
    }
    const auto candidateCanonical = std::filesystem::weakly_canonical(root / std::filesystem::path(rel), ec);
    if (ec || !std::filesystem::is_regular_file(candidateCanonical, ec) || ec) return false;
    auto r = rootCanonical.begin(), re = rootCanonical.end(), c = candidateCanonical.begin(), ce = candidateCanonical.end();
    for (; r != re; ++r, ++c) if (c == ce || *r != *c) return false;
    return true;
}

bool parseEntry(const rapidjson::Value& v, RtpEntry& out) {
    if (!memberCount(v, 3)) return false;
    const auto p = memberString(v, "path");
    const auto s = memberUint64(v, "size");
    const auto d = memberString(v, "sha256");
    if (!p || !s || !d || !isNormalizedRelativePath(*p) || !isLowerRtpSha256(*d)) return false;
    out = {*p, *s, *d}; return true;
}
bool parseSnapshot(const rapidjson::Value& v, SnapshotDescriptor& out) {
    if (!memberCount(v, 4)) return false;
    const auto id = memberString(v, "snapshotId");
    const auto p = memberString(v, "path");
    const auto s = memberUint64(v, "size");
    const auto d = memberString(v, "sha256");
    if (!id || id->empty() || !p || *p != "runtime-snapshot.json" || !s || *s > kMaxSnapshotBytes || !d || !isLowerRtpSha256(*d)) return false;
    out = {*id, {*p, *s, *d}}; return true;
}
void sortDependencyFacts(std::vector<RuntimePackageDependencyFact>& values) {
    std::sort(values.begin(), values.end(), [](const auto& a, const auto& b) {
        return std::tie(a.id, a.version, a.sha256) < std::tie(b.id, b.version, b.sha256);
    });
}
bool parseDependencies(const rapidjson::Value& array, std::vector<RuntimePackageDependencyFact>& out, RuntimePackageAdmissionResult& r) {
    std::set<std::string> ids;
    for (const auto& v : array.GetArray()) {
        if (!memberCount(v, 3)) { reject(r, "PACKAGE_MANIFEST_INVALID", "dependency entry shape is invalid", "manifest.json"); return false; }
        const auto id=memberString(v,"id"), ver=memberString(v,"version"), dig=memberString(v,"sha256");
        if (!id || id->empty() || !ver || !exactVersion(*ver) || !dig || !isLowerRtpSha256(*dig) || !ids.insert(*id).second) {
            reject(r, "PACKAGE_MANIFEST_INVALID", "dependency must have unique id, exact version and SHA-256", "manifest.json"); return false;
        }
        out.push_back({*id,*ver,*dig});
    }
    return true;
}
bool parseAdapters(const rapidjson::Value& array, std::vector<RuntimePackageAdapterFact>& out, RuntimePackageAdmissionResult& r) {
    std::set<std::string> ids;
    for (const auto& v : array.GetArray()) {
        if (!memberCount(v, 2)) { reject(r, "PACKAGE_MANIFEST_INVALID", "adapter requirement shape is invalid", "manifest.json"); return false; }
        const auto id=memberString(v,"capability"), ver=memberString(v,"version");
        if (!id || id->empty() || !ver || !exactVersion(*ver) || !ids.insert(*id).second) {
            reject(r, "PACKAGE_MANIFEST_INVALID", "adapter requirement must have unique capability and exact version", "manifest.json"); return false;
        }
        out.push_back({*id,*ver});
    }
    return true;
}
bool parseEnvironment(const rapidjson::Value& array,
                      std::vector<RuntimeEnvironmentRequirement>& out,
                      RuntimePackageAdmissionResult& r,
                      const char* diagnosticPath) {
    std::set<std::string> keys;
    for (const auto& v : array.GetArray()) {
        if (!memberCount(v, 3)) {
            reject(r, "PACKAGE_MANIFEST_INVALID", "environment requirement shape is invalid", diagnosticPath); return false;
        }
        const auto key=memberString(v,"requirementKey"), kind=memberString(v,"kind"), contract=memberString(v,"contract");
        if (!key || !isRequirementKey(*key) || !kind || kind->empty() || !contract || contract->empty() || !keys.insert(*key).second) {
            reject(r, "PACKAGE_MANIFEST_INVALID", "environment requirements need unique requirementKey, kind and contract", diagnosticPath); return false;
        }
        out.push_back({*key,*kind,*contract});
    }
    return true;
}

} // namespace

std::string RuntimePackageAdmission::sha256Hex(std::string_view bytes) {
    RtpSha256 h; h.update(reinterpret_cast<const std::uint8_t*>(bytes.data()), bytes.size()); return hex(h.finish());
}
std::string RuntimePackageAdmission::sha256FileHex(const std::filesystem::path& path) {
    std::ifstream in(path, std::ios::binary); if (!in) throw std::runtime_error("cannot open file for SHA-256");
    RtpSha256 h; std::array<char,64*1024> buf{};
    while (in) {
        in.read(buf.data(), static_cast<std::streamsize>(buf.size())); const auto n=in.gcount();
        if (n > 0) h.update(reinterpret_cast<const std::uint8_t*>(buf.data()), static_cast<std::size_t>(n));
    }
    if (!in.eof()) throw std::runtime_error("failed while hashing file"); return hex(h.finish());
}

RuntimePackageAdmissionResult RuntimePackageAdmission::admit(const std::filesystem::path& packageRoot) const {
    RuntimePackageAdmissionResult r; std::error_code ec;
    if (!std::filesystem::is_directory(packageRoot, ec) || ec || std::filesystem::is_symlink(packageRoot, ec)) {
        reject(r,"PACKAGE_PATH_INVALID","package root is not a normal directory",packageRoot.string()); return r;
    }
    if (!safeContainedRegularFile(packageRoot,"manifest.json")) { reject(r,"PACKAGE_MANIFEST_INVALID","manifest.json missing or unsafe","manifest.json"); return r; }
    if (!safeContainedRegularFile(packageRoot,"runtime-snapshot.json")) { reject(r,"RUNTIME_SNAPSHOT_INVALID","runtime-snapshot.json missing or unsafe","runtime-snapshot.json"); return r; }

    std::string manifest;
    try { manifest=readBounded(packageRoot/"manifest.json",kMaxManifestBytes); }
    catch(const std::exception& ex) { reject(r,"PACKAGE_MANIFEST_INVALID",ex.what(),"manifest.json"); return r; }
    rapidjson::Document doc; doc.Parse<rapidjson::kParseValidateEncodingFlag>(manifest.data(),manifest.size());
    if (doc.HasParseError() || !memberCount(doc,10)) { reject(r,"PACKAGE_MANIFEST_INVALID","manifest JSON does not match v1 root shape","manifest.json"); return r; }

    const auto contract=memberString(doc,"contract");
    const auto* pkg=memberObject(doc,"package"), *src=memberObject(doc,"source"), *runtime=memberObject(doc,"runtime"), *snap=memberObject(doc,"snapshot"), *integ=memberObject(doc,"integrity");
    const auto* deps=memberArray(doc,"dependencies"), *resources=memberArray(doc,"resources"), *adapters=memberArray(doc,"adapters"), *env=memberArray(doc,"environmentRequirements");
    if (!contract||!pkg||!src||!runtime||!snap||!integ||!deps||!resources||!adapters||!env) { reject(r,"PACKAGE_MANIFEST_INVALID","required manifest members are missing","manifest.json"); return r; }
    if (*contract!="huayan.runtime-package-manifest/1") { reject(r,"PACKAGE_FORMAT_UNSUPPORTED","unsupported package manifest contract","manifest.json"); return r; }
    if (!memberCount(*pkg,2)||!memberCount(*src,3)||!memberCount(*runtime,2)||!memberCount(*integ,3)) { reject(r,"PACKAGE_MANIFEST_INVALID","manifest nested object shape is invalid","manifest.json"); return r; }

    const auto packageId=memberString(*pkg,"id"), packageVersion=memberString(*pkg,"version"), projectId=memberString(*src,"projectId"), releaseBaselineId=memberString(*src,"releaseBaselineId");
    const auto projectRevision=readRevisionSequence(*src,"projectRevision");
    const auto runtimeProduct=memberString(*runtime,"product");
    const auto runtimeContract=memberString(*runtime,"contract");
    const auto algorithm=memberString(*integ,"algorithm"), integrityContract=memberString(*integ,"contract"), packageDigest=memberString(*integ,"packageDigest");
    if (!packageId||packageId->empty()||!packageVersion||!exactVersion(*packageVersion)||!projectId||projectId->empty()||!projectRevision||*projectRevision==0||!releaseBaselineId||releaseBaselineId->empty()||!runtimeProduct||runtimeProduct->empty()||!runtimeContract||runtimeContract->empty()) {
        reject(r,"PACKAGE_MANIFEST_INVALID","package/source/runtime identity is incomplete or version is not exact","manifest.json"); return r;
    }
    if (!algorithm||*algorithm!="SHA-256"||!integrityContract||*integrityContract!="huayan.runtime-package-integrity/1") { reject(r,"PACKAGE_FORMAT_UNSUPPORTED","unsupported integrity algorithm or contract","manifest.json"); return r; }
    if (!packageDigest||!isLowerRtpSha256(*packageDigest)) { reject(r,"PACKAGE_MANIFEST_INVALID","packageDigest must be lowercase SHA-256","manifest.json"); return r; }
    if (resources->Size()>kMaxResources||deps->Size()>kMaxDependencies||adapters->Size()>kMaxAdapters||env->Size()>kMaxEnvironmentRequirements) { reject(r,"PACKAGE_MANIFEST_INVALID","manifest list count exceeds admission bound","manifest.json"); return r; }

    SnapshotDescriptor snapshot;
    if (!parseSnapshot(*snap,snapshot)) { reject(r,"PACKAGE_MANIFEST_INVALID","snapshot descriptor is invalid or unsupported","manifest.json"); return r; }
    std::vector<RtpEntry> entries{snapshot.entry}; std::set<std::string> identities{"runtime-snapshot.json"}, caseFolded{"runtime-snapshot.json"};
    for (const auto& v : resources->GetArray()) {
        RtpEntry e;
        if (!parseEntry(v,e)||e.path.rfind("resources/",0)!=0||e.size>kMaxResourceBytes) { reject(r,"PACKAGE_PATH_INVALID","resource descriptor is invalid","manifest.json"); return r; }
        if (!identities.insert(e.path).second||!caseFolded.insert(lowerAscii(e.path)).second) { reject(r,"PACKAGE_PATH_INVALID","duplicate or case-colliding package entry identity",e.path); return r; }
        entries.push_back(std::move(e));
    }

    std::vector<RuntimePackageDependencyFact> requiredDependencies;
    std::vector<RuntimePackageAdapterFact> requiredAdapters;
    std::vector<RuntimeEnvironmentRequirement> environmentRequirements;
    if (!parseDependencies(*deps,requiredDependencies,r)||!parseAdapters(*adapters,requiredAdapters,r)||!parseEnvironment(*env,environmentRequirements,r,"manifest.json")) return r;

    for (const auto& e : entries) {
        if (!safeContainedRegularFile(packageRoot,e.path)) { reject(r,"PACKAGE_INTEGRITY_MISMATCH","listed entry missing, symlinked or outside package root",e.path); return r; }
        const auto p=packageRoot/std::filesystem::path(e.path); const auto size=std::filesystem::file_size(p,ec);
        if (ec||size!=e.size) { reject(r,"PACKAGE_INTEGRITY_MISMATCH","listed entry size mismatch",e.path); return r; }
        try { if (sha256FileHex(p)!=e.digest) { reject(r,"PACKAGE_INTEGRITY_MISMATCH","listed entry digest mismatch",e.path); return r; } }
        catch(const std::exception& ex) { reject(r,"PACKAGE_INTEGRITY_MISMATCH",ex.what(),e.path); return r; }
    }
    for (std::filesystem::directory_iterator it(packageRoot,ec),end; !ec&&it!=end; it.increment(ec)) {
        const auto name=it->path().filename().generic_string();
        if (name!="manifest.json"&&name!="runtime-snapshot.json"&&name!="resources") { reject(r,"PACKAGE_PATH_INVALID","unexpected top-level package entry",name); return r; }
    }
    if (ec) { reject(r,"PACKAGE_PATH_INVALID","failed to enumerate package root",packageRoot.string()); return r; }
    const auto resourcesRoot=packageRoot/"resources";
    if (std::filesystem::exists(resourcesRoot,ec)&&!ec) {
        if (std::filesystem::is_symlink(resourcesRoot,ec)||ec) { reject(r,"PACKAGE_PATH_INVALID","resources root may not be a symlink","resources"); return r; }
        for (std::filesystem::recursive_directory_iterator it(resourcesRoot,ec),end; !ec&&it!=end; it.increment(ec)) {
            if (it->is_symlink(ec)||ec) { reject(r,"PACKAGE_PATH_INVALID","resource tree contains a symlink",it->path().generic_string()); return r; }
            if (it->is_directory()) continue;
            const auto rel=std::filesystem::relative(it->path(),packageRoot,ec).generic_string();
            if (ec||!identities.contains(rel)) { reject(r,"PACKAGE_INTEGRITY_MISMATCH","unexpected integrity-covered resource",rel); return r; }
        }
        if (ec) { reject(r,"PACKAGE_PATH_INVALID","failed to enumerate resource tree","resources"); return r; }
    }

    RuntimePackageIntegrityFacts facts;
    facts.packageId=*packageId; facts.packageVersion=*packageVersion; facts.projectId=*projectId; facts.projectRevision=*projectRevision;
    facts.releaseBaselineId=*releaseBaselineId; facts.snapshotId=snapshot.snapshotId; facts.runtimeProduct=*runtimeProduct; facts.runtimeContract=*runtimeContract;
    for (const auto& e : entries) facts.entries.push_back({e.path,e.size,e.digest});
    facts.dependencies=requiredDependencies; facts.adapters=requiredAdapters; facts.environmentRequirements=environmentRequirements;
    const auto actualPackageDigest=packageDigestHex(facts);
    if (actualPackageDigest!=*packageDigest) { reject(r,"PACKAGE_INTEGRITY_MISMATCH","package digest mismatch","manifest.json"); return r; }

    RuntimeFormalProjectionResult projection;

    // B1 (P0-G): a self-consistent integrity digest only proves the package is internally
    // consistent; it does NOT prove a trusted release authority signed it. A forger can
    // mint a self-consistent package with any releaseBaselineId and still be admitted. So
    // we now verify the embedded signed ReleaseBaseline against the release authority's
    // PUBLIC key (the private key is held only by the controlled signer, never in this
    // binary), and bind the signed facts to this manifest. Missing/forged/unbound
    // baselines are rejected — closing the trust gap between integrity and authorization.
    {
        const std::filesystem::path baselinePath = packageRoot / "resources" / "release-baseline.json";
        if (!safeContainedRegularFile(packageRoot, "resources/release-baseline.json")) {
            reject(r, "PACKAGE_RELEASE_AUTHORITY_MISSING",
                   "release-baseline.json is missing or unsafe", "resources/release-baseline.json");
            return r;
        }
        std::string baselineJson;
        try { baselineJson = readBounded(baselinePath, kMaxManifestBytes); }
        catch (const std::exception& ex) {
            reject(r, "PACKAGE_RELEASE_AUTHORITY_MISSING", ex.what(), "resources/release-baseline.json");
            return r;
        }
        rapidjson::Document base;
        base.Parse<rapidjson::kParseValidateEncodingFlag>(baselineJson.data(), baselineJson.size());
        if (base.HasParseError() || !base.IsObject()) {
            reject(r, "PACKAGE_RELEASE_AUTHORITY_UNVERIFIED",
                   "release-baseline record is not a valid JSON object", "resources/release-baseline.json");
            return r;
        }
        const auto bid = memberString(base, "baselineId");
        const auto bpid = memberString(base, "projectId");
        const auto brid = memberString(base, "revisionId");
        const auto bseq = readRevisionSequence(base, "sequence");
        const auto bat = memberString(base, "committedAt");
        const auto bby = memberString(base, "committedBy");
        const auto bsrc = memberString(base, "sourceDigest");
        const auto bRevSig = memberString(base, "revisionAuthoritySignature");
        const auto* approval = memberObject(base, "releaseApproval");
        if (!bid || !bpid || !brid || !bseq || *bseq == 0 || !bat || !bby || !bsrc || !bRevSig || !approval) {
            reject(r, "PACKAGE_RELEASE_AUTHORITY_UNVERIFIED",
                   "release-baseline record is missing or invalid required signed facts", "resources/release-baseline.json");
            return r;
        }
        const auto approver = memberString(*approval, "approver");
        const auto decision = memberString(*approval, "decision");
        const auto authorityId = memberString(*approval, "authorityId");
        const auto appSig = memberString(*approval, "signature");
        if (!approver || !decision || !authorityId || !appSig) {
            reject(r, "PACKAGE_RELEASE_AUTHORITY_UNVERIFIED",
                   "release-baseline approval is missing required signed facts", "resources/release-baseline.json");
            return r;
        }
        const std::string revFact =
            releaseRevisionFactString(*bpid, *brid, *bseq, *bat, *bby, *bsrc);
        if (!ecdsaVerifySha256(kReleaseAuthorityPublicKeyPem(), revFact, *bRevSig)) {
            reject(r, "PACKAGE_RELEASE_AUTHORITY_UNVERIFIED",
                   "revision signature is not valid under the release authority", "resources/release-baseline.json");
            return r;
        }
        const std::string appFact =
            releaseApprovalFactString(*bpid, *brid, *bsrc, *approver, *decision, *authorityId);
        if (!ecdsaVerifySha256(kReleaseAuthorityPublicKeyPem(), appFact, *appSig)) {
            reject(r, "PACKAGE_RELEASE_AUTHORITY_UNVERIFIED",
                   "release-approval signature is not valid under the release authority", "resources/release-baseline.json");
            return r;
        }
        if (*decision != "approved") {
            reject(r, "PACKAGE_RELEASE_APPROVAL_INVALID",
                   "signed release decision is not approved", "resources/release-baseline.json");
            return r;
        }
        // Bind the signed facts to THIS manifest: the baseline must describe the same
        // project/revision the manifest claims, so a valid signature for a different
        // package cannot be transplanted here.
        if (*bpid != *projectId || *bid != *releaseBaselineId || *bseq != *projectRevision) {
            reject(r, "PACKAGE_RELEASE_AUTHORITY_UNVERIFIED",
                   "signed baseline facts do not match the manifest identity", "resources/release-baseline.json");
            return r;
        }
        const auto* baselineDependencies = memberArray(base, "dependencies");
        if (baselineDependencies == nullptr) {
            reject(r, "PACKAGE_RELEASE_DEPENDENCY_MISMATCH",
                   "signed baseline has no dependency array", "resources/release-baseline.json");
            return r;
        }
        std::vector<RuntimePackageDependencyFact> signedDependencies;
        std::set<std::string> signedDependencyIds;
        for (const auto& d : baselineDependencies->GetArray()) {
            const auto id = memberString(d, "id");
            const auto version = memberString(d, "version");
            const auto digest = memberString(d, "sha256");
            if (!memberCount(d, 3) || !id || id->empty() || !version || !exactVersion(*version)
                || !digest || !isLowerRtpSha256(*digest)
                || !signedDependencyIds.insert(*id).second) {
                reject(r, "PACKAGE_RELEASE_DEPENDENCY_MISMATCH",
                       "signed dependency entry is invalid", "resources/release-baseline.json");
                return r;
            }
            signedDependencies.push_back({*id, *version, *digest});
        }
        auto manifestDependencies = requiredDependencies;
        sortDependencyFacts(signedDependencies);
        sortDependencyFacts(manifestDependencies);
        if (signedDependencies != manifestDependencies) {
            reject(r, "PACKAGE_RELEASE_DEPENDENCY_MISMATCH",
                   "manifest dependencies differ from the signed baseline closure", "manifest.json");
            return r;
        }

        // A self-consistent package and a valid signature are not enough: the actual
        // integrity-covered project.json must be the exact source whose digest was
        // signed. Reject a swapped/re-encoded source before any Runtime consumption.
        const std::filesystem::path sourcePath = packageRoot / "resources" / "project.json";
        if (!identities.contains("resources/project.json")
            || !safeContainedRegularFile(packageRoot, "resources/project.json")) {
            reject(r, "PACKAGE_RELEASE_SOURCE_MISMATCH",
                   "signed source resource is missing or not integrity-covered", "resources/project.json");
            return r;
        }
        std::string sourceJson;
        try { sourceJson = readBounded(sourcePath, kMaxResourceBytes); }
        catch (const std::exception& ex) {
            reject(r, "PACKAGE_RELEASE_SOURCE_MISMATCH", ex.what(), "resources/project.json");
            return r;
        }
        rapidjson::Document sourceDoc;
        sourceDoc.Parse<rapidjson::kParseValidateEncodingFlag>(sourceJson.data(), sourceJson.size());
        if (sourceDoc.HasParseError() || !sourceDoc.IsObject()) {
            reject(r, "PACKAGE_RELEASE_SOURCE_MISMATCH",
                   "resources/project.json is not a valid JSON object", "resources/project.json");
            return r;
        }
        const auto* sourceMetadata = memberObject(sourceDoc, "metadata");
        const auto* sourceRevision = memberObject(sourceDoc, "revision");
        const auto sourceId = sourceMetadata ? memberString(*sourceMetadata, "id") : std::nullopt;
        const auto sourceRevisionId = sourceRevision ? memberString(*sourceRevision, "revisionId") : std::nullopt;
        const auto sourceSequence = sourceRevision ? readRevisionSequence(*sourceRevision, "sequence") : std::nullopt;
        if (!sourceId || !sourceRevisionId || !sourceSequence || *sourceSequence == 0
            || *sourceId != *bpid || *sourceRevisionId != *brid || *sourceSequence != *bseq) {
            reject(r, "PACKAGE_RELEASE_SOURCE_MISMATCH",
                   "signed source facts do not match resources/project.json", "resources/project.json");
            return r;
        }
        const std::string actualSourceDigest = canonicalSourceDigest(sourceJson);
        if (actualSourceDigest.empty() || actualSourceDigest != *bsrc) {
            reject(r, "PACKAGE_RELEASE_SOURCE_MISMATCH",
                   "resources/project.json does not match the signed sourceDigest", "resources/project.json");
            return r;
        }

        // /1 has no canonical non-empty reference resolver. Do not accept a
        // package claiming a dependency closure not supported by its signed source.
        if (sourceDoc.HasMember("references")) {
            const auto& refs = sourceDoc["references"];
            if (!refs.IsArray() || !refs.Empty()) {
                reject(r, "PACKAGE_RELEASE_DEPENDENCY_MISMATCH",
                       "non-empty or malformed source references are not supported by /1",
                       "resources/project.json");
                return r;
            }
        }
        if (!signedDependencies.empty()) {
            reject(r, "PACKAGE_RELEASE_DEPENDENCY_MISMATCH",
                   "non-empty baseline dependencies are not supported by the signed /1 source",
                   "resources/release-baseline.json");
            return r;
        }

        if (!buildFormalRuntimeProjection(sourceDoc, *bpid, *bseq, *brid, *bid, "", projection)) {
            reject(r, "PACKAGE_RUNTIME_PROJECTION_INVALID",
                   projection.errorMessage, "resources/project.json");
            return r;
        }

        auto expectedRequirements = projection.environmentRequirements;
        auto actualRequirements = environmentRequirements;
        const auto sortEnv = [](auto& values) {
            std::sort(values.begin(), values.end(), [](const auto& a, const auto& b) {
                return std::tie(a.requirementKey, a.kind, a.contract)
                     < std::tie(b.requirementKey, b.kind, b.contract);
            });
        };
        sortEnv(expectedRequirements);
        sortEnv(actualRequirements);
        if (expectedRequirements != actualRequirements) {
            reject(r, "PACKAGE_RUNTIME_PROJECTION_MISMATCH",
                   "manifest environment requirements differ from the signed source projection",
                   "manifest.json");
            return r;
        }

        if (!identities.contains("resources/tag-catalog.json")
            || !safeContainedRegularFile(packageRoot, "resources/tag-catalog.json")) {
            reject(r, "PACKAGE_RUNTIME_PROJECTION_MISMATCH",
                   "tag catalog resource is missing or not integrity-covered",
                   "resources/tag-catalog.json");
            return r;
        }
        std::string catalogJson;
        try { catalogJson = readBounded(packageRoot / "resources" / "tag-catalog.json", kMaxResourceBytes); }
        catch (const std::exception& ex) {
            reject(r, "PACKAGE_RUNTIME_PROJECTION_MISMATCH", ex.what(), "resources/tag-catalog.json");
            return r;
        }
        rapidjson::Document catalogDoc;
        catalogDoc.Parse<rapidjson::kParseValidateEncodingFlag>(catalogJson.data(), catalogJson.size());
        if (catalogDoc.HasParseError()
            || canonicalFormalJson(catalogDoc) != canonicalFormalJson(projection.tagCatalog)) {
            reject(r, "PACKAGE_RUNTIME_PROJECTION_MISMATCH",
                   "tag catalog differs from the signed source projection",
                   "resources/tag-catalog.json");
            return r;
        }
    }

    if (*runtimeProduct!=m_target.product||*runtimeContract!=m_target.runtimeContract) { reject(r,"RUNTIME_CONTRACT_UNSUPPORTED","package targets an unsupported Runtime product/contract","manifest.json"); return r; }
    for (const auto& required : requiredDependencies) {
        bool idFound=false, versionFound=false, digestFound=false; std::set<std::string> installedDigests;
        for (const auto& installed : m_target.installedDependencies) {
            if (installed.id!=required.id) continue; idFound=true;
            if (installed.version!=required.version) continue; versionFound=true;
            installedDigests.insert(installed.sha256); if (installed.sha256==required.sha256) digestFound=true;
        }
        if (!idFound) { reject(r,"PACKAGE_DEPENDENCY_MISSING","required runtime dependency is not installed",required.id); return r; }
        if (!versionFound) { reject(r,"PACKAGE_DEPENDENCY_VERSION_MISMATCH","installed dependency version does not match package",required.id); return r; }
        if (!digestFound||installedDigests.size()!=1) { reject(r,"PACKAGE_DEPENDENCY_DIGEST_MISMATCH","installed dependency digest is mismatched or ambiguous",required.id); return r; }
    }
    for (const auto& required : requiredAdapters) {
        const auto it=std::find_if(m_target.supportedAdapters.begin(),m_target.supportedAdapters.end(),[&](const auto& x){return x.capability==required.capability&&x.version==required.version;});
        if (it==m_target.supportedAdapters.end()) { reject(r,"RUNTIME_CONTRACT_UNSUPPORTED","required Adapter capability/version is unavailable",required.capability); return r; }
    }

    std::string snapshotJson;
    try { snapshotJson=readBounded(packageRoot/"runtime-snapshot.json",kMaxSnapshotBytes); }
    catch(const std::exception& ex) { reject(r,"RUNTIME_SNAPSHOT_INVALID",ex.what(),"runtime-snapshot.json"); return r; }
    rapidjson::Document snapshotDoc; snapshotDoc.Parse<rapidjson::kParseValidateEncodingFlag>(snapshotJson.data(),snapshotJson.size());
    if (snapshotDoc.HasParseError()||!memberCount(snapshotDoc,8)) { reject(r,"RUNTIME_SNAPSHOT_INVALID","snapshot JSON does not match v1 root shape","runtime-snapshot.json"); return r; }
    const auto snapshotContract=memberString(snapshotDoc,"contract"), snapshotId=memberString(snapshotDoc,"snapshotId"), runtimeMarker=memberString(snapshotDoc,"runtimeMarker");
    const auto* snapshotSource=memberObject(snapshotDoc,"source"), *objects=memberArray(snapshotDoc,"objects"), *bindings=memberArray(snapshotDoc,"bindings"), *dataConnections=memberArray(snapshotDoc,"dataConnections"), *snapshotEnv=memberArray(snapshotDoc,"environmentRequirements");
    if (!snapshotContract||*snapshotContract!="huayan.runtime-snapshot/1"||!snapshotId||snapshotId->empty()||!snapshotSource||!memberCount(*snapshotSource,3)||!runtimeMarker||runtimeMarker->empty()||!objects||!bindings||!dataConnections||!snapshotEnv) {
        reject(r,"RUNTIME_SNAPSHOT_INVALID","snapshot contract or required members are invalid","runtime-snapshot.json"); return r;
    }
    if (*snapshotId!=snapshot.snapshotId) { reject(r,"RUNTIME_SNAPSHOT_REFERENCE_UNRESOLVED","snapshot identity does not match manifest descriptor","runtime-snapshot.json"); return r; }
    const auto snapshotProjectId=memberString(*snapshotSource,"projectId"), snapshotBaseline=memberString(*snapshotSource,"releaseBaselineId"); const auto snapshotRevision=readRevisionSequence(*snapshotSource,"projectRevision");
    if (!snapshotProjectId||*snapshotProjectId!=*projectId||!snapshotRevision||*snapshotRevision==0||*snapshotRevision!=*projectRevision||!snapshotBaseline||*snapshotBaseline!=*releaseBaselineId) {
        reject(r,"RUNTIME_SNAPSHOT_REFERENCE_UNRESOLVED","snapshot source identity does not match manifest","runtime-snapshot.json"); return r;
    }
    std::vector<RuntimeEnvironmentRequirement> snapshotRequirements;
    if (!parseEnvironment(*snapshotEnv,snapshotRequirements,r,"runtime-snapshot.json")) {
        if (!r.diagnostics.empty() && r.diagnostics.back().code=="PACKAGE_MANIFEST_INVALID") r.diagnostics.back().code="RUNTIME_SNAPSHOT_INVALID";
        return r;
    }
    auto sortRequirements=[](auto& values){
        std::sort(values.begin(),values.end(),[](const auto& a,const auto& b){return std::tie(a.requirementKey,a.kind,a.contract)<std::tie(b.requirementKey,b.kind,b.contract);});
    };
    sortRequirements(snapshotRequirements); sortRequirements(environmentRequirements);
    if (snapshotRequirements!=environmentRequirements) { reject(r,"RUNTIME_SNAPSHOT_REFERENCE_UNRESOLVED","snapshot environment requirements differ from manifest","runtime-snapshot.json"); return r; }

    const auto* expectedSource = memberObject(projection.snapshot, "source");
    const auto* expectedObjects = memberArray(projection.snapshot, "objects");
    const auto* expectedBindings = memberArray(projection.snapshot, "bindings");
    const auto* expectedConnections = memberArray(projection.snapshot, "dataConnections");
    const auto* expectedEnv = memberArray(projection.snapshot, "environmentRequirements");
    const auto expectedContract = memberString(projection.snapshot, "contract");
    const auto expectedSnapshotId = memberString(projection.snapshot, "snapshotId");
    if (!expectedSource || !expectedObjects || !expectedBindings || !expectedConnections
        || !expectedEnv || !expectedContract || !expectedSnapshotId
        || *snapshotContract != *expectedContract || *snapshotId != *expectedSnapshotId
        || canonicalFormalJson(*snapshotSource) != canonicalFormalJson(*expectedSource)
        || canonicalFormalJson(*objects) != canonicalFormalJson(*expectedObjects)
        || canonicalFormalJson(*bindings) != canonicalFormalJson(*expectedBindings)
        || canonicalFormalJson(*dataConnections) != canonicalFormalJson(*expectedConnections)
        || canonicalFormalJson(*snapshotEnv) != canonicalFormalJson(*expectedEnv)) {
        reject(r, "PACKAGE_RUNTIME_PROJECTION_MISMATCH",
               "runtime snapshot differs from the signed source projection",
               "runtime-snapshot.json");
        return r;
    }

    AdmittedRuntimePackage admitted;
    admitted.packageRoot=packageRoot; admitted.packageId=*packageId; admitted.packageVersion=*packageVersion; admitted.snapshotId=snapshot.snapshotId;
    admitted.packageDigest=actualPackageDigest; admitted.manifestJson=std::move(manifest); admitted.runtimeSnapshotJson=std::move(snapshotJson);
    for (const auto& e : entries) admitted.entryDigests.emplace(e.path,e.digest);
    admitted.resolvedDependencies=std::move(requiredDependencies); admitted.resolvedAdapters=std::move(requiredAdapters); admitted.environmentRequirements=std::move(environmentRequirements);
    r.admitted=true; r.package=std::move(admitted); return r;
}

} // namespace huayan::infrastructure::runtime

#include "hyphysicalpreflight.h"
#include "hyrootedphysicalreader.h"

#include <huayan/foundation/schema/SchemaValidator.h>
#include <openssl/evp.h>
#include <rapidjson/document.h>
#include <rapidjson/memorystream.h>
#include <rapidjson/reader.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

#include <algorithm>
#include <array>
#include <charconv>
#include <deque>
#include <functional>
#include <iterator>
#include <set>
#include <tuple>
#include <utility>
#ifdef __linux__
#include <fcntl.h>
#include <unistd.h>
#endif

namespace huayan::service::engineeringasset {
namespace {
using E = PhysicalPreflightError;
using V = rapidjson::Value;
using Allocator = rapidjson::Document::AllocatorType;
constexpr std::array<std::string_view, 3> kSchemaDigests{
    "5ee68a09d37b8e21b16c85e7326afa85ff893428ea780958ce13a2afdffdf420",
    "19a2f4cb48a1f92c8eecd48dbd67de7fbe76fc9c7586b8ba74e8290cc1f0e0ee",
    "6eab6176f6210eb5691f7cbf9fb2baa09b34d4f9a5ab33c72b911701b64ad20f"};
constexpr std::string_view kApacheLicense = "608f5cb5657266ffb332102d533cd28988b94dc12a342e91438a3705997d17d8";
constexpr auto kMaxDefinition = 1024u * 1024u;
constexpr auto kMaxString = 64u * 1024u;

bool hex(std::string_view value, std::size_t length) {
    return value.size() == length && std::all_of(value.begin(), value.end(), [](char c) {
        return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
    });
}
std::optional<std::string> sha(std::string_view bytes) {
    std::array<unsigned char, EVP_MAX_MD_SIZE> digest{};
    unsigned int n{};
    if (EVP_Digest(bytes.data(), bytes.size(), digest.data(), &n, EVP_sha256(), nullptr) != 1 || n != 32)
        return std::nullopt;
    std::string result;
    constexpr char digits[] = "0123456789abcdef";
    for (unsigned i = 0; i < n; ++i) { result += digits[digest[i] >> 4]; result += digits[digest[i] & 15]; }
    return result;
}
bool hashMatches(std::string_view bytes, std::string_view digest) {
    auto actual = sha(bytes); return actual && *actual == digest;
}
void appendNumber(std::string& out, std::uint64_t n) {
    for (int shift = 56; shift >= 0; shift -= 8) out.push_back(static_cast<char>((n >> shift) & 0xff));
}
void appendField(std::string& out, std::string_view data) {
    appendNumber(out, data.size()); out.append(data);
}
bool assetId(std::string_view s) {
    const auto alnum = [](char c) { return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'); };
    return !s.empty() && s.size() <= 128 && alnum(s.front()) &&
        std::all_of(s.begin(), s.end(), [&](char c) { return alnum(c) || c == '.' || c == '_' || c == '-'; });
}
bool assetVersion(std::string_view s) {
    for (int i = 0; i < 3; ++i) {
        auto pos = s.find('.');
        if ((i < 2 && pos == s.npos) || (i == 2 && pos != s.npos)) return false;
        auto segment = s.substr(0, pos);
        if (segment.empty() || (segment.size() > 1 && segment.front() == '0') ||
            !std::all_of(segment.begin(), segment.end(), [](char c) { return c >= '0' && c <= '9'; })) return false;
        std::uint32_t n{};
        auto converted = std::from_chars(segment.data(), segment.data() + segment.size(), n);
        if (converted.ec != std::errc{} || converted.ptr != segment.data() + segment.size() || n > 2147483647u) return false;
        if (i < 2) s.remove_prefix(pos + 1);
    }
    return true;
}
bool qrcUri(std::string_view s) {
    if (!s.starts_with("qrc:/") || s.size() > 512) return false;
    s.remove_prefix(5);
    while (!s.empty()) {
        auto pos = s.find('/'); auto piece = s.substr(0, pos);
        if (piece.empty() || piece == "." || piece == ".." ||
            !std::all_of(piece.begin(), piece.end(), [](char c) {
                return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                    (c >= '0' && c <= '9') || c == '_' || c == '-' || c == '.';
            })) return false;
        if (pos == s.npos) return true;
        s.remove_prefix(pos + 1);
    }
    return false;
}
std::string_view str(const V& v) { return {v.GetString(), v.GetStringLength()}; }

// Prevalidate UTF-8, duplicate decoded keys, nesting and individual string size
// before the DOM consumes the exact frozen bytes. Definition numbers retain
// their domain meaning; B1's unsigned lexical rules are manifest-specific.
struct StrictScan : rapidjson::BaseReaderHandler<rapidjson::UTF8<>, StrictScan> {
    std::vector<std::set<std::string>> objects;
    bool begin() { if (objects.size() >= 64) return false; objects.emplace_back(); return true; }
    bool StartObject() { return begin(); }
    bool StartArray() { return begin(); }
    bool EndObject(rapidjson::SizeType) { objects.pop_back(); return true; }
    bool EndArray(rapidjson::SizeType) { objects.pop_back(); return true; }
    bool String(const char*, rapidjson::SizeType n, bool) { return n <= kMaxString; }
    bool Key(const char* p, rapidjson::SizeType n, bool) {
        return n <= kMaxString && !objects.empty() && objects.back().emplace(p, n).second;
    }
};
bool strictDocument(std::string_view bytes, rapidjson::Document& out) {
    if (bytes.empty() || bytes.size() > kMaxDefinition || bytes.starts_with("\xef\xbb\xbf") ||
        bytes.find('\0') != bytes.npos) return false;
    rapidjson::MemoryStream raw(bytes.data(), bytes.size());
    rapidjson::Reader reader; StrictScan scan;
    if (!reader.Parse<rapidjson::kParseValidateEncodingFlag>(raw, scan)) return false;
    out.Parse<rapidjson::kParseValidateEncodingFlag | rapidjson::kParseFullPrecisionFlag>(bytes.data(), bytes.size());
    return !out.HasParseError() && out.IsObject();
}

// A1.3 pins these exact three 2020-12 schemas. The existing production validator
// implements draft-04 local references and does not validate original $defs
// correctly. Translate only this known intersection, failing on ANY unfamiliar
// assertion or reference. The verified original schema bytes/digests do not
// change. No remote ref or package-provided schema is ever consulted.
bool translateSchema(V& node, Allocator& alloc, const std::set<std::string>& defs, bool root, unsigned depth) {
    if (!node.IsObject() || depth > 64) return false;
    for (auto it = node.MemberBegin(); it != node.MemberEnd(); ++it) {
        const std::string name(str(it->name)); auto& value = it->value;
        if (name == "$schema") {
            if (!root || !value.IsString() || str(value) != "https://json-schema.org/draft/2020-12/schema") return false;
            value.SetString("http://json-schema.org/draft-04/schema#", alloc);
        } else if (name == "$id") {
            if (!root || !value.IsString()) return false;
            it->name.SetString("id", alloc);
        } else if (name == "title" || name == "description") {
            if (!value.IsString()) return false;
        } else if (name == "$defs" || name == "properties") {
            if (!value.IsObject() || (name == "$defs" && !root)) return false;
            for (auto child = value.MemberBegin(); child != value.MemberEnd(); ++child)
                if (!translateSchema(child->value, alloc, defs, false, depth + 1)) return false;
            if (name == "$defs") it->name.SetString("definitions", alloc);
        } else if (name == "$ref") {
            if (!value.IsString() || node.MemberCount() != 1) return false;
            const auto ref = str(value);
            if (!ref.starts_with("#/$defs/") || !defs.contains(std::string(ref.substr(8)))) return false;
            const auto local = "#/definitions/" + std::string(ref.substr(8));
            value.SetString(local.data(), static_cast<rapidjson::SizeType>(local.size()), alloc);
        } else if (name == "type") {
            if (!value.IsString()) return false;
            auto type = str(value);
            if (type != "object" && type != "array" && type != "string" && type != "integer" &&
                type != "number" && type != "boolean" && type != "null") return false;
        } else if (name == "required" || name == "enum") {
            if (!value.IsArray()) return false;
            for (const auto& entry : value.GetArray()) if (!entry.IsString()) return false;
        } else if (name == "additionalProperties" || name == "uniqueItems") {
            if (!value.IsBool()) return false;
        } else if (name == "minLength" || name == "minItems") {
            if (!value.IsUint()) return false;
        } else if (name == "minimum") {
            if (!value.IsNumber()) return false;
        } else if (name == "items") {
            if (!translateSchema(value, alloc, defs, false, depth + 1)) return false;
        } else return false;
    }
    return true;
}

using SchemaValidator = huayan::foundation::schema::SchemaValidator;
class ProfileValidator {
public:
    explicit ProfileValidator(const TrustedDefinitionProfile& profile) : profile_(profile) {
        for (std::size_t i = 0; i < profile.schemaBytes.size(); ++i) {
            const auto& bytes = profile.schemaBytes[i];
            if (bytes.size() > 64u * 1024u || !hashMatches(bytes, kSchemaDigests[i])) return;
            rapidjson::Document schema;
            if (!strictDocument(bytes, schema) || !schema.HasMember("$schema")) return;
            std::set<std::string> defs;
            if (schema.HasMember("$defs")) {
                if (!schema["$defs"].IsObject()) return;
                for (auto it = schema["$defs"].MemberBegin(); it != schema["$defs"].MemberEnd(); ++it)
                    defs.emplace(str(it->name));
            }
            if (!translateSchema(schema, schema.GetAllocator(), defs, true, 1)) return;
            rapidjson::StringBuffer buffer; rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
            if (!schema.Accept(writer)) return;
            schemas_[i] = std::make_unique<SchemaValidator>();
            if (!schemas_[i]->loadFromString({buffer.GetString(), buffer.GetSize()})) return;
        }
        valid_ = true;
    }
    bool valid() const noexcept { return valid_; }
    PhysicalDefinitionValidation validate(const PhysicalResource& resource, std::string_view bytes) {
        if (!valid_) return {E::SourceUnverified, {}};
        const int kind = resource.kind == "component" ? 0 : resource.kind == "kit" ? 1 : resource.kind == "template" ? 2 : -1;
        if (kind < 0 || resource.usageType != "definition") return {E::SourceUnverified, {}};
        if (bytes.size() > kMaxDefinition) return {E::ResourceLimit, {}};
        if (!isPhysicalResourcePath(resource.path) || !resource.path.ends_with(".json")) return {E::PathUnsafe, {}};
        rapidjson::Document d;
        if (!strictDocument(bytes, d) || !schemas_[kind]->validate(d)) return {E::SchemaInvalid, {}};
        if (!d.HasMember("id") || !d["id"].IsString() || !d.HasMember("version") || !d["version"].IsString()) return {E::SchemaInvalid, {}};
        if (str(d["id"]) != resource.id || str(d["version"]) != resource.version) return {E::ContentMismatch, {}};
        PhysicalDefinitionValidation result{E::None, {}};
        if (kind == 0) {
            for (auto field : {"designerEntryUri", "runtimeEntryUri"}) {
                if (!d.HasMember(field)) continue;
                if (!d[field].IsString()) return {E::SchemaInvalid, {}};
                const auto uri = str(d[field]); const auto reg = profile_.qrcResourceDigests.find(std::string(uri));
                if (!qrcUri(uri) || reg == profile_.qrcResourceDigests.end() || !hex(reg->second, 64)) return {E::SourceUnverified, {}};
            }
        } else if (kind == 1) {
            if (!appendReferences(d["components"], "component", result.references)) return {E::SchemaInvalid, {}};
        } else {
            if (!appendReferences(d["requiredKits"], "kit", result.references)) return {E::SchemaInvalid, {}};
            for (const auto& page : d["pages"].GetArray()) {
                if (page.HasMember("starterItems") && !appendReferences(page["starterItems"], "component", result.references))
                    return {E::SchemaInvalid, {}};
            }
        }
        return result;
    }
private:
    static bool appendReferences(const V& entries, std::string_view kind, std::vector<PhysicalDefinitionReference>& refs) {
        if (!entries.IsArray() || entries.Size() > 4096 || refs.size() > 4096 - entries.Size()) return false;
        std::set<std::pair<std::string, std::string>> seen;
        for (const auto& ref : entries.GetArray()) {
            if (!ref.IsObject() || ref.MemberCount() != 2 || !ref.HasMember("id") || !ref.HasMember("version") ||
                !ref["id"].IsString() || !ref["version"].IsString()) return false;
            std::string id(str(ref["id"])), version(str(ref["version"]));
            if (!assetId(id) || !assetVersion(version) || !seen.emplace(id, version).second) return false;
            refs.push_back({std::string(kind), std::move(id), std::move(version)});
        }
        return true;
    }
    const TrustedDefinitionProfile& profile_;
    std::array<std::unique_ptr<SchemaValidator>, 3> schemas_;
    bool valid_{};
};

PhysicalPreflightResult fail(E error) {
    if (error == E::None) error = E::IoFailure;
    return {error == E::SourceUnverified || error == E::FormatUnsupported ? PhysicalPreflightStatus::NotVerified : PhysicalPreflightStatus::Rejected,
            error, {}};
}
E mapAuthority(AuthorityError err) {
    switch (err) {
        case AuthorityError::None: return E::None;
        case AuthorityError::SourceUnverified: return E::SourceUnverified;
        case AuthorityError::AccessDenied: return E::AccessDenied;
        case AuthorityError::GrantExpired: return E::GrantExpired;
        case AuthorityError::AuthorityRevoked: return E::AuthorityRevoked;
        case AuthorityError::ContentMismatch: return E::ContentMismatch;
        case AuthorityError::IoFailure: return E::IoFailure;
    }
    return E::SourceUnverified;
}
E mapManifest(PhysicalManifestError err) {
    switch (err) {
        case PhysicalManifestError::None: return E::None;
        case PhysicalManifestError::FormatUnsupported: return E::FormatUnsupported;
        case PhysicalManifestError::SchemaInvalid: return E::SchemaInvalid;
        case PhysicalManifestError::ResourceLimit: return E::ResourceLimit;
        case PhysicalManifestError::PathUnsafe: return E::PathUnsafe;
        case PhysicalManifestError::DuplicateIdentity: return E::DuplicateIdentity;
        case PhysicalManifestError::ContentMismatch: return E::ContentMismatch;
        case PhysicalManifestError::IoFailure: return E::IoFailure;
    }
    return E::SourceUnverified;
}
E mapRead(RootedReadError err) {
    switch (err) {
        case RootedReadError::None: return E::None;
        case RootedReadError::SourceUnverified: return E::SourceUnverified;
        case RootedReadError::AccessDenied: return E::AccessDenied;
        case RootedReadError::PathUnsafe: return E::PathUnsafe;
        case RootedReadError::ResourceMissing: return E::ResourceMissing;
        case RootedReadError::ResourceExtra: return E::ResourceExtra;
        case RootedReadError::ResourceLimit: return E::ResourceLimit;
        case RootedReadError::ContentMismatch: return E::ContentMismatch;
        case RootedReadError::SnapshotChanged: return E::SnapshotChanged;
        case RootedReadError::IoFailure: return E::IoFailure;
        case RootedReadError::DeadlineExceeded: return E::DeadlineExceeded;
    }
    return E::SourceUnverified;
}

struct PackageKey {
    std::string kind, sourceId, id, version, digest;
    auto tie() const { return std::tie(kind, sourceId, id, version, digest); }
    bool operator<(const PackageKey& rhs) const { return tie() < rhs.tie(); }
    bool operator==(const PackageKey& rhs) const { return tie() == rhs.tie(); }
};
PackageKey packageKey(const ReadGrant& g) { return {g.sourceKind, g.sourceId, g.packageId, g.packageVersion, g.packageDigest}; }
PackageKey packageKey(const PhysicalDependency& d) { return {d.sourceKind, d.sourceId, d.packageId, d.packageVersion, d.packageDigest}; }
struct PackageNode {
    VerifiedDevGrant authority;
    std::unique_ptr<RootedPhysicalReader> reader;
    FrozenPhysicalPackage package;
    std::vector<PhysicalDefinitionReference> references;
    std::vector<std::size_t> dependencies;
    bool complete{};
};
struct AssetIdentity { std::size_t node{}; std::string kind, version; };

class PreflightTransaction {
public:
    PreflightTransaction(const DevTrustPolicyProvider& policy, const TrustedDefinitionProfile& profile,
                         const DevPhysicalPreflightContext::Roots& roots, VerifiedDevGrant grant,
                         std::string profileDigest, PhysicalReadBudget& budget)
        : policy_(policy), profile_(profile), roots_(roots), policySnapshot_(grant.policy),
          subject_(grant.grant.subjectId), profileDigest_(std::move(profileDigest)), schemas_(profile), budget_(budget) {}

    PhysicalPreflightResult run(VerifiedDevGrant root) {
        if (!schemas_.valid()) return fail(E::SourceUnverified);
        auto rootIndex = visit(std::move(root), 1);
        if (!rootIndex) return fail(error_);
        std::vector<PhysicalClosureNodeView> graph;
        graph.reserve(nodes_.size());
        for (const auto& node : nodes_) graph.push_back({&node.package.manifest, node.references});
        if (const auto result = validatePhysicalClosureGraph(graph, nodes_[*rootIndex].package.manifest.packageId); result != E::None)
            return fail(result);

        // Freeze first; allocation and object moves cannot occur after final
        // authority expiry checks. The bytes are never re-opened by consumers.
        DevPhysicalSnapshot snapshot;
        snapshot.rootPackageId = nodes_[*rootIndex].package.manifest.packageId;
        snapshot.packages.reserve(nodes_.size());
        for (auto& node : nodes_) snapshot.packages.push_back(std::move(node.package));
        auto frozen = std::make_shared<const DevPhysicalSnapshot>(std::move(snapshot));
        // Recheck every package's complete held tree and current OS access,
        // then real policy, signature, subject, revocation and grant expiry.
        for (auto& node : nodes_) {
            if (auto error = mapRead(node.reader->recheck(budget_)); error != E::None) return fail(error);
        }
        for (const auto& node : nodes_) {
            const auto& rootId = node.authority.grant.rootId;
            const auto registration = roots_.find(rootId);
            const auto expected = node.authority.policy->rootRegistrationDigests.find(rootId);
            if (registration == roots_.end() || !registration->second ||
                expected == node.authority.policy->rootRegistrationDigests.end()) return fail(E::SourceUnverified);
            const auto& root = *registration->second;
            const auto actual = physicalRootRegistrationDigest(root.parentFd(), root.name(), root.pinnedRootFd());
            if (!actual || *actual != expected->second) return fail(E::SourceUnverified);
            if (auto error = mapAuthority(recheckDevGrant(policy_, node.authority)); error != E::None) return fail(error);
        }
        // One observable policy cut at transaction completion. No claim is
        // made about a later revocation or instant change-and-restore history.
        const auto actual = currentDevSubject();
        if (!actual || nodes_.empty() || *actual != nodes_.front().authority.subject) return fail(E::AccessDenied);
        const auto finalPolicy = policy_.current();
        if (!finalPolicy || !policySnapshot_ || *finalPolicy != *policySnapshot_) return fail(E::AuthorityRevoked);
        const auto steady = std::chrono::steady_clock::now();
        const auto wall = std::chrono::system_clock::now();
        const auto utc = std::chrono::floor<std::chrono::seconds>(wall.time_since_epoch()).count();
        for (const auto& node : nodes_) {
            if (steady < node.authority.startedSteady || steady >= node.authority.expiresSteady ||
                wall < node.authority.startedWall || utc < 0 || static_cast<std::uint64_t>(utc) >= node.authority.grant.expiresAtUtcSeconds)
                return fail(E::GrantExpired);
        }
        if (budget_.expired()) return fail(E::DeadlineExceeded);
        return {PhysicalPreflightStatus::QualifiedDev, E::None, std::move(frozen)};
    }
private:
    std::optional<std::size_t> bad(E error) { error_ = error == E::None ? E::IoFailure : error; return std::nullopt; }
    std::optional<std::size_t> visit(VerifiedDevGrant grant, unsigned depth) {
        if (budget_.expired()) return bad(E::DeadlineExceeded);
        if (depth > 8) return bad(E::ResourceLimit);
        if (!grant.policy || !policySnapshot_ || *grant.policy != *policySnapshot_ ||
            grant.policy->definitionProfileDigest != profileDigest_ || grant.grant.subjectId != subject_)
            return bad(E::AuthorityRevoked);
        auto key = packageKey(grant.grant);
        if (const auto it = packages_.find(key); it != packages_.end()) {
            if (!nodes_[it->second].complete) return bad(E::DependencyCycle);
            return it->second;
        }
        if (const auto it = packageIdentity_.find(key.id); it != packageIdentity_.end() && !(it->second == key)) return bad(E::DependencyConflict);
        if (nodes_.size() >= 16) return bad(E::ResourceLimit);
        auto found = roots_.find(grant.grant.rootId);
        if (found == roots_.end() || !found->second || found->second->sourceId() != grant.grant.sourceId) return bad(E::AccessDenied);
        const auto registered = grant.policy->rootRegistrationDigests.find(grant.grant.rootId);
        const auto actualRegistration = physicalRootRegistrationDigest(found->second->parentFd(), found->second->name(), found->second->pinnedRootFd());
        if (registered == grant.policy->rootRegistrationDigests.end() || !actualRegistration ||
            registered->second != *actualRegistration) return bad(E::SourceUnverified);
        auto [reader, readErr] = RootedPhysicalReader::open(found->second->parentFd(), found->second->name(), found->second->pinnedRootFd(), budget_);
        if (!reader || readErr != RootedReadError::None) return bad(mapRead(readErr));
        auto raw = reader->readManifest(budget_);
        if (raw.error != RootedReadError::None) return bad(mapRead(raw.error));
        auto parsed = parsePhysicalManifest(raw.bytes);
        if (parsed.error != PhysicalManifestError::None || !parsed.manifest) return bad(mapManifest(parsed.error));
        if (const auto error = mapAuthority(verifyDevManifest(grant, *parsed.manifest)); error != E::None) return bad(error);
        const auto& m = *parsed.manifest;
        if (m.componentSchema != kSchemaDigests[0] || m.kitSchema != kSchemaDigests[1] || m.templateSchema != kSchemaDigests[2]) return bad(E::SourceUnverified);
        if (!profile_.licenseContents.contains(m.licenseId)) return bad(E::LicenseDenied);
        if (!budget_.reserveEdges(m.dependencies.size())) return bad(E::ResourceLimit);
        if (const auto read = reader->verifyTree(m, budget_); read != RootedReadError::None) return bad(mapRead(read));
        auto index = nodes_.size();
        packages_.emplace(key, index); packageIdentity_.emplace(key.id, key);
        // deque preserves node references during recursive dependency visits.
        nodes_.push_back({std::move(grant), std::move(reader), {std::move(*parsed.manifest), std::move(raw.bytes), {}}, {}, {}, false});
        auto& node = nodes_.back();
        node.package.resources.reserve(node.package.manifest.resources.size());
        for (const auto& resource : node.package.manifest.resources) {
            if (!seenResources_.insert(resource.id).second) return bad(E::DuplicateIdentity);
            auto bytes = node.reader->readResource(resource, budget_);
            if (bytes.error != RootedReadError::None) return bad(mapRead(bytes.error));
            auto result = schemas_.validate(resource, bytes.bytes);
            if (result.error != E::None) return bad(result.error);
            if (!budget_.reserveEdges(result.references.size())) return bad(E::ResourceLimit);
            node.references.insert(node.references.end(), std::make_move_iterator(result.references.begin()), std::make_move_iterator(result.references.end()));
            node.package.resources.push_back({resource, std::move(bytes.bytes)});
        }
        for (const auto& dependency : node.package.manifest.dependencies) {
            const auto expected = packageKey(dependency);
            std::string grantId;
            for (const auto& [id, candidate] : policySnapshot_->grants) {
                if (candidate.subjectId != subject_ || !(packageKey(candidate) == expected)) continue;
                if (!grantId.empty()) return bad(E::DependencyConflict);
                grantId = id;
            }
            if (grantId.empty()) {
                const bool versionOrDigestConflict = std::any_of(policySnapshot_->grants.begin(), policySnapshot_->grants.end(), [&](const auto& registered) {
                    const auto& g = registered.second;
                    return g.subjectId == subject_ && g.packageId == expected.id;
                });
                return bad(versionOrDigestConflict ? E::DependencyConflict : E::DependencyMissing);
            }
            auto verified = verifyDevGrant(policy_, grantId);
            if (verified.error != AuthorityError::None || !verified.grant) return bad(mapAuthority(verified.error));
            auto depIndex = visit(std::move(*verified.grant), depth + 1);
            if (!depIndex) return std::nullopt;
            node.dependencies.push_back(*depIndex);
        }
        node.complete = true;
        return index;
    }
    const DevTrustPolicyProvider& policy_;
    const TrustedDefinitionProfile& profile_;
    const DevPhysicalPreflightContext::Roots& roots_;
    std::shared_ptr<const DevTrustConfig> policySnapshot_;
    std::string subject_, profileDigest_;
    ProfileValidator schemas_;
    PhysicalReadBudget& budget_;
    std::deque<PackageNode> nodes_;
    std::map<PackageKey, std::size_t> packages_;
    std::map<std::string, PackageKey> packageIdentity_;
    std::set<std::string> seenResources_;
    E error_{E::SourceUnverified};
};
} // namespace

PhysicalPreflightError validatePhysicalClosureGraph(std::span<const PhysicalClosureNodeView> graph,
        std::string_view rootPackageId) noexcept {
    try {
        if (graph.empty() || graph.size() > 16) return E::ResourceLimit;
        std::map<PackageKey, std::size_t> packages;
        std::map<std::string, std::size_t> packageIds;
        std::map<std::string, AssetIdentity> resourceIds;
        std::vector<std::vector<std::size_t>> edges(graph.size());
        std::size_t resources = 0, edgeCount = 0;
        for (std::size_t i = 0; i < graph.size(); ++i) {
            const auto& node = graph[i];
            if (!node.manifest) return E::DependencyMissing;
            const auto& m = *node.manifest;
            PackageKey key{m.sourceKind, m.sourceId, m.packageId, m.packageVersion, m.packageDigest};
            if (!packages.emplace(key, i).second || !packageIds.emplace(m.packageId, i).second) return E::DependencyConflict;
            if (m.resources.empty() || m.resources.size() > 512 || m.resources.size() > 1024 - resources ||
                m.dependencies.size() > 16 || m.dependencies.size() > 4096 - edgeCount) return E::ResourceLimit;
            resources += m.resources.size(); edgeCount += m.dependencies.size();
            if (node.references.size() > 4096 - edgeCount) return E::ResourceLimit;
            edgeCount += node.references.size();
            for (const auto& r : m.resources) {
                if (!resourceIds.emplace(r.id, AssetIdentity{i, r.kind, r.version}).second) return E::DuplicateIdentity;
            }
        }
        const auto root = packageIds.find(std::string(rootPackageId));
        if (root == packageIds.end()) return E::DependencyMissing;
        for (std::size_t i = 0; i < graph.size(); ++i) {
            for (const auto& dep : graph[i].manifest->dependencies) {
                const auto found = packages.find(packageKey(dep));
                if (found == packages.end()) return packageIds.contains(dep.packageId) ? E::DependencyConflict : E::DependencyMissing;
                edges[i].push_back(found->second);
            }
        }
        // Longest path in the actual DAG, not just first DFS visit. A shallow
        // shared suffix may be reachable from a later deeper branch.
        std::vector<unsigned> state(graph.size()), longest(graph.size());
        E error = E::None;
        std::function<unsigned(std::size_t)> depth = [&](std::size_t i) -> unsigned {
            if (state[i] == 1) { error = E::DependencyCycle; return 0; }
            if (state[i] == 2) return longest[i];
            state[i] = 1; unsigned n = 1;
            for (auto dep : edges[i]) {
                const auto d = depth(dep);
                if (error != E::None) return 0;
                n = std::max(n, 1 + d);
            }
            longest[i] = n; state[i] = 2; return n;
        };
        const auto longestRoot = depth(root->second);
        if (error != E::None) return error;
        if (longestRoot > 8) return E::ResourceLimit;
        if (std::any_of(state.begin(), state.end(), [](unsigned s) { return s != 2; })) return E::DependencyConflict;
        for (std::size_t i = 0; i < graph.size(); ++i) {
            std::set<std::size_t> reachable;
            std::function<void(std::size_t)> add = [&](std::size_t current) {
                if (!reachable.insert(current).second) return;
                for (auto dep : edges[current]) add(dep);
            };
            add(i);
            for (const auto& ref : graph[i].references) {
                const auto found = resourceIds.find(ref.id);
                if (found == resourceIds.end() || !reachable.contains(found->second.node)) return E::DependencyMissing;
                if (found->second.kind != ref.kind || found->second.version != ref.version) return E::DependencyConflict;
            }
        }
        return E::None;
    } catch (...) { return E::IoFailure; }
}

std::string_view physicalPreflightErrorCode(E error) noexcept {
    switch (error) {
        case E::None: return "NONE";
        case E::FormatUnsupported: return "FORMAT_UNSUPPORTED";
        case E::SchemaInvalid: return "SCHEMA_INVALID";
        case E::ResourceMissing: return "RESOURCE_MISSING";
        case E::ResourceExtra: return "RESOURCE_EXTRA";
        case E::ResourceLimit: return "RESOURCE_LIMIT";
        case E::PathUnsafe: return "PATH_UNSAFE";
        case E::DuplicateIdentity: return "DUPLICATE_IDENTITY";
        case E::ContentMismatch: return "CONTENT_MISMATCH";
        case E::DependencyMissing: return "DEPENDENCY_MISSING";
        case E::DependencyConflict: return "DEPENDENCY_CONFLICT";
        case E::DependencyCycle: return "DEPENDENCY_CYCLE";
        case E::LicenseDenied: return "LICENSE_DENIED";
        case E::SourceUnverified: return "SOURCE_UNVERIFIED";
        case E::AccessDenied: return "ACCESS_DENIED";
        case E::GrantExpired: return "GRANT_EXPIRED";
        case E::AuthorityRevoked: return "AUTHORITY_REVOKED";
        case E::SnapshotChanged: return "SNAPSHOT_CHANGED";
        case E::IoFailure: return "IO_FAILURE";
        case E::DeadlineExceeded: return "DEADLINE_EXCEEDED";
    }
    return "SOURCE_UNVERIFIED";
}
std::optional<std::string> definitionProfileDigest(const TrustedDefinitionProfile& profile) noexcept {
    try {
        if (!hex(profile.sourceCommit, 40) || !hex(profile.sourceRegistryDigest, 64) ||
            !hex(profile.compiledArtifactDigest, 64) || profile.qrcResourceDigests.empty() || profile.qrcResourceDigests.size() > 4096 ||
            profile.licenseContents.size() != 1 || !profile.licenseContents.contains("Apache-2.0")) return std::nullopt;
        std::string data("HUAYAN-ASSET-DEV-PROFILE-V1\0", 28);
        appendField(data, profile.sourceCommit); appendField(data, profile.sourceRegistryDigest); appendField(data, profile.compiledArtifactDigest);
        for (std::size_t i = 0; i < profile.schemaBytes.size(); ++i) {
            const auto& bytes = profile.schemaBytes[i];
            if (bytes.empty() || bytes.size() > 64u * 1024u || !hashMatches(bytes, kSchemaDigests[i])) return std::nullopt;
            appendField(data, bytes);
        }
        appendNumber(data, profile.qrcResourceDigests.size());
        for (const auto& [uri, digest] : profile.qrcResourceDigests) {
            if (!qrcUri(uri) || !hex(digest, 64)) return std::nullopt;
            appendField(data, uri); appendField(data, digest);
        }
        appendNumber(data, profile.licenseContents.size());
        for (const auto& [id, content] : profile.licenseContents) {
            if (id != "Apache-2.0" || content.empty() || content.size() > 64u * 1024u || !hashMatches(content, kApacheLicense)) return std::nullopt;
            appendField(data, id); appendField(data, content);
        }
        return sha(data);
    } catch (...) { return std::nullopt; }
}
PhysicalDefinitionValidation validatePhysicalDefinition(const TrustedDefinitionProfile& profile,
        const PhysicalResource& resource, std::string_view bytes) noexcept {
    try { return ProfileValidator(profile).validate(resource, bytes); }
    catch (...) { return {E::IoFailure, {}}; }
}
PhysicalRootRegistration::PhysicalRootRegistration(int parentFd, std::string name, int rootFd, std::string sourceId)
    : parentFd_(parentFd), rootFd_(rootFd), name_(std::move(name)), sourceId_(std::move(sourceId)) {}
PhysicalRootRegistration::~PhysicalRootRegistration() {
#ifdef __linux__
    if (parentFd_ >= 0) ::close(parentFd_);
    if (rootFd_ >= 0) ::close(rootFd_);
#endif
}
std::shared_ptr<const PhysicalRootRegistration> PhysicalRootRegistration::create(int parentFd, std::string name,
        int rootFd, std::string sourceId) noexcept {
#ifdef __linux__
    if (!isPhysicalResourcePath(name) || name.find('/') != name.npos || !assetId(sourceId)) return {};
    const int p = ::fcntl(parentFd, F_DUPFD_CLOEXEC, 0); if (p < 0) return {};
    const int r = ::fcntl(rootFd, F_DUPFD_CLOEXEC, 0); if (r < 0) { ::close(p); return {}; }
    std::unique_ptr<PhysicalRootRegistration> owned;
    try { owned.reset(new PhysicalRootRegistration(p, std::move(name), r, std::move(sourceId))); }
    catch (...) { ::close(p); ::close(r); return {}; }
    try { return std::shared_ptr<const PhysicalRootRegistration>(std::move(owned)); }
    catch (...) { return {}; }
#else
    (void)parentFd; (void)name; (void)rootFd; (void)sourceId; return {};
#endif
}
DevPhysicalPreflightContext::DevPhysicalPreflightContext(std::shared_ptr<const DevTrustPolicyProvider> policy,
        TrustedDefinitionProfile profile, Roots roots)
    : policy_(std::move(policy)), profile_(std::move(profile)), roots_(std::move(roots)) {}
PhysicalPreflightResult DevPhysicalPreflightContext::preflight(std::string_view opaqueGrantId) const noexcept {
    try {
        PhysicalReadBudget budget; // starts before authority/profile work
        if (!policy_ || roots_.size() > 1024) return fail(E::SourceUnverified);
        auto verified = verifyDevGrant(*policy_, opaqueGrantId);
        if (verified.error != AuthorityError::None || !verified.grant) return fail(mapAuthority(verified.error));
        auto actualProfile = definitionProfileDigest(profile_);
        if (!actualProfile || !verified.grant->policy || verified.grant->policy->definitionProfileDigest != *actualProfile)
            return fail(E::SourceUnverified);
        if (budget.expired()) return fail(E::DeadlineExceeded);
        PreflightTransaction transaction(*policy_, profile_, roots_, *verified.grant, std::move(*actualProfile), budget);
        return transaction.run(std::move(*verified.grant));
    } catch (...) { return fail(E::IoFailure); }
}
} // namespace huayan::service::engineeringasset

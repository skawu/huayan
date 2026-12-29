#pragma once
#include "AssetServiceImpl.h"
#include "hyphysicalauthority.h"
#include "hyphysicalmanifest.h"
#include "hyphysicalpreflight.h"
#include "hyrootedphysicalreader.h"

#include <huayan/infrastructure/engineering/AssetRepository.h>
#include <openssl/evp.h>
#include <openssl/pem.h>
#include <rapidjson/document.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdlib>
#include <cerrno>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>
#ifdef __linux__
#include <fcntl.h>
#include <linux/magic.h>
#include <sys/stat.h>
#include <sys/vfs.h>
#include <sys/statvfs.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace {
using namespace huayan::service::engineeringasset;
namespace fs = std::filesystem;
using E = PhysicalPreflightError;
using S = PhysicalPreflightStatus;
int checks = 0, passed = 0;
void check(bool ok, std::string_view what) {
    ++checks;
    if (ok) ++passed;
    std::cout << (ok ? "PASS " : "FAIL ") << what << '\n';
}
void require(bool ok, std::string_view what) {
    if (!ok) throw std::runtime_error(std::string(what));
}
std::string read(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    require(bool(in), "fixture read: " + p.string());
    return {std::istreambuf_iterator<char>(in), {}};
}
void write(const fs::path& p, std::string_view bytes) {
    fs::create_directories(p.parent_path());
    std::ofstream out(p, std::ios::binary | std::ios::trunc);
    require(bool(out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()))), "fixture write");
    out.close();
    require(bool(out), "fixture close");
}
std::string sha(std::string_view bytes) {
    unsigned char digest[32]; unsigned int n = 0;
    require(EVP_Digest(bytes.data(), bytes.size(), digest, &n, EVP_sha256(), nullptr) == 1 && n == 32, "SHA256");
    const char* hex = "0123456789abcdef";
    std::string result;
    for (unsigned char v : digest) { result += hex[v >> 4]; result += hex[v & 15]; }
    return result;
}
std::string json(const rapidjson::Value& value) {
    rapidjson::StringBuffer out;
    rapidjson::Writer<rapidjson::StringBuffer> wr(out);
    require(value.Accept(wr), "serialize JSON");
    return {out.GetString(), out.GetSize()};
}
rapidjson::Document parse(std::string_view s) {
    rapidjson::Document d;
    d.Parse<rapidjson::kParseValidateEncodingFlag>(s.data(), s.size());
    require(!d.HasParseError() && d.IsObject(), "fixture JSON parse");
    return d;
}
void set(rapidjson::Value& d, const char* k, std::string_view s,
         rapidjson::Document::AllocatorType& a) {
    rapidjson::Value v(s.data(), static_cast<rapidjson::SizeType>(s.size()), a);
    if (d.HasMember(k)) d[k] = std::move(v);
    else d.AddMember(rapidjson::Value(k, a), v, a);
}
std::string val(const rapidjson::Value& d, const char* key) {
    require(d.HasMember(key) && d[key].IsString(), "fixture string");
    return {d[key].GetString(), d[key].GetStringLength()};
}
std::string env(const char* key, const char* fallback = "") {
    const char* value = std::getenv(key);
    return value ? value : fallback;
}
struct FixtureEntry { std::string uri, path, digest; };
// The six actual resource members and independent compiled Qt 6.12.1 proof
// are pinned to the approved source commit, never inferred from their URI.
const std::array<FixtureEntry,6> registry{{
 {"qrc:/apps/common/qml/components/equipment/HyIndustrialBeltConveyor.qml", "apps/common/qml/components/equipment/HyIndustrialBeltConveyor.qml", "8318777c12476210db0d8fbf677dee9af40f9d4f345f0d44a4eec86a5a2ac584"},
 {"qrc:/apps/common/qml/components/equipment/HyIndustrialMotor.qml", "apps/common/qml/components/equipment/HyIndustrialMotor.qml", "909781aed0b3a30468183b2b2ae915927bcc282009ee41dc80dbaae275e842e3"},
 {"qrc:/apps/common/qml/components/equipment/HyPump.qml", "apps/common/qml/components/equipment/HyPump.qml", "2b7b008904e9972fa9d710d75f1bd7ed0e9ab37ad88fca52bb8d08467109a429"},
 {"qrc:/apps/runtime/qml/components/common/HyMetricCard.qml", "apps/runtime/qml/components/common/HyMetricCard.qml", "d1d83036622f653bbff57efe3b21cd6a2dc40eb5fb26acc84cfdf575a6a072c5"},
 {"qrc:/huayan/designer/components/HyIndustrialMetricCardPreview.qml", "apps/designer/qml/components/industrial/HyIndustrialMetricCardPreview.qml", "023f9c8859350d506d122e2ff96d65e690bc8189a12a5b3f689d42e6acee51e4"},
 {"qrc:/huayan/designer/components/HyIndustrialPumpPreview.qml", "apps/designer/qml/components/industrial/HyIndustrialPumpPreview.qml", "76bfbec9619028d544dc34ca083bcff1908ba9b155f2e5cd46fdbfed53ebe95c"}
}};
TrustedDefinitionProfile profileFor(const fs::path& repo, bool& actualRegistry, bool freshArtifact=false) {
    TrustedDefinitionProfile p;
    p.schemaBytes = {read(repo/"schemas/assets/component.schema.json"), read(repo/"schemas/assets/kit.schema.json"), read(repo/"schemas/assets/template.schema.json")};
    p.sourceCommit = "5087441273da615c2a657087dfc67f14a911724c";
    p.sourceRegistryDigest = "f4ab29a66c1e17a2f494c362421e94297a49a11c1b892b4e525d1e9e25abb08a";
    p.compiledArtifactDigest = "59aeda71c766c3d944ca759099df373a04f47608f2b9c27c9d33386ea10a1ecd";
    p.licenseContents["Apache-2.0"] = read(repo/"LICENSE");
    check(sha(p.licenseContents.at("Apache-2.0")) == "608f5cb5657266ffb332102d533cd28988b94dc12a342e91438a3705997d17d8", "actual independent license policy bytes");
    const std::string qrc = read(repo/"resources.qrc");
    check(sha(qrc) == p.sourceRegistryDigest, "pinned original resources.qrc bytes");
    bool sourceMatches = sha(qrc) == p.sourceRegistryDigest;
    for (const auto& r : registry) {
        std::string alias = r.uri.substr(5);
        const auto exactAlias = "<file alias=\""+alias+"\">"+r.path+"</file>";
        const auto implicitAlias = "<file>"+r.path+"</file>";
        const bool registered = qrc.find(exactAlias) != qrc.npos ||
            (r.path == alias && qrc.find(implicitAlias) != qrc.npos);
        const bool same = registered && sha(read(repo/r.path)) == r.digest;
        check(same, "original registry entry " + r.uri);
        sourceMatches &= same;
        // These known immutable values let the definition-level tests run
        // even on a runner that has not received the compiled proof artifact.
        p.qrcResourceDigests.emplace(r.uri, r.digest);
    }
    const fs::path evidence = env("HUAYAN_PHYSICAL_QRC_EVIDENCE", "/tmp/zt74-dev-qrc-evidence.json");
    const fs::path artifact = env("HUAYAN_PHYSICAL_QRC_ARTIFACT", "/tmp/zt74-dev-actual-resources.rcc");
    actualRegistry = false;
    if (fs::is_regular_file(evidence) && fs::is_regular_file(artifact)) {
        auto ev = parse(read(evidence));
        if (freshArtifact) p.compiledArtifactDigest=sha(read(artifact));
        bool ok = val(ev,"compiledArtifactDigest")==p.compiledArtifactDigest &&
            val(ev,"sourceCommit")==p.sourceCommit &&
            val(ev,"sourceRegistryDigest")==p.sourceRegistryDigest &&
            val(ev,"qtVersion")=="6.12.1" && sha(read(artifact))==p.compiledArtifactDigest &&
            ev.HasMember("resources") && ev["resources"].IsObject() &&
            ev["resources"].MemberCount()==registry.size();
        if (ok) for (const auto& r : registry)
            ok &= val(ev["resources"],r.uri.c_str()) == r.digest;
        actualRegistry = ok && sourceMatches;
        check(actualRegistry, "real compiled QRC evidence matches artifact and six source entries");
    } else std::cout << "NOT VERIFIED compiled QRC proof artifact/evidence unavailable\n";
    return p;
}
struct Definition { PhysicalResource resource; std::string bytes; };
Definition definition(std::string path, std::string kind, std::string bytes) {
    auto d = parse(bytes);
    PhysicalResource r;
    r.path=std::move(path); r.kind=std::move(kind); r.id=val(d,"id");
    r.version=val(d,"version"); r.usageType="definition"; r.bytes=bytes.size(); r.sha256=sha(bytes);
    return {std::move(r), std::move(bytes)};
}
Definition correctedPump(Definition original) {
    auto d = parse(original.bytes);
    auto& a = d.GetAllocator();
    set(d,"version","0.1.1",a);
    unsigned changed = 0;
    for (auto& item : d["bindableProperties"].GetArray()) {
        if (val(item,"id")=="currentState" && val(item,"valueType")=="int") {
            set(item,"valueType","int64",a); ++changed;
        }
    }
    require(changed==1, "exact isolated pump migration");
    return definition(original.resource.path,original.resource.kind,json(d));
}
Definition correctedKit(Definition original) {
    auto d = parse(original.bytes);
    auto& a = d.GetAllocator();
    set(d,"version","0.1.1",a);
    unsigned changed = 0;
    for (auto& item : d["components"].GetArray()) {
        if (val(item,"id")=="component.industrial.pump" && val(item,"version")=="0.1.0") {
            set(item,"version","0.1.1",a); ++changed;
        }
    }
    require(changed==1, "exact isolated pump kit migration");
    return definition(original.resource.path,original.resource.kind,json(d));
}
struct Package {
    std::string rootId, grantId, name;
    std::vector<Definition> definitions;
    std::string raw;
    ParsedPhysicalManifest manifest;
};
PhysicalDependency dependency(const Package& p) {
    const auto& m=p.manifest;
    return {m.sourceKind,m.sourceId,m.packageId,m.packageVersion,m.packageDigest};
}
Package makePackage(const TrustedDefinitionProfile& p, std::string name,
        std::vector<Definition> defs,
        std::vector<PhysicalDependency> dependencies = {}, std::string license = "Apache-2.0") {
    auto d = parse(R"({"schemaVersion":"huayan.asset-package.physical/v1","sourceKind":"installation","sourceId":"fixture.dev","packageType":"asset-package","packageVersion":"0.1.1","resources":[],"dependencies":[],"compatibility":{"definitionProfile":"huayan.assets.definitions/1","preflightVersion":1,"schemas":{}}})");
    auto& a=d.GetAllocator();
    set(d,"packageId","fixture."+name,a); set(d,"licenseId",license,a);
    const char* keys[] = {"component","kit","template"};
    for (int i=0;i<3;++i) set(d["compatibility"]["schemas"],keys[i],sha(p.schemaBytes[i]),a);
    for (const auto& def:defs) {
        const auto& r=def.resource;
        rapidjson::Value o(rapidjson::kObjectType);
        set(o,"id",r.id,a); set(o,"path",r.path,a); set(o,"kind",r.kind,a);
        set(o,"usageType",r.usageType,a); set(o,"version",r.version,a); set(o,"sha256",r.sha256,a);
        o.AddMember("bytes",r.bytes,a); d["resources"].PushBack(o,a);
    }
    for (const auto& dep:dependencies) {
        rapidjson::Value o(rapidjson::kObjectType);
        set(o,"sourceKind",dep.sourceKind,a); set(o,"sourceId",dep.sourceId,a);
        set(o,"packageId",dep.packageId,a); set(o,"packageVersion",dep.packageVersion,a);
        set(o,"packageDigest",dep.packageDigest,a); d["dependencies"].PushBack(o,a);
    }
    auto raw=json(d);
    auto parsed=parsePhysicalManifest(raw);
    require(parsed.manifest.has_value(), "valid fixture manifest");
    return {"root."+name,"grant."+name,std::move(name),std::move(defs),std::move(raw),std::move(*parsed.manifest)};
}
// Graph-only checks use the same production pure validator and strict source
// definition reference extraction. No graph proof confers source authority,
// filesystem qualification, signed grant or a physical-consumer snapshot.
using Key=std::unique_ptr<EVP_PKEY,decltype(&EVP_PKEY_free)>;
Key makeKey() {
    auto k=Key(EVP_PKEY_Q_keygen(nullptr,nullptr,"EC","prime256v1"),EVP_PKEY_free);
    require(bool(k),"test-only ephemeral independent EC key");
    return k;
}
std::string pub(EVP_PKEY* k) {
    std::unique_ptr<BIO,decltype(&BIO_free)> b(BIO_new(BIO_s_mem()),BIO_free);
    require(b && PEM_write_bio_PUBKEY(b.get(),k)==1,"public fixture key");
    char* buf=nullptr; const auto n=BIO_get_mem_data(b.get(),&buf);
    require(n>0,"public key bytes");
    return {buf,static_cast<std::size_t>(n)};
}
std::vector<unsigned char> sign(EVP_PKEY* k, const std::optional<std::vector<unsigned char>>& msg) {
    require(msg.has_value(),"canonical fixture signed payload");
    std::unique_ptr<EVP_MD_CTX,decltype(&EVP_MD_CTX_free)> c(EVP_MD_CTX_new(),EVP_MD_CTX_free);
    require(c && EVP_DigestSignInit(c.get(),nullptr,EVP_sha256(),nullptr,k)==1,"sign init");
    std::size_t n=0;
    require(EVP_DigestSign(c.get(),nullptr,&n,msg->data(),msg->size())==1,"signature size");
    std::vector<unsigned char> bytes(n);
    require(EVP_DigestSign(c.get(),bytes.data(),&n,msg->data(),msg->size())==1,"DER signature");
    bytes.resize(n); return bytes;
}
class Policy final: public DevTrustPolicyProvider {
public:
    std::shared_ptr<const DevTrustConfig> config;
    std::shared_ptr<const DevTrustConfig> current() const override {return config;}
};
std::shared_ptr<DevTrustConfig> configForPublic(const TrustedDefinitionProfile& p,
        const std::optional<DevSubjectBinding>& subject, const std::string& originPub,
        const std::string& grantPub, std::uint64_t now, const std::vector<Package>& packages,
        const std::map<std::string,std::string>& actualRoots) {
    auto c=std::make_shared<DevTrustConfig>();
    auto profileDigest=definitionProfileDigest(p);
    require(profileDigest.has_value(),"trusted definition profile digest");
    c->definitionProfileDigest=*profileDigest;
    require(!originPub.empty() && !grantPub.empty() && originPub!=grantPub,"independent EC fixture keys");
    c->keys["key.origin"]={DevKeyRole::Origin,originPub,{"fixture.dev"}};
    c->keys["key.grant"]={DevKeyRole::ReadGrant,grantPub,{"fixture.dev"}};
    c->subjects["subject.dev"]=subject.value_or(DevSubjectBinding{1000,1000,{}});
    // Pure signature tests use explicitly synthetic root IDs. Live fixture
    // signs actual fd-derived identities, but same-subject fixture is not a
    // qualified independently assembled DEV distribution.
    for(const auto& pkg:packages) {
        c->roots[pkg.rootId]=pkg.manifest.sourceId;
        c->rootRegistrationDigests[pkg.rootId]=actualRoots.empty()
           ? sha("signature-only-fixture:"+pkg.rootId) : actualRoots.at(pkg.rootId);
    }
    auto generation=devPolicyRevisionDigest(*c);
    require(generation.has_value(),"canonical policy generation");
    c->policyRevisionDigest=*generation;
    for(const auto& pkg:packages) {
        const auto& m=pkg.manifest;
        OriginBinding o;
        o.originId="origin."+pkg.name;o.issuerKeyId="key.origin";o.trustDomain="DEV";
        o.sourceKind=m.sourceKind;o.sourceId=m.sourceId;o.packageId=m.packageId;o.packageVersion=m.packageVersion;
        o.rawManifestDigest=m.rawManifestDigest;o.packageDigest=m.packageDigest;o.issuedAtUtcSeconds=now;
        c->origins[o.originId]=o;
        ReadGrant g;
        g.grantId=pkg.grantId;g.issuerKeyId="key.grant";g.trustDomain="DEV";g.originId=o.originId;
        g.sourceKind=m.sourceKind;g.sourceId=m.sourceId;g.rootId=pkg.rootId;g.subjectId="subject.dev";
        g.packageId=m.packageId;g.packageVersion=m.packageVersion;g.rawManifestDigest=m.rawManifestDigest;
        g.packageDigest=m.packageDigest;g.policyRevisionDigest=c->policyRevisionDigest;
        g.issuedAtUtcSeconds=now;g.expiresAtUtcSeconds=now+180;
        c->grants[g.grantId]=g;
    }
    return c;
}
std::uint64_t nowUtc() {
    return static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::seconds>(
        std::chrono::system_clock::now().time_since_epoch()).count());
}
std::map<std::string,std::string> snapshot(const fs::path& root) {
    std::map<std::string,std::string> out;
    for(const auto& e:fs::recursive_directory_iterator(root)) {
        auto rel=e.path().lexically_relative(root).generic_string();
        auto s=e.symlink_status();
        const auto perms=std::to_string(static_cast<unsigned>(s.permissions()));
        if(fs::is_symlink(s)) out[rel]="symlink:"+fs::read_symlink(e.path()).generic_string();
        else if(fs::is_directory(s)) out[rel]="directory:"+perms;
        else if(fs::is_regular_file(s)) {
            std::ifstream in(e.path(),std::ios::binary);
            if(in) {std::string bytes{std::istreambuf_iterator<char>(in),{}};out[rel]=perms+":"+sha(bytes);}
            else out[rel]=perms+":unreadable";
        } else out[rel]="other:"+perms;
    }
    return out;
}
std::unique_ptr<AssetServiceImpl> service(const fs::path& record,
        std::shared_ptr<const DevPhysicalPreflightContext> context={}) {
    return std::make_unique<AssetServiceImpl>(
        std::make_unique<huayan::infrastructure::engineering::AssetRepository>(record),std::move(context));
}
bool rejected(const PhysicalPreflightResult& r, E expected) {
    if (r.error!=expected) std::cout<<"actual error: "<<physicalPreflightErrorCode(r.error)<<" expected: "<<physicalPreflightErrorCode(expected)<<'\n';
    return r.status!=S::QualifiedDev && r.error==expected && !r.snapshot;
}
#ifdef __linux__
struct Fd final { int value=-1; explicit Fd(const fs::path& p):value(::open(p.c_str(),O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC)){} ~Fd(){if(value>=0)::close(value);} };
bool eligibleFs(const fs::path& p) {
    Fd fd(p);struct statfs fsInfo{};struct statvfs vfs{};
    return fd.value>=0 && ::fstatfs(fd.value,&fsInfo)==0 &&
        ::fstatvfs(fd.value,&vfs)==0 && fsInfo.f_type==EXT4_SUPER_MAGIC &&
        (vfs.f_flag&ST_NODEV)!=0;
}
void materialize(const fs::path& path,const Package& pkg) {
    fs::create_directory(path);
    write(path/"asset-package.manifest.json",pkg.raw);
    for(const auto& r:pkg.definitions)write(path/r.resource.path,r.bytes);
}
#endif
} // namespace

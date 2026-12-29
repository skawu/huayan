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
TrustedDefinitionProfile profileFor(const fs::path& repo, bool& actualRegistry) {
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
E closure(const TrustedDefinitionProfile& profile,
          std::initializer_list<const Package*> packages, std::string_view rootId) {
    std::vector<std::vector<PhysicalDefinitionReference>> refs;
    refs.reserve(packages.size());
    for(const auto* pkg:packages) {
        refs.emplace_back();
        for(const auto& def:pkg->definitions) {
            const auto validated=validatePhysicalDefinition(profile,def.resource,def.bytes);
            require(validated.error==E::None,"actual strict graph fixture definition");
            refs.back().insert(refs.back().end(),validated.references.begin(),validated.references.end());
        }
    }
    std::vector<PhysicalClosureNodeView> nodes;
    std::size_t index=0;
    for(const auto* pkg:packages)nodes.push_back({&pkg->manifest,refs[index++]});
    return validatePhysicalClosureGraph(nodes,rootId);
}
void syntheticGraphOnly() {
    auto create=[](std::string id) {
        ParsedPhysicalManifest m;
        m.sourceKind="installation";m.sourceId="fixture.dev";m.packageId=std::move(id);m.packageVersion="0.1.1";
        // Synthetic graph identity labels are not digests of physical
        // manifests or signed accepted content; only graph behavior is tested.
        m.packageDigest=sha(m.packageId);
        PhysicalResource graphResource;
        graphResource.id=m.packageId+".resource";graphResource.kind="component";graphResource.version="0.1.1";
        m.resources.push_back(std::move(graphResource));
        return m;
    };
    auto dep=[](const ParsedPhysicalManifest& m) {
        return PhysicalDependency{m.sourceKind,m.sourceId,m.packageId,m.packageVersion,m.packageDigest};
    };
    for(unsigned intermediaryCount : {6u,7u}) {
        std::vector<ParsedPhysicalManifest> m;
        m.reserve(intermediaryCount+2);
        m.push_back(create("graph.root"));m.push_back(create("graph.shared"));
        for(unsigned i=0;i<intermediaryCount;++i)m.push_back(create("graph.chain."+std::to_string(i)));
        // Visit the shared suffix shallowly FIRST; its later reuse on the
        // longer path must still count all root-to-leaf hops.
        m[0].dependencies={dep(m[1]),dep(m[2])};
        for(std::size_t i=2;i<m.size();++i)m[i].dependencies={dep(i+1<m.size()?m[i+1]:m[1])};
        std::vector<PhysicalClosureNodeView> views;
        for(const auto& n:m)views.push_back({&n,{}});
        check(validatePhysicalClosureGraph(views,m[0].packageId)==
            (intermediaryCount==6?E::None:E::ResourceLimit),
            intermediaryCount==6?"graph-only deepest path of eight accepted":"graph-only shallow-first shared suffix depth nine rejected");
    }
    auto a=create("graph.a"), b=create("graph.b");
    a.dependencies={dep(b)};b.dependencies={dep(a)};
    const std::array<PhysicalClosureNodeView,2> cyclic{{{&a,{}},{&b,{}}}};
    check(validatePhysicalClosureGraph(cyclic,a.packageId)==E::DependencyCycle,
        "graph-only synthetic signed-impossible cycle rejected");
}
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
#ifdef __linux__
void pipeWrite(int fd,const unsigned char* bytes,std::size_t size) {
    while(size) {
        const auto n=::write(fd,bytes,size);
        if(n<0&&errno==EINTR)continue;
        require(n>0,"isolated signer pipe write");bytes+=n;size-=static_cast<std::size_t>(n);
    }
}
void pipeRead(int fd,unsigned char* bytes,std::size_t size) {
    while(size) {
        const auto n=::read(fd,bytes,size);
        if(n<0&&errno==EINTR)continue;
        require(n>0,"isolated signer pipe read");bytes+=n;size-=static_cast<std::size_t>(n);
    }
}
void writeFrame(int fd,std::string_view bytes) {
    require(!bytes.empty()&&bytes.size()<=4096,"isolated signer frame bound");
    const auto n=static_cast<std::uint32_t>(bytes.size());
    const unsigned char len[]{static_cast<unsigned char>(n>>24),static_cast<unsigned char>(n>>16),
                              static_cast<unsigned char>(n>>8),static_cast<unsigned char>(n)};
    pipeWrite(fd,len,sizeof(len));pipeWrite(fd,reinterpret_cast<const unsigned char*>(bytes.data()),bytes.size());
}
std::string readFrame(int fd) {
    unsigned char len[4];pipeRead(fd,len,sizeof(len));
    auto n=(std::uint32_t(len[0])<<24)|(std::uint32_t(len[1])<<16)|(std::uint32_t(len[2])<<8)|len[3];
    require(n>0&&n<=4096,"isolated signer input frame bound");
    std::string result(n,'\0');pipeRead(fd,reinterpret_cast<unsigned char*>(result.data()),result.size());
    return result;
}
void sendSignature(int fd,const std::vector<unsigned char>& signature) {
    writeFrame(fd,{reinterpret_cast<const char*>(signature.data()),signature.size()});
}
std::vector<unsigned char> receiveSignature(int fd) {
    const auto bytes=readFrame(fd);
    require(bytes.size()<=80,"ECDSA P256 DER bound");
    return {bytes.begin(),bytes.end()};
}
// Dedicated fixture signer process. Both P-256 private keys are created AFTER
// fork, live only in this child, and are destroyed before its successful exit.
// The reader receives public keys + typed signature bytes; no private PEM,
// key handles, or signer callback cross the pipe to the application process.
int signerChild(int fd,const TrustedDefinitionProfile& p,const std::optional<DevSubjectBinding>& subject,
                std::uint64_t now,const std::vector<Package>& packages,const std::map<std::string,std::string>& actualRoots) {
    try {
        auto origin=makeKey(),grant=makeKey();
        auto originPub=pub(origin.get()),grantPub=pub(grant.get());
        auto c=configForPublic(p,subject,originPub,grantPub,now,packages,actualRoots);
        writeFrame(fd,originPub);writeFrame(fd,grantPub);
        for(const auto& pkg:packages) {
            const auto& o=c->origins.at("origin."+pkg.name);
            const auto& g=c->grants.at(pkg.grantId);
            sendSignature(fd,sign(origin.get(),canonicalOriginPayload(o)));
            sendSignature(fd,sign(grant.get(),canonicalReadGrantPayload(g)));
        }
        return 0;
    }catch(...){return 1;}
}
std::shared_ptr<DevTrustConfig> fixtureSignedConfig(const TrustedDefinitionProfile& p,
        const std::optional<DevSubjectBinding>& subject,const std::vector<Package>& packages,
        const std::map<std::string,std::string>& actualRoots={}) {
    const auto now=nowUtc();
    int fds[2];require(::pipe2(fds,O_CLOEXEC)==0,"isolated signer pipe");
    const auto pid=::fork();
    if(pid==0) {
        ::close(fds[0]);
        const int status=signerChild(fds[1],p,subject,now,packages,actualRoots);
        ::close(fds[1]);::_exit(status);
    }
    if(pid<0) {::close(fds[0]);::close(fds[1]);throw std::runtime_error("isolated signer fork");}
    ::close(fds[1]);
    std::shared_ptr<DevTrustConfig> c;
    auto waitChild=[&]() {
        int status=0;pid_t result;
        do {result=::waitpid(pid,&status,0);}while(result<0&&errno==EINTR);
        return result==pid&&WIFEXITED(status)&&WEXITSTATUS(status)==0;
    };
    try {
        auto originPub=readFrame(fds[0]);auto grantPub=readFrame(fds[0]);
        c=configForPublic(p,subject,originPub,grantPub,now,packages,actualRoots);
        for(const auto& pkg:packages) {
            c->origins.at("origin."+pkg.name).signature=receiveSignature(fds[0]);
            c->grants.at(pkg.grantId).signature=receiveSignature(fds[0]);
        }
    }catch(...) {
        ::close(fds[0]);(void)waitChild();throw;
    }
    ::close(fds[0]);require(waitChild(),"dedicated signer exited successfully");
    check(true,"dedicated dual-key fixture signer exited; application has public keys and DER signatures only");
    std::cout<<"NOT VERIFIED independent issuing authority isolation; both fixture keys lived in one child process\n";
    return c;
}
#else
std::shared_ptr<DevTrustConfig> fixtureSignedConfig(const TrustedDefinitionProfile& p,
        const std::optional<DevSubjectBinding>& subject,const std::vector<Package>& packages,
        const std::map<std::string,std::string>& actualRoots={}) {
    std::cout<<"NOT VERIFIED independent signer process; same-process core signature fixture only\n";
    auto origin=makeKey(),grant=makeKey();
    auto c=configForPublic(p,subject,pub(origin.get()),pub(grant.get()),nowUtc(),packages,actualRoots);
    for(const auto& pkg:packages) {
        auto& o=c->origins.at("origin."+pkg.name);auto& g=c->grants.at(pkg.grantId);
        o.signature=sign(origin.get(),canonicalOriginPayload(o));g.signature=sign(grant.get(),canonicalReadGrantPayload(g));
    }
    return c;
}
#endif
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
struct Temp final {
    fs::path path;
    explicit Temp(const fs::path& base) {
#ifdef __linux__
        std::string name=(base/"hyasset-preflight-XXXXXX").string();
        std::vector<char> chars(name.begin(),name.end());chars.push_back('\0');
        const char* p=::mkdtemp(chars.data());require(p,"isolated fixture directory");
        path=p;
#else
        (void)base;
        throw std::runtime_error("no qualified fixture filesystem backend");
#endif
    }
    ~Temp(){if(!path.empty()){std::error_code ec;fs::remove_all(path,ec);}}
};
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
bool qualifiedLive(const TrustedDefinitionProfile& p,const std::vector<Package>& packages,
        const std::shared_ptr<Policy>& policy,const fs::path& base) {
    Temp temp(base);
    auto source=temp.path/"sources",record=temp.path/"repository",project=temp.path/"project";
    fs::create_directory(source);fs::create_directory(record);fs::create_directory(project);
    write(project/"sentinel.hy","unchanged original project");
    Fd parent(source);require(parent.value>=0,"fixture parent FD");
    DevPhysicalPreflightContext::Roots roots;
    std::map<std::string,std::string> actualRootIds;
    for(const auto& pkg:packages) {
        auto path=source/pkg.name;materialize(path,pkg);Fd pinned(path);
        auto root=PhysicalRootRegistration::create(parent.value,pkg.name,pinned.value,pkg.manifest.sourceId);
        require(bool(root),"real pinned root registration");
        auto identity=physicalRootRegistrationDigest(root->parentFd(),root->name(),root->pinnedRootFd());
        require(identity.has_value(),"real fixture fd identity");
        actualRootIds.emplace(pkg.rootId,*identity);
        roots.emplace(pkg.rootId,std::move(root));
    }
    policy->config=fixtureSignedConfig(p,currentDevSubject(),packages,actualRootIds);
    auto ctx=std::make_shared<const DevPhysicalPreflightContext>(policy,p,std::move(roots));
    auto svc=service(record,ctx);
    auto baselineRecord=snapshot(record),baselineProject=snapshot(project);
    auto invoke=[&](std::string_view id) {
        auto before=snapshot(source);
        auto r=svc->preflightPhysicalAssetPackage(id);
        check(before==snapshot(source)&&baselineRecord==snapshot(record)&&baselineProject==snapshot(project),
              "preflight zero source/project/repository byte+mode side effects");
        return r;
    };
    for(auto name:{"pump","conveyor","pump-cross"}) {
        auto result=invoke("grant."+std::string(name));
        const std::size_t expected=name==std::string_view("pump-cross")?2:1;
        check(result.status==S::QualifiedDev && result.error==E::None && result.snapshot &&
              result.snapshot->trustDomain=="DEV" && result.snapshot->rootPackageId=="fixture."+std::string(name) &&
              result.snapshot->packages.size()==expected,
              std::string("same-subject DEV filesystem fixture preflight ")+name);
        if(result.snapshot) for(const auto& pkg:result.snapshot->packages) {
            auto m=parsePhysicalManifest(pkg.rawManifest);
            const auto originalPkg=std::find_if(packages.begin(),packages.end(),[&](const auto& original){
                return original.manifest.packageId==pkg.manifest.packageId;});
            bool exact=m.manifest && m.manifest->packageDigest==pkg.manifest.packageDigest &&
                pkg.resources.size()==pkg.manifest.resources.size() && originalPkg!=packages.end();
            if(originalPkg!=packages.end())exact &= originalPkg->raw==pkg.rawManifest;
            for(const auto& frozen:pkg.resources) {
                if(originalPkg==packages.end()){exact=false;break;}
                const auto originalDef=std::find_if(originalPkg->definitions.begin(),originalPkg->definitions.end(),
                    [&](const auto& original){return original.resource.path==frozen.declaration.path;});
                exact &= originalDef!=originalPkg->definitions.end() &&
                    (originalDef!=originalPkg->definitions.end() && originalDef->bytes==frozen.bytes);
            }
            for(const auto& r:pkg.resources)
                exact &= verifyPhysicalResourceBytes(r.declaration,r.bytes)==PhysicalManifestError::None;
            check(exact,"frozen bytes and all physical resource digests");
        }
    }
    check(rejected(invoke("unknown.grant"),E::AccessDenied),"unknown opaque grant denied");
    check(rejected(invoke("grant.pump-old"),E::SchemaInvalid),"schema-invalid current pump denied");
    check(rejected(invoke("grant.bad-license"),E::LicenseDenied),"unknown license denied");
    check(rejected(invoke("grant.bad-dep"),E::DependencyConflict),"wrong dependency digest denied");
    check(rejected(invoke("grant.missing-dep"),E::DependencyMissing),"missing dependency denied");
    check(rejected(invoke("grant.bad-reference"),E::DependencyConflict),"exact reference version mismatch denied");
    check(rejected(invoke("grant.duplicate-asset"),E::DuplicateIdentity),"duplicate identity across signed packages denied");
    auto file=source/"pump"/packages.front().definitions.front().resource.path;
    auto original=read(file);auto bytes=original;bytes[0]^=1;
    write(file,bytes);check(rejected(invoke("grant.pump"),E::ContentMismatch),"resource tamper denied");write(file,original);
    fs::remove(file);check(rejected(invoke("grant.pump"),E::ResourceMissing),"missing declared resource denied");write(file,original);
    auto extra=source/"pump"/"extra.json";write(extra,"{}");check(rejected(invoke("grant.pump"),E::ResourceExtra),"undeclared extra file denied");fs::remove(extra);
    fs::remove(file);fs::create_symlink(source/"conveyor"/packages[1].definitions.front().resource.path,file);
    check(rejected(invoke("grant.pump"),E::PathUnsafe),"symlink denied");fs::remove(file);write(file,original);
    auto outside=temp.path/"other-copy";write(outside,original);
    fs::remove(file);fs::create_hard_link(outside,file);
    check(rejected(invoke("grant.pump"),E::PathUnsafe),"hardlink denied");fs::remove(file);fs::remove(outside);write(file,original);
    const auto oldPerms=fs::status(file).permissions();
    fs::permissions(file,fs::perms::none);
    check(rejected(invoke("grant.pump"),E::AccessDenied),"real OS resource access denial");
    fs::permissions(file,oldPerms);
    auto old=policy->config;
    auto revoked=std::make_shared<DevTrustConfig>(*old);revoked->revokedGrants.insert("grant.pump");policy->config=revoked;
    check(rejected(invoke("grant.pump"),E::AuthorityRevoked),"revoked grant denied");policy->config=old;
    return true;
}
#endif
} // namespace

int main(int argc,char** argv) {
    bool requireQualification=false;
    for(int i=1;i<argc;++i) {
        if(std::string_view(argv[i])=="--require-qualification")requireQualification=true;
        else {std::cerr<<"unknown option\n";return 2;}
    }
    bool qualified=false;
    try {
        const fs::path repo(HUAYAN_ASSET_REPO_ROOT);
        bool registryVerified=false;const auto p=profileFor(repo,registryVerified);
        const auto defs=repo/"assets/primitives/industrial-assets";
        const std::array<std::pair<const char*,const char*>,6> entries{{
            {"components/component.industrial-pump.json","component"},
            {"components/component.industrial-metric-card.json","component"},
            {"components/component.industrial-belt-conveyor.json","component"},
            {"components/component.industrial-motor.json","component"},
            {"kits/kit.pump-station-monitoring.json","kit"},
            {"kits/kit.conveyor.monitoring-readonly.json","kit"}
        }};
        std::vector<Definition> d;std::map<std::string,std::string> original;
        for(const auto& [path,kind]:entries){auto b=read(defs/path);original[path]=sha(b);d.push_back(definition(path,kind,std::move(b)));}
        auto pump=correctedPump(d[0]),pumpKit=correctedKit(d[4]);
        for(std::size_t i=0;i<d.size();++i) {
            auto result=validatePhysicalDefinition(p,d[i].resource,d[i].bytes);
            check(result.error==(i==0?E::SchemaInvalid:E::None),"actual original definition "+d[i].resource.id);
        }
        check(validatePhysicalDefinition(p,pump.resource,pump.bytes).error==E::None,"isolated migrated pump 0.1.1");
        const auto kitResult=validatePhysicalDefinition(p,pumpKit.resource,pumpKit.bytes);
        check(kitResult.error==E::None && std::any_of(kitResult.references.begin(),kitResult.references.end(),[](const auto& r){return r.id=="component.industrial.pump"&&r.version=="0.1.1";}),"isolated revised kit reference 0.1.1");
        auto badLicensedProfile=p;badLicensedProfile.licenseContents.at("Apache-2.0")+="tamper";
        check(!definitionProfileDigest(badLicensedProfile),"mutated independent license policy rejected");
        auto unknownQrc=p;unknownQrc.qrcResourceDigests.erase(registry.front().uri);
        check(validatePhysicalDefinition(unknownQrc,d[2].resource,d[2].bytes).error!=E::None,"unregistered QRC URI denied");
        auto fullPump=makePackage(p,"pump",{pump,d[1],pumpKit});
        auto fullConveyor=makePackage(p,"conveyor",{d[2],d[3],d[5]});
        auto shared=makePackage(p,"pump-components",{pump,d[1]});
        auto cross=makePackage(p,"pump-cross",{pumpKit},{dependency(shared)});
        auto wrong=dependency(shared);wrong.packageDigest=std::string(64,'0');
        auto missing=dependency(shared);missing.packageId="fixture.missing";
        auto oldPump=makePackage(p,"pump-old",{d[0],d[1],d[4]});
        auto badLicense=makePackage(p,"bad-license",{pump,d[1],pumpKit},{},"unknown-license");
        auto badDep=makePackage(p,"bad-dep",{pumpKit},{wrong});
        auto missingDep=makePackage(p,"missing-dep",{pumpKit},{missing});
        auto versionConflict=makePackage(p,"bad-reference",{d[4]},{dependency(shared)});
        auto duplicateAsset=makePackage(p,"duplicate-asset",{pump},{dependency(shared)});
        std::vector<Package> packages={fullPump,fullConveyor,shared,cross,oldPump,badLicense,badDep,missingDep,versionConflict,duplicateAsset};
        check(closure(p,{&fullPump},fullPump.manifest.packageId)==E::None,"graph-only real pump references exact");
        check(closure(p,{&fullConveyor},fullConveyor.manifest.packageId)==E::None,"graph-only real conveyor references exact");
        check(closure(p,{&cross,&shared},cross.manifest.packageId)==E::None,"graph-only real cross-package references exact");
        check(closure(p,{&cross},cross.manifest.packageId)==E::DependencyMissing,"graph-only dependency absent");
        check(closure(p,{&badDep,&shared},badDep.manifest.packageId)==E::DependencyConflict,"graph-only dependency digest mismatch");
        check(closure(p,{&versionConflict,&shared},versionConflict.manifest.packageId)==E::DependencyConflict,"graph-only dependency version conflict");
        check(closure(p,{&duplicateAsset,&shared},duplicateAsset.manifest.packageId)==E::DuplicateIdentity,"graph-only duplicate asset identity");
        syntheticGraphOnly();
        auto subject=currentDevSubject();
        auto policy=std::make_shared<Policy>();
        policy->config=fixtureSignedConfig(p,subject,packages);
        auto verified=verifyDevGrant(*policy,fullPump.grantId);
        check(verified.error==(subject?AuthorityError::None:AuthorityError::AccessDenied) &&
              bool(verified.grant)==bool(subject),"authentic dual-key signatures and actual OS identity boundary");
        auto originalPolicy=policy->config;
        auto bad=std::make_shared<DevTrustConfig>(*originalPolicy);
        bad->grants[fullPump.grantId].signature.push_back(0);policy->config=bad;
        check(verifyDevGrant(*policy,fullPump.grantId).error==AuthorityError::SourceUnverified,"DER trailing bytes denied");
        bad=std::make_shared<DevTrustConfig>(*originalPolicy);bad->keys["key.grant"].publicKeyPem=bad->keys["key.origin"].publicKeyPem;policy->config=bad;
        check(verifyDevGrant(*policy,fullPump.grantId).error==AuthorityError::SourceUnverified,"same real key denied");
        bad=std::make_shared<DevTrustConfig>(*originalPolicy);bad->revokedOrigins.insert("origin.pump");policy->config=bad;
        check(verifyDevGrant(*policy,fullPump.grantId).error==AuthorityError::AuthorityRevoked,"origin revocation denied");
        bad=std::make_shared<DevTrustConfig>(*originalPolicy);bad->definitionProfileDigest=sha("different trusted definition profile");policy->config=bad;
        check(verifyDevGrant(*policy,fullPump.grantId).error==AuthorityError::SourceUnverified,"same revision profile substitution denied");
        bad=std::make_shared<DevTrustConfig>(*originalPolicy);bad->subjects["subject.dev"].uid+=1;policy->config=bad;
        check(verifyDevGrant(*policy,fullPump.grantId).error==AuthorityError::SourceUnverified,"same revision subject substitution denied");
        bad=std::make_shared<DevTrustConfig>(*originalPolicy);bad->rootRegistrationDigests[fullPump.rootId]=sha("different registered root");policy->config=bad;
        check(verifyDevGrant(*policy,fullPump.grantId).error==AuthorityError::SourceUnverified,"same revision root registration substitution denied");
        policy->config=originalPolicy;
#ifdef __linux__
        {
            Temp tmp(fs::temp_directory_path());
            auto record=tmp.path/"repository";fs::create_directory(record);
            auto svc=service(record);auto before=snapshot(record);
            check(rejected(svc->preflightPhysicalAssetPackage(fullPump.grantId),E::SourceUnverified),"default production composition denies DEV request");
            check(before==snapshot(record),"default denial leaves repository untouched");
            if(!subject){
                auto ctx=std::make_shared<const DevPhysicalPreflightContext>(policy,p,DevPhysicalPreflightContext::Roots{});
                auto withDev=service(record,ctx);
                const auto r=withDev->preflightPhysicalAssetPackage(fullPump.grantId);
                check(rejected(r,E::AccessDenied),"same application entry rejects unqualified actual identity");
                std::cout<<"NOT VERIFIED actual non-admin initial identity qualification unavailable\n";
            }
        }
        const auto base=env("HUAYAN_PHYSICAL_QUALIFICATION_ROOT");
        if(base.empty()||!eligibleFs(base))std::cout<<"NOT VERIFIED qualified ext4/nodev caller-owned root unavailable\n";
        if(subject&&registryVerified&&!base.empty()&&eligibleFs(base))
            {
            (void)qualifiedLive(p,packages,policy,base);
            std::cout<<"NOT VERIFIED actual independently assembled read-only root and independent issuing authority qualification\n";
        }
#else
        std::cout<<"NOT VERIFIED real Linux physical capability backend unavailable\n";
#endif
        for(const auto& [path,digest]:original)check(sha(read(defs/path))==digest,"original tracked definition untouched "+path);
    }catch(const std::exception& e){check(false,std::string("fixture exception: ")+e.what());}
    std::cout<<"Physical preflight checks "<<passed<<"/"<<checks<<"\n";
    std::cout<<"DEV_END_TO_END="<<(qualified&&passed==checks?"PASS":"NOT VERIFIED")<<"\n";
    if(passed!=checks)return 1;
    return requireQualification&&!qualified?2:0;
}

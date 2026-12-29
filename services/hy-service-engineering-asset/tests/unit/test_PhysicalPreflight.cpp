#include "hyPhysicalFixture.h"

namespace {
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
#ifdef __linux__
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

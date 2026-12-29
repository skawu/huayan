// Explicitly invoked, test-only independent Linux qualification roles.
// No privileged execution, credential changes, production signing or auto-CI.
#include "hyPhysicalFixture.h"
#include <charconv>
#include <sstream>
#include <limits>
#include <thread>
#ifdef __linux__
#include <sys/prctl.h>
namespace {
bool constrainedRole() {
    // Real evidence from this role thread, not a separate launcher/check task.
    if(::prctl(PR_GET_NO_NEW_PRIVS,0,0,0,0)!=1)return false;
    const int fd=::open("/proc/thread-self/status",O_RDONLY|O_NOFOLLOW|O_CLOEXEC|O_NONBLOCK);
    if(fd<0)return false;
    struct Close{int fd;~Close(){::close(fd);}} guard{fd};
    struct statfs fsInfo{};
    if(::fstatfs(fd,&fsInfo)!=0||fsInfo.f_type!=PROC_SUPER_MAGIC)return false;
    std::array<char,16384> buffer{};std::size_t n=0;
    for(;;){
        if(n==buffer.size())return false;
        const auto count=::read(fd,buffer.data()+n,buffer.size()-n);
        if(count<0&&errno==EINTR)continue;
        if(count<0)return false;
        if(!count)break;
        n+=static_cast<std::size_t>(count);
    }
    std::string_view text(buffer.data(),n);
    bool seenNnp=false,seenAmbient=false;
    auto trim=[](std::string_view v){while(!v.empty()&&(v.front()==' '||v.front()=='\t'))v.remove_prefix(1);
        while(!v.empty()&&(v.back()==' '||v.back()=='\t'))v.remove_suffix(1);
        return v;};
    while(!text.empty()){
        const auto end=text.find('\n');auto line=text.substr(0,end);
        if(line.starts_with("NoNewPrivs:")){
            if(seenNnp||trim(line.substr(11))!="1")return false;
            seenNnp=true;
        }else if(line.starts_with("CapAmb:")){
            if(seenAmbient||trim(line.substr(7))!="0000000000000000")return false;
            seenAmbient=true;
        }
        if(end==text.npos)break;
        text.remove_prefix(end+1);
    }
    return seenNnp&&seenAmbient&&::prctl(PR_GET_NO_NEW_PRIVS,0,0,0,0)==1;
}
std::uint32_t uidArg(std::string_view text) {
    std::uint32_t n{};
    auto p=std::from_chars(text.data(),text.data()+text.size(),n);
    require(p.ec==std::errc{} && p.ptr==text.data()+text.size() && n && n!=UINT32_MAX,"nonzero numeric role UID");
    return n;
}
std::string identityText(const DevSubjectBinding& identity) {
    auto out=std::to_string(identity.uid)+" "+std::to_string(identity.gid)+" "+std::to_string(identity.supplementaryGroups.size());
    for(auto group:identity.supplementaryGroups)out+=" "+std::to_string(group);
    return out+"\n";
}
DevSubjectBinding identityParse(const std::string& text) {
    std::istringstream in(text);std::string uid,gid;std::size_t n{};
    require(bool(in>>uid>>gid>>n)&&n<=65536,"receiver identity format");
    DevSubjectBinding out{uidArg(uid),uidArg(gid),{}};
    for(std::size_t i=0;i<n;++i){std::string g;require(bool(in>>g)&&out.supplementaryGroups.insert(uidArg(g)).second,"receiver group");}
    std::string extra;require(!(in>>extra)&&identityText(out)==text,"canonical trusted receiver identity");return out;
}
// Public artifact files have exact expected owner, no write permission for
// reader/other roles, no links, and fixed bounds. Read with the same descriptor.
std::string ownedRead(const fs::path& p,std::uint32_t owner,std::size_t max=1024*1024) {
    const int fd=::open(p.c_str(),O_RDONLY|O_NOFOLLOW|O_CLOEXEC|O_NONBLOCK);
    require(fd>=0,"open controlled artifact "+p.string());
    struct Close {int fd;~Close(){::close(fd);}} guard{fd};
    struct stat before{},after{};
    require(::fstat(fd,&before)==0 && S_ISREG(before.st_mode) && before.st_nlink==1 &&
      before.st_uid==owner && !(before.st_mode&022) && (owner!=0 || !(before.st_mode&0222)) && before.st_size>=0 &&
      static_cast<std::uint64_t>(before.st_size)<=max,"controlled artifact owner/type/size");
    std::string bytes(static_cast<std::size_t>(before.st_size),'\0');std::size_t offset=0;
    while(offset<bytes.size()){
        auto n=::read(fd,bytes.data()+offset,bytes.size()-offset);
        if(n<0&&errno==EINTR)continue;
        require(n>0,"artifact short read");offset+=static_cast<std::size_t>(n);
    }
    char extra;require(::read(fd,&extra,1)==0 && ::fstat(fd,&after)==0 &&
     before.st_ino==after.st_ino && before.st_size==after.st_size &&
     before.st_mode==after.st_mode && before.st_uid==after.st_uid &&
     before.st_mtim.tv_sec==after.st_mtim.tv_sec && before.st_mtim.tv_nsec==after.st_mtim.tv_nsec &&
     before.st_ctim.tv_sec==after.st_ctim.tv_sec && before.st_ctim.tv_nsec==after.st_ctim.tv_nsec,"artifact changed");
    return bytes;
}
void publish(const fs::path& p,std::string_view bytes) {
    const int fd=::open(p.c_str(),O_WRONLY|O_CREAT|O_EXCL|O_NOFOLLOW|O_CLOEXEC,0444);
    require(fd>=0,"exclusive public artifact publication");
    std::size_t offset=0;bool ok=true;
    while(offset<bytes.size()){
        auto n=::write(fd,bytes.data()+offset,bytes.size()-offset);
        if(n<0&&errno==EINTR)continue;
        if(n<=0){ok=false;break;}offset+=static_cast<std::size_t>(n);
    }
    const int closed=::close(fd);require(ok&&closed==0,"artifact write");
}
void requireDir(const fs::path& p,std::uint32_t owner,bool writable=false) {
    Fd fd(p);struct stat st{};
    require(fd.value>=0&&::fstat(fd.value,&st)==0&&S_ISDIR(st.st_mode)&&st.st_uid==owner &&
        !(st.st_mode&022) && (writable || !(st.st_mode&0222)),"controlled directory "+p.string());
}
// Fixed order, length-prefixed public data only. No private key or arbitrary
// signing requests. Full canonical signed payload must equal expected bytes.
void frame(std::string& out,std::string_view field) {
    require(field.size()<=8192,"frame bound");auto n=static_cast<std::uint32_t>(field.size());
    for(int shift=24;shift>=0;shift-=8)out+=static_cast<char>((n>>shift)&255);
    out.append(field);
}
std::string byteString(const std::vector<unsigned char>& bytes) {
    return {reinterpret_cast<const char*>(bytes.data()),bytes.size()};
}
struct Frames {
    std::string bytes;std::size_t offset{};
    std::string next() {
        require(bytes.size()-offset>=4,"truncated frame");
        std::uint32_t n{};for(int i=0;i<4;++i)n=(n<<8)|static_cast<unsigned char>(bytes[offset++]);
        require(n<=8192&&n<=bytes.size()-offset,"frame length");
        auto out=bytes.substr(offset,n);offset+=n;return out;
    }
    void end(){require(offset==bytes.size(),"unexpected artifact fields");}
};
std::uint64_t utcField(std::string_view text) {
    std::uint64_t t{};auto p=std::from_chars(text.data(),text.data()+text.size(),t);
    require(p.ec==std::errc{}&&p.ptr==text.data()+text.size()&&t&&std::to_string(t)==text,"canonical time");
    return t;
}
bool verifyPublic(const std::string& pem,const std::vector<unsigned char>& payload,const std::vector<unsigned char>& signature) {
    std::unique_ptr<BIO,decltype(&BIO_free)> b(BIO_new_mem_buf(pem.data(),static_cast<int>(pem.size())),BIO_free);
    Key key(b?PEM_read_bio_PUBKEY(b.get(),nullptr,nullptr,nullptr):nullptr,EVP_PKEY_free);
    std::unique_ptr<EVP_MD_CTX,decltype(&EVP_MD_CTX_free)> ctx(EVP_MD_CTX_new(),EVP_MD_CTX_free);
    return key&&ctx&&EVP_DigestVerifyInit(ctx.get(),nullptr,EVP_sha256(),nullptr,key.get())==1 &&
      EVP_DigestVerify(ctx.get(),signature.data(),signature.size(),payload.data(),payload.size())==1;
}
std::vector<Package> packagesFor(const TrustedDefinitionProfile& p,const fs::path& repo,bool delta) {
    const auto base=repo/"assets/primitives/industrial-assets";
    auto load=[&](std::string path,std::string kind){return definition(path,kind,read(base/path));};
    auto old=load("components/component.industrial-pump.json","component");
    auto metric=load("components/component.industrial-metric-card.json","component");
    auto belt=load("components/component.industrial-belt-conveyor.json","component");
    auto motor=load("components/component.industrial-motor.json","component");
    auto oldKit=load("kits/kit.pump-station-monitoring.json","kit");
    auto conveyorKit=load("kits/kit.conveyor.monitoring-readonly.json","kit");
    auto pump=correctedPump(old), kit=correctedKit(oldKit);
    auto shared=makePackage(p,"pump-components",{pump,metric});
    auto dep=dependency(shared);auto bad=dep;bad.packageDigest=std::string(64,'0');
    // "fixture.missing" is the registered resource-missing negative case,
    // not an absent package. Use a genuinely distinct unregistered ID and
    // digest to test DependencyMissing rather than DependencyConflict.
    auto missing=dep;missing.packageId="fixture.unregistered-dependency";
    missing.packageDigest=sha("HUAYAN-QUALIFICATION-UNREGISTERED-DEPENDENCY/1");
    // Construct the full fixture catalog in memory, then independently prove
    // no absent ID/digest collides before selecting the minimal live subset.
    std::vector<Package> out{
      makePackage(p,"pump",{pump,metric,kit}),makePackage(p,"conveyor",{belt,motor,conveyorKit}),
      shared,makePackage(p,"pump-cross",{kit},{dep}),makePackage(p,"pump-old",{old,metric,oldKit}),
      makePackage(p,"bad-dep",{kit},{bad}),makePackage(p,"missing-dep",{kit},{missing}),
      makePackage(p,"bad-reference",{oldKit},{dep}),makePackage(p,"bad-license",{pump,metric,kit},{},"unknown-license")
    };
    for(auto name:{"tamper","missing","extra","symlink","hardlink","denied","dynamic-permission","dynamic-root"})
        out.push_back(makePackage(p,name,{pump,metric,kit}));
    const auto registered=std::find_if(out.begin(),out.end(),[&](const auto& pkg){return pkg.manifest.packageId==bad.packageId;});
    require(registered!=out.end()&&registered->manifest.packageDigest!=bad.packageDigest&&
            registered->manifest.sourceKind==bad.sourceKind&&registered->manifest.sourceId==bad.sourceId&&
            registered->manifest.packageVersion==bad.packageVersion,"actual conflicting dependency fixture is registered under same identity");
    require(std::any_of(out.begin(),out.end(),[](const auto& pkg){return pkg.name=="missing"&&pkg.manifest.packageId=="fixture.missing";}),
            "registered missing-resource negative remains separate");
    require(out.size()==17u,"exact full package catalog");
    require(std::none_of(out.begin(),out.end(),[&](const auto& pkg){
        return pkg.manifest.packageId==missing.packageId||pkg.manifest.packageDigest==missing.packageDigest;
    }),"unregistered dependency ID and digest absent from every full-catalog fixture");
    if(delta) std::erase_if(out,[](const auto& pkg){
        return pkg.name!="conveyor"&&pkg.name!="missing-dep"&&pkg.name!="dynamic-permission"&&pkg.name!="dynamic-root";
    });
    require(out.size()==(delta?4u:17u),"exact qualified package population");
    const auto missingPkg=std::find_if(out.begin(),out.end(),[](const auto& pkg){return pkg.name=="missing-dep";});
    require(missingPkg!=out.end()&&missingPkg->manifest.dependencies.size()==1&&
        missingPkg->manifest.dependencies.front().packageId==missing.packageId&&
        missingPkg->manifest.dependencies.front().packageDigest==missing.packageDigest,
        "actual absent dependency identity/digest present in strictly parsed manifest");
    return out;
}
OriginBinding originRecord(const Package& pkg,std::uint64_t timestamp) {
    const auto& m=pkg.manifest;OriginBinding o;
    o.originId="origin."+pkg.name;o.issuerKeyId="key.origin";o.trustDomain="DEV";
    o.sourceKind=m.sourceKind;o.sourceId=m.sourceId;o.packageId=m.packageId;o.packageVersion=m.packageVersion;
    o.rawManifestDigest=m.rawManifestDigest;o.packageDigest=m.packageDigest;o.issuedAtUtcSeconds=timestamp;
    return o;
}
struct PublishedOrigin {
    std::string publicPem;std::uint64_t timestamp{};std::map<std::string,OriginBinding> records;
};
PublishedOrigin loadOrigin(const fs::path& root,const TrustedDefinitionProfile& p,
        const std::vector<Package>& packages,std::uint32_t expectedOrigin) {
    Frames f{ownedRead(root/"origin/origin.bin",0)};
    require(f.next()=="HUAYAN-QUALIFICATION-ORIGIN/1"&&f.next()==*definitionProfileDigest(p)&&
        uidArg(f.next())==expectedOrigin,"origin artifact/profile/role identity");
    PublishedOrigin out;out.publicPem=f.next();out.timestamp=utcField(f.next());
    for(const auto& pkg:packages){
        auto o=originRecord(pkg,out.timestamp);auto payload=canonicalOriginPayload(o);
        require(payload&&f.next()==byteString(*payload),"origin typed payload mismatch");
        auto sig=f.next();o.signature.assign(sig.begin(),sig.end());
        require(o.signature.size()<=72&&verifyPublic(out.publicPem,*payload,o.signature),"independent origin signature");
        out.records.emplace(o.originId,std::move(o));
    }
    f.end();return out;
}
DevPhysicalPreflightContext::Roots actualRoots(const fs::path& source,
        const std::vector<Package>& packages,std::map<std::string,std::string>& identities) {
    Fd parent(source);require(parent.value>=0,"source parent");
    DevPhysicalPreflightContext::Roots roots;
    for(const auto& pkg:packages){
        Fd pinned(source/pkg.name);require(pinned.value>=0,"pinned source directory");
        auto reg=PhysicalRootRegistration::create(parent.value,pkg.name,pinned.value,pkg.manifest.sourceId);
        require(bool(reg),"registered source capability");
        auto identity=physicalRootRegistrationDigest(reg->parentFd(),reg->name(),reg->pinnedRootFd());
        require(identity.has_value(),"actual filesystem registration identity");
        identities.emplace(pkg.rootId,*identity);roots.emplace(pkg.rootId,std::move(reg));
        require(ownedRead(source/pkg.name/"asset-package.manifest.json",0,256*1024)==pkg.raw,"actual immutable manifest matches independently constructed source");
    }
    return roots;
}
void prepare(const fs::path& root,const std::vector<Package>& packages,bool delta) {
    const auto source=root/"sources";
    for(const auto& pkg:packages)materialize(source/pkg.name,pkg);
    const auto dynamic=std::find_if(packages.begin(),packages.end(),[](const auto& pkg){return pkg.name=="dynamic-root";});
    require(dynamic!=packages.end(),"dynamic registered root fixture");
    // Separate directory inode with the exact same manifest/content. It is
    // deliberately never registered nor granted an independent authority.
    materialize(source/"dynamic-root-replacement",*dynamic);
    if(delta)return;
    const std::string relative="components/component.industrial-pump.json";
    auto file=source/"tamper"/relative;auto bytes=read(file);bytes[0]^=1;write(file,bytes);
    fs::remove(source/"missing"/relative);
    write(source/"extra/extra.json","{}");
    file=source/"symlink"/relative;fs::remove(file);fs::create_symlink("../../pump/"+relative,file);
    file=source/"hardlink"/relative;fs::remove(file);
    auto duplicate=source/"hardlink-target";write(duplicate,read(source/"pump"/relative));
    fs::create_hard_link(duplicate,file);
}
void readonlyProbe(const fs::path& p) {
    auto file=p/".qualification-write-probe";
    const int fd=::open(file.c_str(),O_WRONLY|O_CREAT|O_EXCL|O_NOFOLLOW|O_CLOEXEC,0600);
    const int error=errno;
    if(fd>=0){::close(fd);::unlink(file.c_str());require(false,"reader could write registered source/issuer directory");}
    require(error==EACCES||error==EPERM||error==EROFS,"real reader write denial, not missing path");
}
void liveReader(const fs::path& root,const TrustedDefinitionProfile& p,const std::vector<Package>& packages,
        const DevSubjectBinding& subject,std::uint32_t originUid,std::uint32_t grantUid,bool delta) {
    const auto origin=loadOrigin(root,p,packages,originUid);
    std::map<std::string,std::string> identities;
    auto roots=actualRoots(root/"sources",packages,identities);
    Frames f{ownedRead(root/"grant/grant.bin",0)};
    require(f.next()=="HUAYAN-QUALIFICATION-GRANT/1" && f.next()==*definitionProfileDigest(p) &&
      f.next()==sha(origin.publicPem)&&uidArg(f.next())==grantUid,"grant origin/profile/role binding");
    const auto grantPub=f.next();const auto timestamp=utcField(f.next());
    auto config=configForPublic(p,subject,origin.publicPem,grantPub,timestamp,packages,identities);
    require(f.next()==config->policyRevisionDigest,"actual root/subject/profile policy generation");
    config->origins=origin.records;
    for(auto& [id,g]:config->grants){(void)id;g.issuedAtUtcSeconds=timestamp;}
    for(const auto& pkg:packages){
        auto& g=config->grants.at(pkg.grantId);auto payload=canonicalReadGrantPayload(g);
        require(payload&&f.next()==byteString(*payload),"grant typed binding");
        auto sig=f.next();g.signature.assign(sig.begin(),sig.end());require(g.signature.size()<=72,"grant DER bound");
    }
    f.end();
    readonlyProbe(root/"sources");readonlyProbe(root/"origin");readonlyProbe(root/"grant");
    for(const auto& pkg:packages)readonlyProbe(root/"sources"/pkg.name);
    auto provider=std::make_shared<Policy>();provider->config=config;
    auto ctx=std::make_shared<const DevPhysicalPreflightContext>(provider,p,std::move(roots));
    const auto record=root/"reader/repository", project=root/"reader/project";
    fs::create_directory(record);fs::create_directory(project);write(project/"sentinel.hy","unchanged project");
    auto svc=service(record,ctx);auto sourceBefore=snapshot(root/"sources"),projectBefore=snapshot(project),recordsBefore=snapshot(record);
    auto invoke=[&](std::string_view id){auto result=svc->preflightPhysicalAssetPackage(id);
        check(snapshot(root/"sources")==sourceBefore&&snapshot(project)==projectBefore&&snapshot(record)==recordsBefore,"source/project/repository unchanged");
        return result;};
    const std::vector<std::string_view> positives=delta
      ?std::vector<std::string_view>{"conveyor","dynamic-permission","dynamic-root"}
      :std::vector<std::string_view>{"pump","conveyor","pump-cross","dynamic-permission","dynamic-root"};
    for(auto name:positives){
        auto r=invoke("grant."+std::string(name));
        check(r.status==S::QualifiedDev&&r.error==E::None&&r.snapshot&&r.snapshot->rootPackageId=="fixture."+std::string(name)&&
              r.snapshot->packages.size()==(name==std::string_view("pump-cross")?2u:1u),"independent DEV physical "+std::string(name));
        if(r.snapshot)for(const auto& frozen:r.snapshot->packages){
            const auto it=std::find_if(packages.begin(),packages.end(),[&](const auto& pkg){return pkg.manifest.packageId==frozen.manifest.packageId;});
            bool exact=it!=packages.end()&&it->raw==frozen.rawManifest&&it->definitions.size()==frozen.resources.size();
            if(it!=packages.end())for(const auto& item:frozen.resources){
                const auto d=std::find_if(it->definitions.begin(),it->definitions.end(),[&](const auto& x){return x.resource.path==item.declaration.path;});
                exact &= d!=it->definitions.end()&&d->bytes==item.bytes&&verifyPhysicalResourceBytes(item.declaration,item.bytes)==PhysicalManifestError::None;
            }check(exact,"frozen exact original bytes");
        }
    }
    if(delta) {
        check(rejected(invoke("grant.missing-dep"),E::DependencyMissing),
              "independent absent dependency (unregistered ID and digest)");
    }else {
        const std::map<std::string,E> failures{{"pump-old",E::SchemaInvalid},{"bad-dep",E::DependencyConflict},
          {"missing-dep",E::DependencyMissing},{"bad-reference",E::DependencyConflict},{"bad-license",E::LicenseDenied},
          {"tamper",E::ContentMismatch},{"missing",E::ResourceMissing},{"extra",E::ResourceExtra},
          {"symlink",E::PathUnsafe},{"hardlink",E::PathUnsafe},{"denied",E::AccessDenied}};
        for(const auto& [name,error]:failures)check(rejected(invoke("grant."+name),error),"independent negative "+name);
        check(rejected(invoke("unknown.grant"),E::AccessDenied),"unknown opaque grant");
        auto revoked=std::make_shared<DevTrustConfig>(*config);revoked->revokedGrants.insert("grant.pump");
        provider->config=revoked;check(rejected(invoke("grant.pump"),E::AuthorityRevoked),"explicit revoked grant denied");
        provider->config=config;
    }

    // Cross-call, same-service/same-pinned-context revalidation, not a claim
    // about concurrent mid-read races or atomic namespace snapshots.
    require(checks==passed,"static phase failed; no dynamic mutation allowed");
    const auto source=root/"sources";
    const auto deniedPath=source/"dynamic-permission/components/component.industrial-pump.json";
    const auto oldPath=source/"dynamic-root";
    const auto replacementPath=source/"dynamic-root-replacement";
    auto statPath=[](const fs::path& path) {
        struct stat st{};
        require(::lstat(path.c_str(),&st)==0,"actual dynamic path stat");
        return st;
    };
    const auto beforeFile=statPath(deniedPath);
    const auto beforeRoot=statPath(oldPath), beforeReplacement=statPath(replacementPath);
    require(S_ISREG(beforeFile.st_mode) && beforeFile.st_uid==0 && (beforeFile.st_mode&0444)==0444 &&
        S_ISDIR(beforeRoot.st_mode) && S_ISDIR(beforeReplacement.st_mode) &&
        beforeRoot.st_uid==0 && beforeReplacement.st_uid==0 &&
        beforeRoot.st_dev==beforeReplacement.st_dev && beforeRoot.st_ino!=beforeReplacement.st_ino,
        "actual original and replacement registration inode evidence");
    require(sourceBefore==snapshot(source),"pre-dynamic source unchanged");
    const std::string marker="HUAYAN-QUALIFICATION-DYNAMIC/1\n"+config->policyRevisionDigest+"\n";
    std::cout<<"STATIC_QUALIFICATION_PASS "<<passed<<"/"<<checks<<std::endl;
    publish(root/"reader/dynamic-ready",marker);
    const auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(30);
    const auto applied=root/"dynamic-applied";
    for(;;) {
        struct stat st{};
        if(::lstat(applied.c_str(),&st)==0) {
            // Root assembler's O_EXCL publication can become visible before
            // all bytes are written; accept only the exact final length.
            require(S_ISREG(st.st_mode)&&st.st_uid==0&&st.st_nlink==1&&!(st.st_mode&0222),
                "root-owned dynamic phase marker");
            if(st.st_size==static_cast<off_t>(marker.size())) {
                require(ownedRead(applied,0,256)==marker,"dynamic marker generation mismatch");
                break;
            }
            require(st.st_size>=0&&st.st_size<static_cast<off_t>(marker.size()),"dynamic marker length");
        } else require(errno==ENOENT,"dynamic marker stat");
        require(std::chrono::steady_clock::now()<deadline,"NOT VERIFIED dynamic assembler timeout");
        std::this_thread::sleep_for(std::chrono::milliseconds(25));
    }
    const auto afterFile=statPath(deniedPath);
    const auto afterRoot=statPath(oldPath), afterReplacement=statPath(replacementPath);
    check(afterFile.st_dev==beforeFile.st_dev && afterFile.st_ino==beforeFile.st_ino &&
          afterFile.st_uid==0 && S_ISREG(afterFile.st_mode) && (afterFile.st_mode&0777)==0,
          "actual same resource permission revoked by independent assembler");
    check(afterRoot.st_dev==beforeReplacement.st_dev && afterRoot.st_ino==beforeReplacement.st_ino &&
          afterReplacement.st_dev==beforeRoot.st_dev && afterReplacement.st_ino==beforeRoot.st_ino,
          "actual independent root inode exchange");
    const auto fileFd=::open(deniedPath.c_str(),O_RDONLY|O_NOFOLLOW|O_CLOEXEC);
    const auto openError=errno;if(fileFd>=0)::close(fileFd);
    check(fileFd<0&&(openError==EACCES||openError==EPERM),"actual revoked VFS access denied");
    auto expectedAfter=sourceBefore;
    const auto targetKey=std::string("dynamic-permission/components/component.industrial-pump.json");
    require(expectedAfter.contains(targetKey),"dynamic resource snapshot key");
    expectedAfter[targetKey]="0:unreadable";
    auto afterSource=snapshot(source);
    check(afterSource==expectedAfter,"only explicitly allowed source mode/readability delta; exchanged roots identical bytes");
    // From here the authorized source alteration is the new baseline.
    // Every same-service call remains side-effect free; project and repository
    // must stay byte-identical to their original pre-alteration baseline.
    sourceBefore=afterSource;
    check(rejected(invoke("grant.dynamic-permission"),E::AccessDenied),"same pinned context rejects revoked permission with no snapshot");
    check(rejected(invoke("grant.dynamic-root"),E::SourceUnverified),"same pinned context rejects replaced registered root with no snapshot");
    const std::vector<std::string_view> controls=delta
      ?std::vector<std::string_view>{"conveyor"}:std::vector<std::string_view>{"pump","conveyor"};
    for(auto name:controls){
        const auto control=invoke("grant."+std::string(name));
        check(control.status==S::QualifiedDev&&control.error==E::None&&control.snapshot&&
            control.snapshot->rootPackageId=="fixture."+std::string(name),"unaffected control "+std::string(name));
    }
    check(snapshot(project)==projectBefore&&snapshot(record)==recordsBefore,
          "original project/repository unchanged throughout both phases");
    require(checks==passed,"dynamic qualification failed");
    std::cout<<"DYNAMIC_QUALIFICATION_PASS "<<passed<<"/"<<checks<<std::endl;
}
} // namespace
#endif
int main(int argc,char** argv) {
#ifdef __linux__
    try {
        require(argc==6,"role fixture-root origin-uid grant-uid reader-uid");
        std::string role=argv[1];const fs::path root=argv[2];
        const bool delta=role.ends_with("-delta");
        if(delta) {
            role.resize(role.size()-6);
            require(role=="prepare"||role=="origin"||role=="grant"||role=="reader","unknown delta role");
        }
        const auto originUid=uidArg(argv[3]),grantUid=uidArg(argv[4]),readerUid=uidArg(argv[5]);
        require(originUid!=grantUid&&originUid!=readerUid&&grantUid!=readerUid,"three distinct real role UIDs");
        auto subject=currentDevSubject();
        require(subject.has_value(),"NOT VERIFIED actual nonprivileged initial identity");
        require(constrainedRole(),"NOT VERIFIED actual role NoNewPrivs/ambient capability constraints");
        require(subject->uid==originUid||subject->uid==grantUid||subject->uid==readerUid,"unexpected actual role uid");
        if(role=="describe"){std::cout<<identityText(*subject);return 0;}
        requireDir(root,0,true);
        require(eligibleFs(root),"NOT VERIFIED actual ext4/nodev qualification fixture");
        const fs::path repo=root/"repo";
        requireDir(repo,0);
        for(auto name:{"LICENSE","resources.qrc","schemas/assets/component.schema.json","schemas/assets/kit.schema.json","schemas/assets/template.schema.json"})
            (void)ownedRead(repo/name,0);
        for(const auto& member:registry)(void)ownedRead(repo/member.path,0);
        for(auto name:{"components/component.industrial-pump.json","components/component.industrial-metric-card.json",
                       "components/component.industrial-belt-conveyor.json","components/component.industrial-motor.json",
                       "kits/kit.pump-station-monitoring.json","kits/kit.conveyor.monitoring-readonly.json"})
            (void)ownedRead(repo/"assets/primitives/industrial-assets"/name,0);
        const auto evidence=env("HUAYAN_PHYSICAL_QRC_EVIDENCE"),artifact=env("HUAYAN_PHYSICAL_QRC_ARTIFACT");
        require(!evidence.empty()&&!artifact.empty(),"independent compiled artifact/evidence required");
        (void)ownedRead(evidence,0);(void)ownedRead(artifact,0,64*1024*1024);
        bool actual=false;const auto profile=profileFor(repo,actual,true);
        require(actual&&checks==passed&&definitionProfileDigest(profile).has_value(),"NOT VERIFIED actual compiled registry/schema/license evidence");
        const auto packages=packagesFor(profile,repo,delta);
        if(role=="prepare"){
            require(subject->uid==originUid,"actual prepare issuer");requireDir(root/"sources",originUid,true);
            prepare(root,packages,delta);std::cout<<"PREPARED "<<packages.size()<<" package roots\n";return 0;
        }
        requireDir(root/"sources",0);
        for(const auto& pkg:packages)requireDir(root/"sources"/pkg.name,0);
        requireDir(root/"sources/dynamic-root-replacement",0);
        const auto receiver=identityParse(ownedRead(root/"receiver.identity",0,8192));
        require(receiver.uid==readerUid,"independent receiver identity");
        if(role=="origin"){
            require(subject->uid==originUid,"actual origin issuer");
            requireDir(root/"origin",originUid,true);requireDir(root/"grant",grantUid,true);
            auto key=makeKey();const auto timestamp=nowUtc();std::string output;
            frame(output,"HUAYAN-QUALIFICATION-ORIGIN/1");frame(output,*definitionProfileDigest(profile));
            frame(output,std::to_string(subject->uid));frame(output,pub(key.get()));frame(output,std::to_string(timestamp));
            for(const auto& pkg:packages){
                require(ownedRead(root/"sources"/pkg.name/"asset-package.manifest.json",0)==pkg.raw,"issuer actual frozen manifest");
                // Intentionally adversarial fixtures retain the expected manifest
                // and are signed only to exercise fail-closed reader behavior.
                // This is test injection, not legitimate issuance of bad data.
                if(pkg.name=="pump"||pkg.name=="conveyor"||pkg.name=="pump-components"||pkg.name=="pump-cross"||
                   pkg.name=="dynamic-permission"||pkg.name=="dynamic-root")
                    for(const auto& d:pkg.definitions)require(ownedRead(root/"sources"/pkg.name/d.resource.path,0)==d.bytes,"issuer exact real resource bytes");
                auto o=originRecord(pkg,timestamp);auto payload=canonicalOriginPayload(o);
                frame(output,byteString(*payload));frame(output,byteString(sign(key.get(),payload)));
            }
            publish(root/"origin/origin.bin",output);std::cout<<"ORIGIN signed uid="<<subject->uid<<" count="<<packages.size()<<"\n";
        } else if(role=="grant"){
            require(subject->uid==grantUid,"actual grant issuer");
            requireDir(root/"origin",0);requireDir(root/"grant",grantUid,true);
            const auto origin=loadOrigin(root,profile,packages,originUid);
            std::map<std::string,std::string> identities;auto roots=actualRoots(root/"sources",packages,identities);(void)roots;
            auto key=makeKey();const auto grantPub=pub(key.get());const auto timestamp=nowUtc();
            auto config=configForPublic(profile,receiver,origin.publicPem,grantPub,timestamp,packages,identities);
            config->origins=origin.records;std::string output;
            frame(output,"HUAYAN-QUALIFICATION-GRANT/1");frame(output,*definitionProfileDigest(profile));frame(output,sha(origin.publicPem));
            frame(output,std::to_string(subject->uid));frame(output,grantPub);frame(output,std::to_string(timestamp));frame(output,config->policyRevisionDigest);
            for(const auto& pkg:packages){auto& g=config->grants.at(pkg.grantId);auto payload=canonicalReadGrantPayload(g);
                frame(output,byteString(*payload));frame(output,byteString(sign(key.get(),payload)));}
            publish(root/"grant/grant.bin",output);std::cout<<"GRANT signed uid="<<subject->uid<<" receiver="<<receiver.uid<<" count="<<packages.size()<<"\n";
        } else if(role=="reader"){
            require(*subject==receiver,"actual reader identity differs from trusted registration");
            requireDir(root/"origin",0);requireDir(root/"grant",0);
            requireDir(root/"reader",readerUid,true);
            liveReader(root,profile,packages,*subject,originUid,grantUid,delta);
            std::cout<<(delta?"QUALIFICATION_DELTA=":"QUALIFICATION_FIXTURE=")<<(checks==passed?"PASS":"FAIL")<<" "<<passed<<"/"<<checks<<"\n";
            return checks==passed?0:1;
        } else require(false,"unknown role");
        return 0;
    }catch(const std::exception& e){std::cerr<<"NOT VERIFIED/FAIL "<<e.what()<<'\n';return 2;}
#else
    (void)argc;(void)argv;std::cerr<<"NOT VERIFIED Linux independent qualification only\n";return 2;
#endif
}

#include "hyphysicalmanifest.h"

#include <rapidjson/document.h>
#include <rapidjson/reader.h>
#include <rapidjson/memorystream.h>
#include <openssl/evp.h>

#include <algorithm>
#include <array>
#include <charconv>
#include <initializer_list>
#include <set>
#include <tuple>
#include <utility>

namespace huayan::service::engineeringasset {
namespace {
using Error = PhysicalManifestError;
using J = rapidjson::Value;
constexpr std::uint64_t MiB = 1024 * 1024;
constexpr std::size_t manifestLimit = 256 * 1024;
constexpr std::string_view versionId = "huayan.asset-package.physical/v1";

bool lowerDigit(char c) { return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'); }
bool digit(char c) { return c >= '0' && c <= '9'; }
bool id(std::string_view s) {
    return !s.empty() && s.size() <= 128 && lowerDigit(s.front()) &&
        std::all_of(s.begin(), s.end(), [](char c){ return lowerDigit(c)||c=='.'||c=='_'||c=='-'; });
}
bool license(std::string_view s) {
    const auto alnum = [](char c) { return lowerDigit(c)||(c>='A'&&c<='Z'); };
    return !s.empty() && s.size() <= 64 && alnum(s.front()) &&
        std::all_of(s.begin(),s.end(),[&](char c){return alnum(c)||c=='.'||c=='+'||c=='-';});
}
bool hexDigest(std::string_view s) {
    return s.size()==64 && std::all_of(s.begin(),s.end(),[](char c){return digit(c)||(c>='a'&&c<='f');});
}
bool uintLex(std::string_view s, std::uint64_t& v) {
    if(s.empty() || (s.size()>1 && s.front()=='0') ||
       !std::all_of(s.begin(),s.end(),digit)) return false;
    auto result=std::from_chars(s.data(),s.data()+s.size(),v);
    return result.ec==std::errc{} && result.ptr==s.data()+s.size();
}
bool version(std::string_view s) {
    for(int i=0;i<3;++i) {
        auto p=s.find('.');
        if ((i<2 && p==s.npos)||(i==2 && p!=s.npos)) return false;
        std::uint64_t n{};
        if(!uintLex(s.substr(0,p),n)||n>2147483647u) return false;
        if(i<2)s.remove_prefix(p+1);
    }
    return true;
}
bool oneOf(std::string_view s, std::initializer_list<std::string_view> names) {
    return std::find(names.begin(),names.end(),s)!=names.end();
}
bool source(std::string_view s){return oneOf(s,{"installation","organization","local"});}
std::optional<std::string> sha(std::string_view bytes) {
    std::array<unsigned char,EVP_MAX_MD_SIZE> value{};
    unsigned size{};
    if(EVP_Digest(bytes.data(),bytes.size(),value.data(),&size,EVP_sha256(),nullptr)!=1 || size!=32)
        return std::nullopt;
    constexpr char hex[]="0123456789abcdef";
    std::string result;
    for(unsigned i=0;i<size;++i){result+=hex[value[i]>>4];result+=hex[value[i]&15];}
    return result;
}

// First pass preserves exact number lexemes and catches duplicate decoded keys,
// before DOM lookup can silently collapse them. Depth and string bounds apply to
// all JSON, including malformed/unknown properties.
template<bool ManifestNumbersOnly = true>
struct StrictScan : rapidjson::BaseReaderHandler<rapidjson::UTF8<>, StrictScan<ManifestNumbersOnly>> {
    Error error=Error::SchemaInvalid;
    std::vector<std::set<std::string>> keys;
    bool begin(){if(keys.size()==64){error=Error::ResourceLimit;return false;}keys.emplace_back();return true;}
    bool StartObject(){return begin();}
    bool StartArray(){return begin();}
    bool EndObject(rapidjson::SizeType){keys.pop_back();return true;}
    bool EndArray(rapidjson::SizeType){keys.pop_back();return true;}
    bool String(const char*,rapidjson::SizeType n,bool){
        if(n>64*1024){error=Error::ResourceLimit;return false;}return true;
    }
    bool Key(const char* p,rapidjson::SizeType n,bool){
        if(!String(p,n,false))return false;
        if(!keys.back().emplace(p,n).second){error=Error::DuplicateIdentity;return false;}
        return true;
    }
    bool RawNumber(const char* p,rapidjson::SizeType n,bool){
        if constexpr (!ManifestNumbersOnly) return true;
        std::uint64_t v{};return uintLex({p,n},v);
    }
    bool Null(){return !ManifestNumbersOnly;}
};

bool fields(const J& j,std::initializer_list<const char*> names) {
    return j.IsObject() && j.MemberCount()==names.size() &&
        std::all_of(names.begin(),names.end(),[&](auto n){return j.HasMember(n);});
}
bool get(const J& j,const char* key,std::string& out) {
    if(!j[key].IsString())return false;
    out.assign(j[key].GetString(),j[key].GetStringLength());return true;
}
bool getIdVersion(const J& j,const char* ik,const char* vk,std::string& i,std::string& v){
    return get(j,ik,i)&&id(i)&&get(j,vk,v)&&version(v);
}
unsigned kindLimit(std::string_view k){return k=="graphic"?8*MiB:MiB;}
bool typeUsage(const PhysicalResource& r){
    if(oneOf(r.kind,{"component","kit","template"}))
        return r.usageType=="definition"&&r.path.ends_with(".json");
    if(r.kind=="graphic")return r.usageType=="graphic-static"&&r.path.ends_with(".png");
    if(oneOf(r.kind,{"documentation","license"}))
        return r.usageType==r.kind&&(r.path.ends_with(".txt")||r.path.ends_with(".md"));
    return false;
}
void n(std::string& o,std::uint32_t x){for(int i=3;i>=0;--i)o.push_back(static_cast<char>((x>>(8*i))&255));}
void u(std::string& o,std::uint64_t x){for(int i=7;i>=0;--i)o.push_back(static_cast<char>((x>>(8*i))&255));}
void s(std::string& o,std::string_view x){n(o,static_cast<std::uint32_t>(x.size()));o+=x;}
void d(std::string& o,std::string_view x){
    auto nibble=[](char c){return digit(c)?c-'0':c-'a'+10;};
    for(std::size_t i=0;i<x.size();i+=2)o.push_back(static_cast<char>(nibble(x[i])*16+nibble(x[i+1])));
}
auto depKey(const PhysicalDependency& x){return std::tie(x.sourceKind,x.sourceId,x.packageId,x.packageVersion);}
std::string canonical(const ParsedPhysicalManifest& m) {
    std::string o="HUAYAN-ASSET-PHYSICAL-CONTENT-V1";o.push_back('\0');
    for(auto p:{&m.schemaVersion,&m.packageId,&m.packageVersion,&m.packageType,&m.sourceKind,
                &m.sourceId,&m.licenseId,&m.definitionProfile})s(o,*p);
    n(o,m.preflightVersion);d(o,m.componentSchema);d(o,m.kitSchema);d(o,m.templateSchema);
    std::vector<const PhysicalResource*> rr; for(auto& x:m.resources)rr.push_back(&x);
    std::sort(rr.begin(),rr.end(),[](auto a,auto b){return a->path<b->path;});
    n(o,static_cast<std::uint32_t>(rr.size()));
    for(auto r:rr){for(auto p:{&r->path,&r->kind,&r->id,&r->version,&r->usageType})s(o,*p);u(o,r->bytes);d(o,r->sha256);}
    std::vector<const PhysicalDependency*> dd;for(auto& x:m.dependencies)dd.push_back(&x);
    std::sort(dd.begin(),dd.end(),[](auto a,auto b){return depKey(*a)<depKey(*b);});
    n(o,static_cast<std::uint32_t>(dd.size()));
    for(auto x:dd){for(auto p:{&x->sourceKind,&x->sourceId,&x->packageId,&x->packageVersion})s(o,*p);d(o,x->packageDigest);}
    return o;
}
} // namespace

std::string_view physicalManifestErrorCode(Error e) noexcept {
    switch(e){
        case Error::None:return "NONE";
        case Error::FormatUnsupported:return "FORMAT_UNSUPPORTED";
        case Error::SchemaInvalid:return "SCHEMA_INVALID";
        case Error::ResourceLimit:return "RESOURCE_LIMIT";
        case Error::PathUnsafe:return "PATH_UNSAFE";
        case Error::DuplicateIdentity:return "DUPLICATE_IDENTITY";
        case Error::ContentMismatch:return "CONTENT_MISMATCH";
        case Error::IoFailure:return "IO_FAILURE";
    }
    return "SCHEMA_INVALID";
}
bool isPhysicalResourcePath(std::string_view p) noexcept {
    if(p.empty()||p.size()>240||(p=="asset-package.manifest.json"||p.starts_with("asset-package.manifest.json/")))return false;
    unsigned depth=0;
    for(;;){
        auto i=p.find('/'); auto a=p.substr(0,i);
        if(++depth>8||a.empty()||a.size()>64||!lowerDigit(a.front())||a.back()=='.'||
           !std::all_of(a.begin(),a.end(),[](char c){return lowerDigit(c)||c=='.'||c=='_'||c=='-';}))return false;
        auto base=a.substr(0,a.find('.'));
        if(oneOf(base,{"con","prn","aux","nul","clock$"})||
          (base.size()==4&&(base.starts_with("com")||base.starts_with("lpt"))&&digit(base[3])))return false;
        if(i==p.npos)return true;
        p.remove_prefix(i+1);
    }
}
PhysicalManifestParseResult parsePhysicalManifest(std::string_view bytes){
    auto reject=[](Error e){return PhysicalManifestParseResult{e,std::nullopt};};
    if(bytes.size()>manifestLimit)return reject(Error::ResourceLimit);
    if(bytes.empty()||bytes.starts_with("\xef\xbb\xbf")||bytes.find('\0')!=bytes.npos)return reject(Error::SchemaInvalid);
    rapidjson::MemoryStream input(bytes.data(),bytes.size());StrictScan<> strict;
    rapidjson::Reader reader;
    if(!reader.Parse<rapidjson::kParseValidateEncodingFlag|rapidjson::kParseNumbersAsStringsFlag>(input,strict))
        return reject(strict.error);
    rapidjson::Document j;j.Parse<rapidjson::kParseValidateEncodingFlag>(bytes.data(),bytes.size());
    if(j.HasParseError()||!fields(j,{"schemaVersion","packageId","packageVersion","packageType","sourceKind",
             "sourceId","licenseId","compatibility","resources","dependencies"}))return reject(Error::SchemaInvalid);
    ParsedPhysicalManifest m;
    if(!get(j,"schemaVersion",m.schemaVersion))return reject(Error::SchemaInvalid);
    if(m.schemaVersion!=versionId)return reject(Error::FormatUnsupported);
    if(!getIdVersion(j,"packageId","packageVersion",m.packageId,m.packageVersion)||
       !get(j,"packageType",m.packageType)||!oneOf(m.packageType,{"asset-package","device-kit","industry-template"})||
       !get(j,"sourceKind",m.sourceKind)||!source(m.sourceKind)||!get(j,"sourceId",m.sourceId)||!id(m.sourceId)||
       !get(j,"licenseId",m.licenseId)||!license(m.licenseId))return reject(Error::SchemaInvalid);
    const J& c=j["compatibility"];
    if(!fields(c,{"definitionProfile","preflightVersion","schemas"})||!get(c,"definitionProfile",m.definitionProfile)||
       !c["preflightVersion"].IsUint())return reject(Error::SchemaInvalid);
    m.preflightVersion=c["preflightVersion"].GetUint();
    if(m.definitionProfile!="huayan.assets.definitions/1"||m.preflightVersion!=1)return reject(Error::FormatUnsupported);
    const J& schemas=c["schemas"];
    if(!fields(schemas,{"component","kit","template"})||!get(schemas,"component",m.componentSchema)||
       !get(schemas,"kit",m.kitSchema)||!get(schemas,"template",m.templateSchema)||
       !hexDigest(m.componentSchema)||!hexDigest(m.kitSchema)||!hexDigest(m.templateSchema))
       return reject(Error::SchemaInvalid);
    const J& resources=j["resources"];const J& dependencies=j["dependencies"];
    if(!resources.IsArray()||resources.Empty()||!dependencies.IsArray())return reject(Error::SchemaInvalid);
    if(resources.Size()>512||dependencies.Size()>16)return reject(Error::ResourceLimit);
    std::set<std::string> paths,ids;
    std::uint64_t total=bytes.size();
    for(const J& v:resources.GetArray()){
        PhysicalResource r;
        if(!fields(v,{"path","kind","id","version","usageType","bytes","sha256"})||!get(v,"path",r.path)||
           !get(v,"kind",r.kind)||!getIdVersion(v,"id","version",r.id,r.version)||
           !get(v,"usageType",r.usageType)||!get(v,"sha256",r.sha256)||!hexDigest(r.sha256)||!v["bytes"].IsUint64())
            return reject(Error::SchemaInvalid);
        if(!isPhysicalResourcePath(r.path))return reject(Error::PathUnsafe);
        if(!typeUsage(r))return reject(Error::FormatUnsupported);
        r.bytes=v["bytes"].GetUint64();
        if(r.bytes>kindLimit(r.kind)||r.bytes>64*MiB-total)return reject(Error::ResourceLimit);
        total+=r.bytes;
        if(!paths.insert(r.path).second||!ids.insert(r.id).second)return reject(Error::DuplicateIdentity);
        m.resources.push_back(std::move(r));
    }
    // A declared file cannot simultaneously be an ancestor directory of another
    // resource, even before opening an actual root.
    for(const auto& path:paths){
        for(auto slash=path.find('/');slash!=path.npos;slash=path.find('/',slash+1))
            if(paths.contains(path.substr(0,slash)))return reject(Error::PathUnsafe);
    }
    std::set<std::tuple<std::string,std::string,std::string,std::string>> deps;
    for(const J& v:dependencies.GetArray()){
        PhysicalDependency x;
        if(!fields(v,{"sourceKind","sourceId","packageId","packageVersion","packageDigest"})||
           !get(v,"sourceKind",x.sourceKind)||!source(x.sourceKind)||!get(v,"sourceId",x.sourceId)||!id(x.sourceId)||
           !getIdVersion(v,"packageId","packageVersion",x.packageId,x.packageVersion)||
           !get(v,"packageDigest",x.packageDigest)||!hexDigest(x.packageDigest))return reject(Error::SchemaInvalid);
        if(!deps.insert(depKey(x)).second)return reject(Error::DuplicateIdentity);
        m.dependencies.push_back(std::move(x));
    }
    auto raw=sha(bytes);auto digest=sha(canonical(m));
    if(!raw||!digest)return reject(Error::IoFailure);
    m.rawManifestDigest=std::move(*raw);m.packageDigest=std::move(*digest);
    return {Error::None,std::move(m)};
}
PhysicalManifestError verifyPhysicalResourceBytes(const PhysicalResource& r,std::string_view bytes) {
    if(!isPhysicalResourcePath(r.path))return Error::PathUnsafe;
    if(!typeUsage(r))return Error::FormatUnsupported;
    if(!hexDigest(r.sha256))return Error::SchemaInvalid;
    if(r.bytes>kindLimit(r.kind)||bytes.size()>kindLimit(r.kind))return Error::ResourceLimit;
    if(r.bytes!=bytes.size())return Error::ContentMismatch;
    auto digest=sha(bytes);if(!digest)return Error::IoFailure;
    return *digest==r.sha256?Error::None:Error::ContentMismatch;
}
ComponentPropertyTypeResult preflightComponentPropertyTypes(
    const PhysicalResource& r, std::string_view bytes, ComponentSourceProof source) {
    using Result = ComponentPropertyTypeResult;
    if (r.kind != "component" || verifyPhysicalResourceBytes(r, bytes) != Error::None)
        return Result::PhysicalResourceRejected;
    if (bytes.empty() || bytes.starts_with("\xef\xbb\xbf") || bytes.find('\0') != bytes.npos)
        return Result::InvalidJson;
    // The manifest's integer-only and non-null policy is deliberately not
    // inherited by arbitrary component default values.
    rapidjson::MemoryStream input(bytes.data(), bytes.size());
    StrictScan<false> scan;
    rapidjson::Reader reader;
    if (!reader.Parse<rapidjson::kParseValidateEncodingFlag |
                      rapidjson::kParseNumbersAsStringsFlag>(input, scan))
        return Result::InvalidJson;
    rapidjson::Document j;
    j.Parse<rapidjson::kParseValidateEncodingFlag>(bytes.data(), bytes.size());
    if (j.HasParseError() || !j.IsObject()) return Result::InvalidJson;
    std::string componentId, componentVersion;
    if (!j.HasMember("id") || !j.HasMember("version") ||
        !getIdVersion(j, "id", "version", componentId, componentVersion) ||
        componentId != r.id || componentVersion != r.version)
        return Result::IdentityMismatch;

    bool invalidType = false;
    for (const char* category : {"editableProperties", "bindableProperties"}) {
        if (!j.HasMember(category)) continue; // optional in component schema
        if (!j[category].IsArray()) return Result::InvalidPropertyDefinition;
        for (const auto& property : j[category].GetArray()) {
            if (!property.IsObject() || !property.HasMember("valueType") ||
                !property["valueType"].IsString())
                return Result::InvalidPropertyDefinition;
            const auto& t = property["valueType"];
            if (!oneOf({t.GetString(), t.GetStringLength()},
                       {"bool", "int64", "double", "string", "enum", "color", "tagRef"}))
                invalidType = true;
        }
    }
    if (!invalidType) return Result::Pass;
    // Exact historical bytes only, never an alias for int and never accepted.
    if (source == ComponentSourceProof::VerifiedPinnedBuiltin &&
        r.path == "components/component.industrial-pump.json" &&
        r.id == "component.industrial.pump" && r.version == "0.1.0" &&
        r.bytes == 2017 &&
        r.sha256 == "b1b77e42bf5d115c3b3d5bed8e2afe62d4f011c039b7e609532c0cf705abf57b")
        return Result::LegacyBuiltinPumpNeedsMigration;
    return Result::UnsupportedValueType;
}
} // namespace huayan::service::engineeringasset

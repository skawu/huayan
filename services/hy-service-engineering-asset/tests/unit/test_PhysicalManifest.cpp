#include "hyphysicalmanifest.h"
#include <rapidjson/document.h>
#include <rapidjson/writer.h>
#include <rapidjson/stringbuffer.h>
#include <algorithm>
#include <openssl/evp.h>
#include <array>
#include <filesystem>
#include <set>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <stdexcept>

using namespace huayan::service::engineeringasset;
using E=PhysicalManifestError;
namespace {
int total=0,passed=0;
void check(bool x,std::string_view what){++total;if(x)++passed;else std::cerr<<"FAIL "<<what<<'\n';}
std::string fixture=R"MANIFEST({"compatibility":{"definitionProfile":"huayan.assets.definitions/1","preflightVersion":1,"schemas":{"component":"5ee68a09d37b8e21b16c85e7326afa85ff893428ea780958ce13a2afdffdf420","kit":"19a2f4cb48a1f92c8eecd48dbd67de7fbe76fc9c7586b8ba74e8290cc1f0e0ee","template":"6eab6176f6210eb5691f7cbf9fb2baa09b34d4f9a5ab33c72b911701b64ad20f"}},"dependencies":[],"licenseId":"Apache-2.0","packageId":"fixture.huayan.pump-conveyor","packageType":"asset-package","packageVersion":"0.1.0","resources":[{"bytes":1153,"id":"component.industrial.belt-conveyor","kind":"component","path":"components/component.industrial-belt-conveyor.json","sha256":"cb0b12fb654e4416ed9ab98b5ce751cee69154d523f34986895e10082001d587","usageType":"definition","version":"0.1.0"},{"bytes":1134,"id":"component.industrial.metric-card","kind":"component","path":"components/component.industrial-metric-card.json","sha256":"cbee0f8ba68b311e0de8ca74771a2648d569884212506d777706fb8b4ba61c78","usageType":"definition","version":"0.1.0"},{"bytes":1242,"id":"component.industrial.motor","kind":"component","path":"components/component.industrial-motor.json","sha256":"bfc35f13e583c0e0a076686923044ec21fb7f7ee8e38d9c985a58026f1a928e5","usageType":"definition","version":"0.1.0"},{"bytes":2017,"id":"component.industrial.pump","kind":"component","path":"components/component.industrial-pump.json","sha256":"b1b77e42bf5d115c3b3d5bed8e2afe62d4f011c039b7e609532c0cf705abf57b","usageType":"definition","version":"0.1.0"},{"bytes":1332,"id":"kit.conveyor.monitoring-readonly","kind":"kit","path":"kits/kit.conveyor.monitoring-readonly.json","sha256":"ebab9e4122c7126cd0586ac878bbc30e399f478689d69e70c58e860572160bca","usageType":"definition","version":"0.1.0"},{"bytes":1089,"id":"kit.pump-station.monitoring","kind":"kit","path":"kits/kit.pump-station-monitoring.json","sha256":"1b6fa561b261356528602b584f3a527131251c3aaaf72fc11fe8307eb52c7ba0","usageType":"definition","version":"0.1.0"}],"schemaVersion":"huayan.asset-package.physical/v1","sourceId":"fixture.local","sourceKind":"local"})MANIFEST";
std::string replace(std::string s,std::string_view a,std::string_view b){
    auto p=s.find(a);if(p==s.npos)throw std::runtime_error("test mutation absent");s.replace(p,a.size(),b);return s;
}
std::string serialize(const rapidjson::Document& d){rapidjson::StringBuffer b;rapidjson::Writer<rapidjson::StringBuffer>w(b);d.Accept(w);return {b.GetString(),b.GetSize()};}
rapidjson::Document parsed(){rapidjson::Document d;d.Parse(fixture.c_str());return d;}
void reject(std::string_view data,E error,std::string_view what){
    auto r=parsePhysicalManifest(data);check(!r.manifest&&r.error==error,what);
}
std::string readFixture(std::string_view path){
    std::ifstream in(std::string(HUAYAN_ASSET_FIXTURE_ROOT)+"/"+std::string(path),std::ios::binary);
    if(!in)throw std::runtime_error("asset fixture absent");
    return {std::istreambuf_iterator<char>(in),{}};
}
std::string actualSha(std::string_view data){
    std::array<unsigned char,EVP_MAX_MD_SIZE> digest{}; unsigned size{};
    if(EVP_Digest(data.data(),data.size(),digest.data(),&size,EVP_sha256(),nullptr)!=1||size!=32)
        throw std::runtime_error("digest failed");
    std::string hex; constexpr char digits[]="0123456789abcdef";
    for(unsigned i=0;i<size;++i){hex+=digits[digest[i]>>4];hex+=digits[digest[i]&15];}
    return hex;
}
void testComponentPropertyTypes(){
    using R=ComponentPropertyTypeResult;
    using S=ComponentSourceProof;
    const auto catalogue=readFixture("catalog.json");
    rapidjson::Document cat;cat.Parse(catalogue.data(),catalogue.size());
    check(!cat.HasParseError()&&cat["id"]=="catalog.huayan.industrial-assets"&&
        cat["kind"]=="builtin-asset-package"&&cat["source"]=="installation"&&
        cat["readOnly"].IsBool()&&cat["readOnly"].GetBool(),
        "actual pinned built-in catalogue identity");
    const std::set<std::string> originalIds{
        "belt-conveyor","labeled-value","metric-card","motor","pipe",
        "pump","status-light","tank","valve"
    };
    const std::set<std::string> modernIds{"metric-readout","state-badge"};
    std::set<std::string> actualIds,actualPaths;
    int components=0,strictPasses=0,legacyRejections=0;
    PhysicalResource pump;std::string pumpBytes;
    for(const auto& record:cat["resources"].GetArray()){
        if(record["kind"]!="component")continue;
        PhysicalResource r;r.path=record["path"].GetString();r.kind="component";r.usageType="definition";
        r.bytes=record["bytes"].GetUint64();r.sha256=record["sha256"].GetString();
        const auto bytes=readFixture(r.path);
        rapidjson::Document component;component.Parse(bytes.data(),bytes.size());
        r.id=component["id"].GetString();r.version=component["version"].GetString();
        constexpr std::string_view prefix="component.industrial.";
        const auto shortId=r.id.starts_with(prefix)?r.id.substr(prefix.size()):std::string{};
        check((originalIds.contains(shortId)||modernIds.contains(shortId))&&r.version=="0.1.0"&&
            r.path=="components/component.industrial-"+shortId+".json",
            "explicit locked component identity/path/version "+r.id);
        check(actualIds.insert(shortId).second&&actualPaths.insert(r.path).second,"unique component identity and path "+r.id);
        check(verifyPhysicalResourceBytes(r,bytes)==E::None,"real catalogue byte proof "+r.id);
        // The test owns this exact checked-in fixture, not a remote manifest.
        auto result=preflightComponentPropertyTypes(r,bytes,S::VerifiedPinnedBuiltin);
        ++components;
        if(r.id=="component.industrial.pump"){
            check(result==R::LegacyBuiltinPumpNeedsMigration,"exact historical pump remains rejected");
            check(preflightComponentPropertyTypes(r,bytes)==R::UnsupportedValueType,"no trusted proof: no legacy classification");
            legacyRejections+=result==R::LegacyBuiltinPumpNeedsMigration;
            pump=r;pumpBytes=bytes;
        }else{
            check(result==R::Pass,r.id);strictPasses+=result==R::Pass;
            check(preflightComponentPropertyTypes(r,bytes)==R::Pass,"strict property types do not require legacy provenance");
        }
    }
    std::set<std::string> diskPaths;
    const auto componentDir=std::filesystem::path(HUAYAN_ASSET_FIXTURE_ROOT)/"components";
    for(const auto& entry:std::filesystem::directory_iterator(componentDir)){
        if(entry.path().extension() != ".json")continue;
        check(entry.is_regular_file()&&!entry.is_symlink(),"real component file (not alias)");
        diskPaths.insert("components/"+entry.path().filename().string());
    }
    check(diskPaths==actualPaths,"actual catalog covers exactly all component JSON files");
    auto expected=originalIds;
    // The two explicitly known qualified additions are one complete set.
    // Neither may be missing from the corresponding catalogue or disk.
    const bool hasModern=std::any_of(modernIds.begin(),modernIds.end(),[&](const std::string& id){
        return actualIds.contains(id)||diskPaths.contains("components/component.industrial-"+id+".json");
    });
    if(hasModern)expected.insert(modernIds.begin(),modernIds.end());
    check(cat["version"]==(hasModern?"0.2.0":"0.1.0"),"exact catalogue version matches explicit locked component set");
    check(actualIds==expected&&components==static_cast<int>(expected.size())&&
        strictPasses==static_cast<int>(expected.size())-1&&legacyRejections==1,
        "complete explicit locked identities, all except historical pump property-type PASS");
    std::cout<<"B2a actual component catalogue "<<components<<" definitions: "<<strictPasses
        <<" property-type PASS, "<<legacyRejections<<" migration rejection\n";
    auto withDigest=[](PhysicalResource r,std::string_view data){r.bytes=data.size();r.sha256=actualSha(data);return r;};
    auto wrong=pump;wrong.path="components/other.json";
    check(preflightComponentPropertyTypes(wrong,pumpBytes,S::VerifiedPinnedBuiltin)==R::UnsupportedValueType,"wrong path cannot receive legacy classification");
    wrong=pump;wrong.id="component.other";
    check(preflightComponentPropertyTypes(wrong,pumpBytes,S::VerifiedPinnedBuiltin)==R::IdentityMismatch,"wrong declared id");
    wrong=pump;wrong.version="0.2.0";
    check(preflightComponentPropertyTypes(wrong,pumpBytes,S::VerifiedPinnedBuiltin)==R::IdentityMismatch,"wrong declared version");
    auto data=pumpBytes+" ";
    check(preflightComponentPropertyTypes(pump,data,S::VerifiedPinnedBuiltin)==R::PhysicalResourceRejected,"tampered bytes without matching digest rejected");
    check(preflightComponentPropertyTypes(withDigest(pump,data),data,S::VerifiedPinnedBuiltin)==R::UnsupportedValueType,"rehashed altered historical bytes not legacy");
    auto basic=std::string(R"({"id":"component.fixture","version":"1.0.0","editableProperties":[{"valueType":"bool","defaultValue":null}],"bindableProperties":[{"valueType":"double","defaultValue":-1.5}]})");
    PhysicalResource r{"components/fixture.json","component","component.fixture","1.0.0","definition",0,{}};
    auto evaluate=[&](std::string_view x){return preflightComponentPropertyTypes(withDigest(r,x),x,S::VerifiedPinnedBuiltin);};
    check(evaluate(basic)==R::Pass,"legal component numeric and null defaults");
    for(std::string_view type:{"bool","int64","double","string","enum","color","tagRef"})
        check(evaluate(replace(basic,"\"valueType\":\"bool\"","\"valueType\":\""+std::string(type)+"\""))==R::Pass,type);
    for(std::string_view type:{"int","float","unknown","BOOL",""})
        check(evaluate(replace(basic,"\"valueType\":\"bool\"","\"valueType\":\""+std::string(type)+"\""))==R::UnsupportedValueType,"unknown editable type");
    check(evaluate(replace(basic,"\"double\"","\"int\""))==R::UnsupportedValueType,"non-pump bindable int rejected");
    check(evaluate(replace(basic,"\"valueType\":\"bool\"","\"valueType\":true"))==R::InvalidPropertyDefinition,"nonstring valueType");
    check(evaluate(replace(basic,"\"valueType\":\"bool\",",""))==R::InvalidPropertyDefinition,"missing valueType");
    check(evaluate(replace(basic,"[{\"valueType\":\"bool\",\"defaultValue\":null}]","null"))==R::InvalidPropertyDefinition,"nonarray editable");
    check(evaluate(replace(basic,"{\"valueType\":\"double\",\"defaultValue\":-1.5}","3"))==R::InvalidPropertyDefinition,"nonobject bindable");
    check(evaluate(replace(basic,"\"valueType\":\"bool\"","\"valueType\":\"int\",\"valueType\":\"bool\""))==R::InvalidJson,"duplicate valueType rejected before DOM");
    check(evaluate(replace(basic,"\"valueType\":\"bool\"","\"valueType\":\"int\",\"valueTy\\u0070e\":\"bool\""))==R::InvalidJson,"escaped duplicate key");
    check(evaluate(replace(basic,"null","{\"a\":1,\"a\":2}"))==R::InvalidJson,"nested default duplicate key");
    check(evaluate(basic+std::string(1,'\0'))==R::InvalidJson,"embedded NUL rejected");
    check(evaluate(basic+"{}")==R::InvalidJson,"trailing root rejected");
    check(evaluate(std::string(1024*1024+1,' '))==R::PhysicalResourceRejected,"B1 size bound before JSON");
    check(evaluate(R"({"id":"component.fixture","version":"1.0.0"})")==R::Pass,"optional arrays absent");
}
}
int main(){
    auto base=parsePhysicalManifest(fixture);
    check(base.error==E::None&&base.manifest.has_value(),"A1.3 manifest parse");
    if(!base.manifest)return 1;
    const auto& m=*base.manifest;
    check(m.rawManifestDigest=="2536f6d92f599b2a0d3edbabc91d6e81a81123fc8af3e13a08cd94f374ee6672","raw vector");
    check(m.packageDigest=="c1b71400d63da08fd206f44f3ef308cd0ed5961e044b9d9f25732fc17d3b81f9","canonical vector");
    check(m.resources.size()==6,"six actual resources");
    for(auto& r:m.resources){
        std::ifstream in(std::string(HUAYAN_ASSET_FIXTURE_ROOT)+"/"+r.path,std::ios::binary);
        std::string bytes{std::istreambuf_iterator<char>(in),{}};
        check(in.is_open()&&verifyPhysicalResourceBytes(r,bytes)==E::None,r.path);
        if(!bytes.empty()){bytes[0]^=1;check(verifyPhysicalResourceBytes(r,bytes)==E::ContentMismatch,"resource tamper");bytes.pop_back();check(verifyPhysicalResourceBytes(r,bytes)==E::ContentMismatch,"wrong size");}
    }
    auto reordered=parsed();
    std::reverse(reordered["resources"].Begin(),reordered["resources"].End());
    auto rev=parsePhysicalManifest(serialize(reordered));
    check(rev.manifest&&rev.manifest->packageDigest==m.packageDigest&&rev.manifest->rawManifestDigest=="afeeb910d4a1efee9aedbb771a7914a3add9d690b3cc9cf8f5e42a2852166863","reorder raw distinct canonical stable");
    auto tamper=parsePhysicalManifest(replace(fixture,m.resources.front().sha256,std::string(64,'0')));
    check(tamper.manifest&&tamper.manifest->packageDigest=="8f56c97c362751d265631aebe2445622f65322ca8f3b307fe5c0d9c43d9e2739","manifest digest mutation");
    for(std::string_view p:{"components/component.industrial-pump.json","kits/kit.conveyor.monitoring-readonly.json","docs/readme.md"})check(isPhysicalResourcePath(p),"portable path");
    for(std::string p:std::vector<std::string>{"../x","/x","c:/x","a\\b","a//b","a/./b","a.","Upper/x","CON","con","nul","com1","lpt0","é","a:b","a ","a/b/c/d/e/f/g/h/i",std::string(65,'a')}){
        check(!isPhysicalResourcePath(p),"unsafe path");
    }
    check(!isPhysicalResourcePath("asset-package.manifest.json"),"entrance not resource");
    check(!isPhysicalResourcePath("asset-package.manifest.json/nested.json"),"entrance not directory");
    check(isPhysicalResourcePath("docs/asset-package.manifest.json/nested.json"),"same segment outside root remains portable");
    auto fixedEntry=parsed();fixedEntry["resources"][0]["path"].SetString("asset-package.manifest.json/nested.json");
    reject(serialize(fixedEntry),E::PathUnsafe,"manifest root fixed file cannot be a resource ancestor");
    reject(replace(fixture,"\"preflightVersion\":1","\"preflightVersion\":1.0"),E::SchemaInvalid,"fraction lexical");
    reject(replace(fixture,"\"preflightVersion\":1","\"preflightVersion\":1e0"),E::SchemaInvalid,"exponent lexical");
    reject(replace(fixture,"\"preflightVersion\":1","\"preflightVersion\":-0"),E::SchemaInvalid,"negative lexical");
    reject(replace(fixture,"\"preflightVersion\":1","\"preflightVersion\":18446744073709551616"),E::SchemaInvalid,"overflow");
    reject(replace(fixture,"\"preflightVersion\":1","\"preflightVersion\":null"),E::SchemaInvalid,"null");
    reject(replace(fixture,"\"preflightVersion\":1","\"preflightVersion\":\"1\""),E::SchemaInvalid,"string integer");
    reject(replace(fixture,"\"preflightVersion\":1","\"preflightVersion\":2"),E::FormatUnsupported,"profile version");
    reject(replace(fixture,"fixture.local","Fixture.local"),E::SchemaInvalid,"invalid ID");
    reject(replace(fixture,"\"packageVersion\":\"0.1.0\"","\"packageVersion\":\"2147483648.1.0\""),E::SchemaInvalid,"version overflow");
    reject(replace(fixture,"\"packageVersion\":\"0.1.0\"","\"packageVersion\":\"00.1.0\""),E::SchemaInvalid,"version leading zero");
    reject(replace(fixture,"huayan.asset-package.physical/v1","huayan.asset-package.physical/v2"),E::FormatUnsupported,"unknown schema version");
    reject(replace(fixture,"huayan.assets.definitions/1","huayan.assets.definitions/9"),E::FormatUnsupported,"unsupported profile");
    reject("{\"packageId\":\"x\","+fixture.substr(1),E::DuplicateIdentity,"duplicate decoded root key");
    reject(replace(fixture,"\"preflightVersion\":1","\"preflightVersion\":1,\"preflightVersi\\u006fn\":1"),E::DuplicateIdentity,"escaped duplicate key");
    reject("{\"unexpected\":1,"+fixture.substr(1),E::SchemaInvalid,"unknown field");
    reject(replace(fixture,"\"licenseId\":\"Apache-2.0\",",""),E::SchemaInvalid,"missing field");
    reject("\xef\xbb\xbf"+fixture,E::SchemaInvalid,"BOM");
    reject(fixture+std::string(1,'\0')+"tail",E::SchemaInvalid,"embedded NUL");
    reject(replace(fixture,"fixture.local",std::string(1,char(0xff))),E::SchemaInvalid,"invalid UTF8");
    reject(fixture+"{}",E::SchemaInvalid,"trailing root");
    reject(std::string(256*1024+1,' '),E::ResourceLimit,"manifest bound");
    reject(std::string(65,'[')+"0"+std::string(65,']'),E::ResourceLimit,"depth bound");
    reject("{\"x\":\""+std::string(64*1024+1,'x')+"\"}",E::ResourceLimit,"string bound");
    auto duplicate=parsed();duplicate["resources"][1]["path"].SetString(duplicate["resources"][0]["path"].GetString(),duplicate.GetAllocator());
    reject(serialize(duplicate),E::DuplicateIdentity,"duplicate path");
    duplicate=parsed();duplicate["resources"][1]["id"].SetString(duplicate["resources"][0]["id"].GetString(),duplicate.GetAllocator());
    reject(serialize(duplicate),E::DuplicateIdentity,"duplicate resource id");
    auto limits=parsed();limits["resources"][0]["bytes"].SetUint64(1048577);
    reject(serialize(limits),E::ResourceLimit,"definition bytes bound");
    auto badpath=parsed();badpath["resources"][0]["path"].SetString("../x");
    reject(serialize(badpath),E::PathUnsafe,"unsafe resource manifest path");
    auto wrongkind=parsed();wrongkind["resources"][0]["kind"].SetString("script");
    reject(serialize(wrongkind),E::FormatUnsupported,"unknown resource type");
    auto empty=parsed();empty["resources"].Clear();reject(serialize(empty),E::SchemaInvalid,"empty resources");
    auto many=parsed();auto& a=many.GetAllocator();for(int i=0;i<507;++i){rapidjson::Value copy(many["resources"][0],a);many["resources"].PushBack(copy,a);}
    reject(serialize(many),E::ResourceLimit,"512 resource bound");
    auto ancestor=parsed();ancestor["resources"][1]["path"].SetString("components/component.industrial-belt-conveyor.json/nested.json");
    reject(serialize(ancestor),E::PathUnsafe,"file/ancestor collision");
    auto aggregate=parsed();auto& ag=aggregate.GetAllocator();aggregate["resources"].Clear();
    auto exemplar=parsed();
    for(int i=0;i<64;++i){rapidjson::Value r(exemplar["resources"][0],ag);
        auto path=std::string("defs/file")+std::to_string(i)+".json", id=std::string("fixture.")+std::to_string(i);
        r["path"].SetString(path.c_str(),ag);r["id"].SetString(id.c_str(),ag);r["bytes"].SetUint64(1048576);
        aggregate["resources"].PushBack(r,ag);}
    reject(serialize(aggregate),E::ResourceLimit,"aggregate manifest+declared bytes bound");
    aggregate["resources"].PopBack();
    auto under=parsePhysicalManifest(serialize(aggregate));
    check(under.manifest.has_value(),"aggregate under declared bound");
    auto dep=parsed();auto& da=dep.GetAllocator();
    std::string depJson=R"({"sourceKind":"local","sourceId":"fixture.local","packageId":"fixture.dep","packageVersion":"1.0.0","packageDigest":"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"})";
    rapidjson::Document dj;dj.Parse(depJson.c_str());
    rapidjson::Value first(dj,da),second(dj,da);second["packageId"].SetString("fixture.a");second["sourceKind"].SetString("installation");
    dep["dependencies"].PushBack(first,da);dep["dependencies"].PushBack(second,da);
    auto d1=parsePhysicalManifest(serialize(dep));std::reverse(dep["dependencies"].Begin(),dep["dependencies"].End());
    auto d2=parsePhysicalManifest(serialize(dep));
    check(d1.manifest&&d2.manifest&&d1.manifest->packageDigest==d2.manifest->packageDigest&&d1.manifest->rawManifestDigest!=d2.manifest->rawManifestDigest&&d1.manifest->packageDigest!=m.packageDigest,"dependency sorting and inclusion");
    rapidjson::Value repeated(dep["dependencies"][0],da);dep["dependencies"].PushBack(repeated,da);
    reject(serialize(dep),E::DuplicateIdentity,"duplicate dependency identity");
    dep["dependencies"].Clear();
    for(int i=0;i<17;++i){rapidjson::Value x(dj,da);dep["dependencies"].PushBack(x,da);}
    reject(serialize(dep),E::ResourceLimit,"dependency count bound");
    std::cout<<"B1 targeted manifest checks "<<passed<<"/"<<total<<"\n";
    const int b1Total=total,b1Passed=passed;
    testComponentPropertyTypes();
    std::cout<<"B2a targeted property-type checks "<<passed-b1Passed<<"/"<<total-b1Total<<"\n";
    return passed==total?0:1;
}

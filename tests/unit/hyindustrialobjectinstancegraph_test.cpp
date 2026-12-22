#include <huayan/domain/engineering/IndustrialObjectInstanceGraph.h>
#include <algorithm>
#include <cstdio>

namespace eng=huayan::domain::engineering;
namespace {
int passed=0,failed=0;
void require(bool v,const char *label) {
    if(v) ++passed;
    else {++failed; std::fprintf(stderr,"FAIL: %s\n",label);}
}
eng::ObjectTypeDefinition definition(const char *name) {
    eng::ObjectTypeDefinition t;t.id=eng::generateCanonicalId();t.name=name;t.version="1.0.0";return t;
}
eng::ObjectTypeRef ref(const eng::ObjectTypeDefinition &t){return {t.id,t.version};}
bool hasIssue(const eng::ObjectInstanceGraphValidation &v,const char *code) {
    return std::any_of(v.issues.begin(),v.issues.end(),[&](const auto &i){return i.code==code;});
}
eng::ObjectMemberDefinition setting(const char *name){
    eng::ObjectMemberDefinition m;m.id=eng::generateCanonicalId();m.name=name;
    m.configurable=true;m.required=true;m.valueType=eng::ObjectValueType::Number;
    m.constraints.minimum=eng::ObjectScalar{0.0};m.constraints.maximum=eng::ObjectScalar{100.0};return m;
}
}
int main(){
    auto pump=definition("Sensor");
    const auto childParameter=setting("Sensor range");
    pump.members.push_back(childParameter);
    auto unit=definition("Reservoir");
    unit.kind=eng::ObjectTypeKind::Composite;
    auto param=setting("Maximum pressure");
    param.defaultValue=eng::ObjectScalar{20.0};
    unit.members.push_back(param);
    auto measure=setting("Measured pressure");
    measure.category=eng::ObjectMemberCategory::Measurement;
    measure.configurable=false;measure.required=false;
    unit.members.push_back(measure);
    eng::ObjectPartDeclaration requiredRole{eng::generateCanonicalId(),"Required sensor",ref(pump),1,3};
    eng::ObjectPartDeclaration optionalRole{eng::generateCanonicalId(),"Auxiliary",ref(pump),0,std::nullopt};
    unit.parts={requiredRole,optionalRole};
    auto specialized=definition("High pressure reservoir");
    specialized.kind=eng::ObjectTypeKind::Composite;
    specialized.baseTypeRef=ref(unit);
    auto narrower=param;
    narrower.constraints.minimum=eng::ObjectScalar{10.0};
    narrower.constraints.maximum=eng::ObjectScalar{70.0};
    specialized.members.push_back(narrower);
    auto narrowerRole=requiredRole;narrowerRole.minimum=2;narrowerRole.maximum=2;
    specialized.parts.push_back(narrowerRole);
    const auto types=eng::resolveObjectTypeGraph({pump,unit,specialized});
    require(types.issues.empty(),"exact composite and specialization graph");
    auto a=eng::prepareObjectInstanceTree(types,ref(specialized),"Reservoir A",{{param.id.value,42.0}});
    auto b=eng::prepareObjectInstanceTree(types,ref(specialized),"Reservoir B",{{param.id.value,65.0}},
                                        {{optionalRole.id.value,1}});
    require(a.validation.issues.empty() && a.instances.size()==3,"required two part instances built from effective cardinality");
    require(b.validation.issues.empty() && b.instances.size()==4,"explicit optional selection creates an independent part");
    if(a.instances.size()!=3 || b.instances.size()!=4) return 1;
    require(!a.instances[0].owner && !b.instances[0].owner,"two independent root instances");
    require(a.instances[0].typeRef.id.value==specialized.id.value &&
            b.instances[0].typeRef.version=="1.0.0","exact specialized type version retained");
    require(std::get<double>(a.instances[0].parameterValues.at(param.id.value))==42 &&
            std::get<double>(b.instances[0].parameterValues.at(param.id.value))==65,"independent legal inherited member overrides");
    require(a.instances[1].owner && a.instances[1].owner->parentId.value==a.instances[0].id.value &&
            a.instances[1].owner->partRoleId.value==requiredRole.id.value &&
            a.instances[2].id.value!=a.instances[1].id.value,"stable ownership and independent repeated-part IDs");
    require(b.instances[3].owner && b.instances[3].owner->partRoleId.value==optionalRole.id.value &&
            b.instances[3].typeRef.id.value==pump.id.value,"optional role retains its own exact part definition");
    require(a.instances[1].parameterValues.empty() && !a.validation.draftWarnings.empty(),
            "child parameters are not copied from parent and missing required values are draft warnings");
    std::set<std::string> ids;
    for(const auto &i:a.instances) ids.insert(i.id.value);
    for(const auto &i:b.instances) ids.insert(i.id.value);
    require(ids.size()==a.instances.size()+b.instances.size(),"all instances have independent identities");
    auto project=a.instances;
    project.insert(project.end(),b.instances.begin(),b.instances.end());
    require(eng::validateObjectInstanceGraph(types,project).issues.empty(),"two roots and owned children form a finite valid forest");

    auto bad=eng::prepareObjectInstanceTree(types,ref(specialized),"Invalid",{{param.id.value,90.0}});
    require(bad.instances.empty() && hasIssue(bad.validation,"override-out-of-constraints"),"reject out of effective inherited domain without partial writes");
    bad=eng::prepareObjectInstanceTree(types,ref(specialized),"Invalid",{{measure.id.value,20.0}});
    require(bad.instances.empty() && hasIssue(bad.validation,"override-not-permitted"),"reject measurement as configuration");
    bad=eng::prepareObjectInstanceTree(types,ref(specialized),"Invalid",{{childParameter.id.value,20.0}});
    require(bad.instances.empty() && hasIssue(bad.validation,"unknown-member"),"root cannot override a part member by implicit hoisting");
    bad=eng::prepareObjectInstanceTree(types,ref(specialized),"Invalid",{{param.id.value,true}});
    require(bad.instances.empty() && hasIssue(bad.validation,"override-type-mismatch"),"reject mismatched scalar type");
    bad=eng::prepareObjectInstanceTree(types,ref(specialized),"Invalid",{},{{requiredRole.id.value,1}});
    require(bad.instances.empty() && hasIssue(bad.validation,"part-instance-cardinality"),"reject below inherited minimum");
    bad=eng::prepareObjectInstanceTree(types,ref(specialized),"Invalid",{},{{requiredRole.id.value,3}});
    require(bad.instances.empty() && hasIssue(bad.validation,"part-instance-cardinality"),"reject above inherited maximum");
    bad=eng::prepareObjectInstanceTree(types,ref(specialized),"Invalid",{},{{eng::generateCanonicalId().value,1}});
    require(bad.instances.empty() && hasIssue(bad.validation,"unknown-part-count-role"),"reject unknown role selection");
    bad=eng::prepareObjectInstanceTree(types,ref(specialized),"Invalid",{},{{optionalRole.id.value,100}},5);
    require(bad.instances.empty() && hasIssue(bad.validation,"instance-transaction-budget-exceeded"),"bounded transaction fails closed without changing open cardinality");
    auto malformed=project;malformed[1].owner->parentId=eng::generateCanonicalId();
    require(hasIssue(eng::validateObjectInstanceGraph(types,malformed),"missing-part-parent"),"reject dangling owning parent");
    malformed=project;malformed[1].owner->partRoleId=eng::generateCanonicalId();
    require(hasIssue(eng::validateObjectInstanceGraph(types,malformed),"unknown-owning-role"),"reject unresolved owning role");
    malformed=project;malformed[1].typeRef=ref(unit);
    require(hasIssue(eng::validateObjectInstanceGraph(types,malformed),"part-instance-type-mismatch"),"reject wrong exact role type");
    malformed=project;malformed.push_back(malformed[1]);
    require(hasIssue(eng::validateObjectInstanceGraph(types,malformed),"duplicate-instance-id"),"reject reusing same instance ID as another part");
    malformed=project;malformed.erase(malformed.begin()+1);
    require(hasIssue(eng::validateObjectInstanceGraph(types,malformed),"part-instance-cardinality"),"reject orphaned cardinality after deleting required part");
    malformed=project;malformed[0].owner=eng::ObjectPartOwner{malformed[1].id,requiredRole.id};
    require(hasIssue(eng::validateObjectInstanceGraph(types,malformed),"instance-ownership-cycle"),"reject forged ownership cycle");
    std::printf("industrial instance graph: %d PASS, %d FAIL\n",passed,failed);
    return failed?1:0;
}

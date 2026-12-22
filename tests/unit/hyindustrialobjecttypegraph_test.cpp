#include <huayan/domain/engineering/IndustrialObjectTypeGraph.h>

#include <algorithm>
#include <cstdio>

namespace eng = huayan::domain::engineering;
namespace {
int passed = 0, failed = 0;
void require(bool result, const char *what)
{
    if (result) ++passed;
    else { ++failed; std::fprintf(stderr, "FAIL: %s\n", what); }
}
eng::ObjectTypeRef ref(const eng::ObjectTypeDefinition &type) { return {type.id,type.version}; }
eng::ObjectTypeDefinition atomic(const char *name)
{
    eng::ObjectTypeDefinition t;
    t.id = eng::generateCanonicalId();
    t.version = "1.0.0";
    t.name = name;
    return t;
}
eng::ObjectMemberDefinition parameter(const char *name)
{
    eng::ObjectMemberDefinition m;
    m.id = eng::generateCanonicalId();
    m.name = name;
    m.category = eng::ObjectMemberCategory::Parameter;
    m.valueType = eng::ObjectValueType::Number;
    m.unit = "MPa";
    m.configurable = true;
    m.defaultValue = eng::ObjectScalar{5.0};
    m.constraints.minimum = eng::ObjectScalar{0.0};
    m.constraints.maximum = eng::ObjectScalar{10.0};
    return m;
}
eng::ObjectPartDeclaration part(const char *name,const eng::ObjectTypeDefinition &target,
                                std::uint32_t min, std::optional<std::uint32_t> max)
{
    return {eng::generateCanonicalId(),name,ref(target),min,max};
}
bool hasIssue(const eng::ObjectTypeGraphResolution &g,const char *code)
{
    return std::any_of(g.issues.begin(),g.issues.end(),[&](const auto &i){ return i.code == code; });
}
}

int main()
{
    auto sensor = atomic("Pressure sensor");
    sensor.members.push_back(parameter("Range"));
    auto specializedSensor = atomic("High pressure sensor");
    specializedSensor.baseTypeRef = ref(sensor);
    auto panel = atomic("Reservoir monitoring unit");
    panel.kind = eng::ObjectTypeKind::Composite;
    const auto pressure = parameter("Maximum pressure");
    panel.members.push_back(pressure);
    const auto inputRole = part("Pressure measurement",sensor,1,3);
    panel.parts.push_back(inputRole);
    panel.parts.push_back(part("Optional auxiliary sensor",sensor,0,std::nullopt));

    auto derived = atomic("High pressure monitoring unit");
    derived.kind = eng::ObjectTypeKind::Composite;
    derived.baseTypeRef = ref(panel);
    auto override = pressure;
    override.name = "Rated pressure";
    override.constraints.minimum = eng::ObjectScalar{4.0};
    override.constraints.maximum = eng::ObjectScalar{8.0};
    override.defaultValue.reset(); // inherit the compatible default, not a second fact
    derived.members.push_back(override);
    auto narrowed = inputRole;
    narrowed.typeRef = ref(specializedSensor);
    narrowed.minimum = 2;
    narrowed.maximum = 2;
    derived.parts.push_back(narrowed);
    derived.parts.push_back(part("Backup sensor",sensor,0,1));
    const std::vector<eng::ObjectTypeDefinition> valid{sensor,specializedSensor,panel,derived};
    const auto graph = eng::resolveObjectTypeGraph(valid);
    require(graph.issues.empty() && graph.effective.size()==4,"valid explicit composite and specialization graph");
    if (graph.effective.size()!=4) return 1;
    const auto &effective = graph.effective.at(eng::objectTypeKey(derived));
    require(effective.members.size()==1 && effective.members.front().id.value==pressure.id.value,
            "inherits stable member and does not hoist the sensor's member");
    require(effective.members.front().name=="Rated pressure" &&
        effective.members.front().defaultValue == pressure.defaultValue,
        "renaming keeps identity, omitted default inherits");
    require(effective.parts.size()==3 && effective.parts[0].id.value==inputRole.id.value &&
            effective.parts[0].minimum==2 && effective.parts[0].maximum==2 &&
            effective.parts[0].typeRef.id.value==specializedSensor.id.value,
            "stable role supports narrowed exact specialization and cardinality");
    require(!effective.parts[1].maximum.has_value(),"explicit open upper bound remains open");
    require(panel.parts.size()==2 && derived.parts.size()==2,"effective projection never rewrites source declarations");

    auto bad=valid;
    bad[2].parts[0].typeRef.version="9.9.9";
    require(hasIssue(eng::resolveObjectTypeGraph(bad),"missing-part-type-version"),"missing exact part version rejected");
    bad=valid;bad[3].baseTypeRef->version="1.0.1";
    require(hasIssue(eng::resolveObjectTypeGraph(bad),"missing-specialization-version"),"missing exact base version rejected");
    bad=valid;bad[3].parts[0].minimum=3;bad[3].parts[0].maximum=1;
    require(hasIssue(eng::resolveObjectTypeGraph(bad),"invalid-part-cardinality"),"reversed cardinality rejected");
    bad=valid;bad[3].parts[0].minimum=0;bad[3].parts[0].maximum=4;
    require(hasIssue(eng::resolveObjectTypeGraph(bad),"inherited-role-semantics-widened"),"widening inherited role rejected");
    bad=valid;bad[3].parts[0].typeRef=ref(panel);
    require(hasIssue(eng::resolveObjectTypeGraph(bad),"inherited-role-semantics-widened"),"unrelated role type replacement rejected");
    bad=valid;bad[3].members[0].unit="kPa";
    require(hasIssue(eng::resolveObjectTypeGraph(bad),"inherited-member-semantics-changed"),"silent unit/semantic change rejected");
    bad=valid;bad[3].members[0].constraints.maximum=eng::ObjectScalar{11.0};
    require(hasIssue(eng::resolveObjectTypeGraph(bad),"inherited-member-semantics-changed"),"widened value domain rejected");
    bad=valid;bad[3].members[0].constraints.minimum=eng::ObjectScalar{6.0};
    require(hasIssue(eng::resolveObjectTypeGraph(bad),"inherited-default-out-of-constraints"),"old default cannot silently become invalid");
    bad=valid;bad[3].members[0].id=eng::generateCanonicalId();bad[3].members[0].name=pressure.name;
    require(hasIssue(eng::resolveObjectTypeGraph(bad),"duplicate-effective-member-name"),"new ID cannot silently replace inherited same-name member");

    bad=valid;bad[2].parts[0].typeRef=ref(panel);
    require(hasIssue(eng::resolveObjectTypeGraph(bad),"invalid-part-type-reference"),"direct ownership self-reference rejected");
    bad=valid;bad[0].kind=eng::ObjectTypeKind::Composite;
    bad[1].kind=eng::ObjectTypeKind::Composite;
    bad[0].parts.push_back(part("Back reference",panel,0,1));
    const auto cycle=eng::resolveObjectTypeGraph(bad);
    require(hasIssue(cycle,"part-ownership-cycle") && cycle.effective.empty(),"indirect ownership cycle fails closed");
    bad=valid;bad[0].baseTypeRef=ref(specializedSensor);
    require(hasIssue(eng::resolveObjectTypeGraph(bad),"specialization-cycle"),"specialization cycle rejected");
    bad=valid;bad[3].members.clear();bad[3].parts[1].id=pressure.id;
    require(hasIssue(eng::resolveObjectTypeGraph(bad),"duplicate-effective-element-id"),"role cannot collide with inherited member id");
    bad=valid;bad[3].kind=eng::ObjectTypeKind::Atomic;bad[3].parts.clear();
    require(hasIssue(eng::resolveObjectTypeGraph(bad),"atomic-type-owns-parts"),"atomic specialization cannot inherit owned parts");
    bad=valid;bad[3].baseTypeRef.reset();
    require(hasIssue(eng::resolveObjectTypeGraph(bad),"unrelated-model-element-id"),"unrelated definition cannot reuse inherited stable identity");
    bad=valid;bad.push_back(sensor);
    require(hasIssue(eng::resolveObjectTypeGraph(bad),"duplicate-type-version"),"duplicate exact definition identity rejected");
    auto emptyComposite=atomic("Empty");emptyComposite.kind=eng::ObjectTypeKind::Composite;
    require(hasIssue(eng::resolveObjectTypeGraph({emptyComposite}),"composite-type-requires-part"),"composite cannot pretend without roles");
    std::printf("object type graph: %d PASS, %d FAIL\n",passed,failed);
    return failed ? 1 : 0;
}

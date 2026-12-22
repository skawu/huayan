#include <huayan/domain/engineering/IndustrialObjectModel.h>

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <limits>

namespace eng = huayan::domain::engineering;

static int checks = 0;
static void check(bool result, const char *description)
{
    ++checks;
    if (!result) {
        std::cerr << "FAIL: " << description << '\n';
        std::exit(1);
    }
}
static bool hasIssue(const std::vector<eng::ObjectModelIssue> &issues, const char *code)
{
    return std::any_of(issues.begin(), issues.end(), [&](const auto &i) { return i.code == code; });
}

int main()
{
    eng::ObjectTypeDefinition tank{eng::generateCanonicalId(), "1.0.0", "Reservoir", {}};
    eng::ObjectMemberDefinition capacity;
    capacity.id = eng::generateCanonicalId();
    capacity.name = "Capacity";
    capacity.configurable = true;
    capacity.unit = "m3";
    capacity.defaultValue = eng::ObjectScalar{50.0};
    capacity.constraints.minimum = eng::ObjectScalar{10.0};
    capacity.constraints.maximum = eng::ObjectScalar{100.0};
    tank.members.push_back(capacity);
    check(eng::validateObjectType(tank).empty(), "valid bounded non-pump object");

    eng::IndustrialObjectInstance first{eng::generateCanonicalId(), {tank.id, tank.version}, "A", {}};
    auto second = first;
    second.id = eng::generateCanonicalId();
    second.name = "B";
    first.parameterValues[capacity.id.value] = 10.0;
    second.parameterValues[capacity.id.value] = 100.0;
    check(eng::validateObjectInstance(tank, first).empty(), "minimum inclusive");
    check(eng::validateObjectInstance(tank, second).empty(), "maximum inclusive");
    second.parameterValues[capacity.id.value] = 101.0;
    check(hasIssue(eng::validateObjectInstance(tank, second), "override-out-of-constraints"),
          "reject above max");
    check(eng::validateObjectInstance(tank, first).empty(), "independent instance unchanged");
    second.parameterValues[capacity.id.value] = std::numeric_limits<double>::infinity();
    check(hasIssue(eng::validateObjectInstance(tank, second), "override-type-mismatch"),
          "nonfinite input rejected");

    auto &m = tank.members.front();
    m.defaultValue = eng::ObjectScalar{9.0};
    check(hasIssue(eng::validateObjectType(tank), "default-out-of-constraints"), "reject default below min");
    m.defaultValue = eng::ObjectScalar{50.0};
    m.constraints.minimum = eng::ObjectScalar{110.0};
    check(hasIssue(eng::validateObjectType(tank), "invalid-member-constraints"), "inverted range");
    m.constraints.minimum = eng::ObjectScalar{10.0};
    m.constraints.allowedValues = {eng::ObjectScalar{50.0}, eng::ObjectScalar{100.0}};
    check(eng::validateObjectType(tank).empty(), "typed discrete numeric values");
    check(!eng::satisfiesObjectConstraints(eng::ObjectScalar{75.0}, m), "not in permitted values");
    m.constraints.allowedValues.push_back(eng::ObjectScalar{std::int64_t{50}});
    check(!eng::validObjectConstraints(m), "equivalent duplicate numeric values");
    m.constraints.allowedValues.clear();
    m.valueType = eng::ObjectValueType::String;
    check(!eng::validObjectConstraints(m), "no numeric bounds for string");
    m.constraints = {};
    m.defaultValue = eng::ObjectScalar{std::string("auto")};
    m.constraints.allowedValues = {std::string("auto"), std::string("manual")};
    check(eng::validateObjectType(tank).empty(), "valid discrete string values");
    check(!eng::satisfiesObjectConstraints(eng::ObjectScalar{std::string("unknown")}, m),
          "reject invalid string configuration");
    m.valueType = eng::ObjectValueType::Integer;
    m.constraints = {};
    constexpr std::int64_t large = 9007199254740993LL;
    m.defaultValue = eng::ObjectScalar{large};
    m.constraints.minimum = eng::ObjectScalar{large};
    m.constraints.maximum = eng::ObjectScalar{large + 1};
    check(eng::validateObjectType(tank).empty(), "exact integer range");
    check(!eng::satisfiesObjectConstraints(eng::ObjectScalar{large - 1}, m),
          "integer bounds not rounded");
    check(!eng::satisfiesObjectConstraints(eng::ObjectScalar{double(large)}, m),
          "floating scalar not accepted for integer");
    std::cout << checks << " object constraint checks passed\n";
}

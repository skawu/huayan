// #2665 Phase D：canonical opaque content 兼容推导的有界回归。
//
// 冻结要求的 4 类确定性有界回归：
//   1) content.objects = {}（空对象）；
//   2) unknown opaque internal keys（未知内部键）；
//   3) M1 item 缺失 legacy mirror fields；
//   4) data / behavior 的 multi-key unknown / missing-fields。
//
// 终止性由「有界无人值守执行」机械保证：每个用例都在 deadline 内完成并断言
// 耗时上界；若实现退化为非前进（游标不前进的旋转），本测试不会返回，ctest
// 的 TIMEOUT（见 CMakeLists 中 test_engineering_project_compat）会判定失败。
// 因此「旧的非前进实现」可被机械捕获，无需结构性推理。

#include "ProjectRepositoryCompatProbe.h"

#include <huayan/domain/engineering/EngineeringContent.h>
#include <huayan/domain/engineering/ProjectModel.h>

#include <chrono>
#include <cstdlib>
#include <iostream>
#include <string>

namespace {

int g_tests = 0;
int g_pass = 0;

void check(bool condition, const char* name)
{
    ++g_tests;
    if (condition) {
        ++g_pass;
        std::cout << "  [PASS] " << name << '\n';
    } else {
        std::cout << "  [FAIL] " << name << '\n';
    }
}

using huayan::domain::engineering::EngineeringContent;
using huayan::domain::engineering::ProjectModel;

// 单次解码的耗时上界（毫秒）。非前进实现会在此阈值内无法返回，
// 进而被 ctest TIMEOUT 机械捕获。
constexpr long long kDeadlineMs = 2000;

struct Decoded
{
    ProjectModel model;
    long long elapsedMs = 0;
};

Decoded decodeBounded(const EngineeringContent& content)
{
    const auto t0 = std::chrono::steady_clock::now();
    ProjectModel model = huayan_compat_probe_decode_canonical_slots_bounded(content);
    const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - t0).count();
    return Decoded{std::move(model), static_cast<long long>(elapsed)};
}

}  // anonymous namespace

int main()
{
    std::cout << "=== test_ProjectRepositoryCompat (#2665 Phase D bounded regression) ===\n\n";

    // ── case 1: canonical content.objects = {} ────────────────────────────
    {
        EngineeringContent c;
        c.objects = "{}";
        Decoded d = decodeBounded(c);
        check(d.model.objects.empty(), "case1 canonical content.objects={} -> empty projection");
        check(d.elapsedMs < kDeadlineMs, "case1 bounded: decode terminates within deadline");
    }

    // ── case 2: unknown opaque internal keys ──────────────────────────────
    {
        EngineeringContent c;
        c.objects = R"({"objects":[{"id":"o1","name":"n1","type":"t1","parentId":"p1",)"
                    R"("unknownKey":123,"another":{"deep":[1,2,3]},"tail":null}],)"
                    R"("unknownSlotKey":true,"objectsExtra":[1,2]})";
        Decoded d = decodeBounded(c);
        check(d.model.objects.size() == 1, "case2 unknown internal keys: known item still decoded");
        if (d.model.objects.size() == 1) {
            check(d.model.objects[0].id == "o1", "case2 id preserved");
            check(d.model.objects[0].name == "n1", "case2 name preserved");
            check(d.model.objects[0].type == "t1", "case2 type preserved");
            check(d.model.objects[0].parentId == "p1", "case2 parentId preserved");
        }
        check(d.elapsedMs < kDeadlineMs, "case2 bounded: unknown keys do not stall decode");
    }

    // ── case 3: M1 item missing legacy mirror fields ──────────────────────
    {
        EngineeringContent c;
        c.objects = R"({"objects":[{"id":"o2"}]})";  // 缺 name / type / parentId
        Decoded d = decodeBounded(c);
        check(d.model.objects.size() == 1, "case3 missing mirror fields: item decoded (not dropped)");
        if (d.model.objects.size() == 1) {
            check(d.model.objects[0].id == "o2", "case3 id preserved");
            check(d.model.objects[0].name.empty(), "case3 missing name stays empty (no invention)");
            check(d.model.objects[0].type.empty(), "case3 missing type stays empty (no invention)");
            check(d.model.objects[0].parentId.empty(), "case3 missing parentId stays empty (no invention)");
        }
        check(d.elapsedMs < kDeadlineMs, "case3 bounded: missing fields do not stall decode");
    }

    // ── case 4: data / behavior multi-key unknown / missing fields ────────
    {
        EngineeringContent c;
        c.data = R"({"tagBindings":[{"tagId":"t1","bogus":{"x":[1]}}],)"
                 R"("adapterMappings":[{"adapterId":"ad1"}],"unknownDataKey":"x"})";
        c.behavior = R"({"actions":[{"id":"a1","bogus":1}],"rules":[{"id":"r1"}],)"
                     R"("unknownBehaviorKey":[1,2,3]})";
        Decoded d = decodeBounded(c);
        check(d.model.tagBindings.size() == 1, "case4 data multi-key: tagBinding decoded");
        if (!d.model.tagBindings.empty()) {
            check(d.model.tagBindings[0].tagId == "t1", "case4 tagBinding tagId preserved");
            check(d.model.tagBindings[0].propertyName.empty(),
                  "case4 tagBinding missing propertyName stays empty (no invention)");
        }
        check(d.model.adapterMappings.size() == 1, "case4 data multi-key: adapterMapping decoded");
        check(d.model.actions.size() == 1, "case4 behavior multi-key: action decoded");
        if (!d.model.actions.empty()) {
            check(d.model.actions[0].id == "a1", "case4 action id preserved");
            check(d.model.actions[0].name.empty(),
                  "case4 action missing name stays empty (no invention)");
        }
        check(d.model.rules.size() == 1, "case4 behavior multi-key: rule decoded");
        check(d.elapsedMs < kDeadlineMs, "case4 bounded: multi-key slots do not stall decode");
    }

    std::cout << "\n" << g_pass << "/" << g_tests << " checks passed\n";
    return (g_pass == g_tests) ? 0 : 1;
}

#include <huayan/domain/runtime/RuntimeModels.h>
#include <iostream>

namespace {
int testCount = 0, passCount = 0;
void check(bool cond, const char* name) { ++testCount; if (cond) { ++passCount; std::cout << "  \u2713 " << name << '\n'; } else { std::cout << "  \u2717 " << name << '\n'; } }
}

int main() {
    using namespace huayan::domain::runtime;
    std::cout << "=== test_RuntimeBindingDomain ===\n\n";

    // R2 (#2719): real, fail-able constructibility smoke over frozen RuntimeModels.h
    // defaults — no invented business semantics, only documented default invariants.
    RuntimeBinding binding;
    check(binding.status == "active", "default RuntimeBinding status is active");
    check(binding.bindingId.empty(), "default RuntimeBinding has no bindingId");

    BindingOutput output;
    check(output.success == false, "default BindingOutput is not successful");

    BindingEvaluation evaluation;
    check(evaluation.success == false, "default BindingEvaluation is not successful");

    BindingInput input;
    input.bindingId = "b1";
    input.stateValues["k"] = "v";
    check(input.bindingId == "b1" && input.stateValues["k"] == "v",
          "BindingInput field round-trip");

    std::cout << "\n=== \u6d4b\u8bd5\u7ed3\u679c: " << passCount << " / " << testCount << " \u901a\u8fc7 ===\n";
    return (passCount == testCount) ? 0 : 1;
}

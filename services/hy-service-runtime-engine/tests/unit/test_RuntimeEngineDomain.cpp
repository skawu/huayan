#include <huayan/domain/runtime/RuntimeModels.h>
#include <iostream>

namespace {
int testCount = 0, passCount = 0;
void check(bool cond, const char* name) { ++testCount; if (cond) { ++passCount; std::cout << "  \u2713 " << name << '\n'; } else { std::cout << "  \u2717 " << name << '\n'; } }
}

int main() {
    using namespace huayan::domain::runtime;
    std::cout << "=== test_RuntimeEngineDomain ===\n\n";

    // R2 (#2719): real, fail-able constructibility smoke over frozen RuntimeModels.h
    // defaults — no invented business semantics, only documented default invariants.
    RuntimeLoadResult loadResult;
    check(loadResult.success == false, "default RuntimeLoadResult is not successful");
    check(loadResult.instanceId.empty(), "default RuntimeLoadResult has no instanceId");

    RuntimeStatus status;
    check(status.activeCount == 0, "default RuntimeStatus has zero active count");
    check(status.status.empty(), "default RuntimeStatus has no status");

    RuntimeInstance instance;
    instance.instanceId = "i1";
    check(instance.instanceId == "i1", "RuntimeInstance field assignment round-trips");

    RuntimeContext context;
    context.contextId = "c1";
    check(context.contextId == "c1", "RuntimeContext field assignment round-trips");
    check(context.properties.empty(), "default RuntimeContext has no properties");

    std::cout << "\n=== \u6d4b\u8bd5\u7ed3\u679c: " << passCount << " / " << testCount << " \u901a\u8fc7 ===\n";
    return (passCount == testCount) ? 0 : 1;
}

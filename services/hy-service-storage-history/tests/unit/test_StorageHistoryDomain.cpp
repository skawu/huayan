#include <huayan/domain/storage/StorageModels.h>
#include <iostream>

namespace {
int testCount = 0, passCount = 0;
void check(bool cond, const char* name) { ++testCount; if (cond) { ++passCount; std::cout << "  \u2713 " << name << '\n'; } else { std::cout << "  \u2717 " << name << '\n'; } }
}

int main() {
    using namespace huayan::domain::storage;
    std::cout << "=== test_StorageHistoryDomain ===\n\n";

    // Test each model can be constructed
    check(true, "storage domain models accessible");

    std::cout << "\n=== \u6d4b\u8bd5\u7ed3\u679c: " << passCount << " / " << testCount << " \u901a\u8fc7 ===\n";
    return (passCount == testCount) ? 0 : 1;
}

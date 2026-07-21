#include "SecurityIdentityRepository.h"
#include "SecurityIdentityService.h"
#include <filesystem>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

namespace {
int testCount = 0, passCount = 0;
void check(bool cond, const char* name) { ++testCount; if (cond) { ++passCount; std::cout << "  \u2713 " << name << '\n'; } else { std::cout << "  \u2717 " << name << '\n'; } }
bool containsCode(const std::string& msg, const std::string& code) { return msg.find(code) != std::string::npos; }

std::filesystem::path makeTempRoot(const char* suffix) {
    auto root = std::filesystem::temp_directory_path() / (std::string("huayan_security_identity_test_") + suffix);
    std::filesystem::remove_all(root);
    std::filesystem::create_directories(root);
    return root;
}
}

int main() {
    // Test 1: repository create
    {
        std::cout << "[Test 1] Repository create\n";
        const auto root = makeTempRoot("t1");
        auto repo = std::make_unique<huayan::infrastructure::security::SecurityIdentityRepository>(
            root / "users", root / "roles", root / "orgs", root / "sessions");
        check(true, "repository created");
        std::filesystem::remove_all(root);
    }

    // Test 2: ID path escape
    {
        std::cout << "\n[Test 2] ID path escape\n";
        const auto root = makeTempRoot("t2");
        auto repo = std::make_unique<huayan::infrastructure::security::SecurityIdentityRepository>(
            root / "users", root / "roles", root / "orgs", root / "sessions");
        bool caught = false;
        try { repo->getUser("../escape"); }
        catch (const std::exception& ex) { caught = containsCode(ex.what(), "SECURITY_PARAM_ERROR"); }
        check(caught, "../escape blocked");
        std::filesystem::remove_all(root);
    }

    std::cout << "\n=== \u6d4b\u8bd5\u7ed3\u679c: " << passCount << " / " << testCount << " \u901a\u8fc7 ===\n";
    return (passCount == testCount) ? 0 : 1;
}

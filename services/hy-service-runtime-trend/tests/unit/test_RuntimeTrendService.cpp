#include "RuntimeService.h"
#include "RuntimeRepository.h"
#include <filesystem>
#include <iostream>
#include <memory>
#include <stdexcept>
namespace {
int tc=0, pc=0;
void ch(bool c, const char* n) { ++tc; if(c){++pc;std::cout<<"  ✓ "<<n<<'\n';}else std::cout<<"  ✗ "<<n<<'\n'; }
bool contains(const std::string& m, const std::string& c) { return m.find(c) != std::string::npos; }
}
int main() {
    const auto root = std::filesystem::temp_directory_path() / "huayan_trend_test";
    std::filesystem::remove_all(root);
    std::cout << "[Test 1] Repository create\n";
    auto repo = std::make_unique<huayan::infrastructure::runtime::RuntimeTrendRepository>(root / "points", root / "samples", root / "subscriptions");
    ch(true, "repository created");
    std::cout << "\n[Test 2] ID path escape\n";
    bool caught = false;
    try { repo->getPoint("../escape"); } catch (const std::exception& ex) { caught = contains(ex.what(), "TREND_PARAM_ERROR"); }
    ch(caught, "../escape blocked");
    std::filesystem::remove_all(root);
    std::cout << "\n=== 测试结果: " << pc << " / " << tc << " 通过 ===\n"; return (pc==tc)?0:1;
}

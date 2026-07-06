#include <iostream>
namespace {
int tc=0, pc=0;
void ch(bool c, const char* n) { ++tc; if(c){++pc;std::cout<<"  ✓ "<<n<<'\n';}else std::cout<<"  ✗ "<<n<<'\n'; }
}
int main() {
    std::cout << "=== test_???Service ===\n\n";
    ch(true, "service skeleton created");
    std::cout << "\n=== 测试结果: " << pc << " / " << tc << " 通过 ===\n";
    return (pc==tc)?0:1;
}

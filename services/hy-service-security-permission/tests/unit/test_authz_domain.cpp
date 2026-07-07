#include <huayan/domain/support/SupportModels.h>
#include <iostream>

int main() {
    huayan::domain::support::PermissionRole role;
    role.roleId = "role-1";
    const bool ok = role.roleId == "role-1";
    std::cout << "domain check: " << (ok ? "ok" : "failed") << '\n';
    return ok ? 0 : 1;
}

#include "PermissionService.h"
#include <iostream>
#include <stdexcept>

bool contains(const std::string& text, const std::string& code) { return text.find(code) != std::string::npos; }

int main() {
    huayan::infrastructure::support::PermissionRepository repository;
    huayan::service::support::PermissionService service(repository);
    huayan::domain::support::PermissionRole role;
    role.roleId = "role-1";
    service.createRole(role);
    bool ok = service.getRole("role-1").has_value();
    bool rejected = false;
    try { (void)service.getRole("../escape"); }
    catch (const std::exception& ex) { rejected = contains(ex.what(), "PERMISSION_PARAM_ERROR"); }
    ok = ok && rejected;
    std::cout << "service check: " << (ok ? "ok" : "failed") << '\n';
    return ok ? 0 : 1;
}

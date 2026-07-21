#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace huayan::domain::security {

// ═══════════════════════════════════════════════════════════════════
//  Security — 安全域（身份认证 + 权限授权）
//  identity: 用户 / 角色 / 组织 / 会话
//  permission: 授权策略 / 授权授予
// ═══════════════════════════════════════════════════════════════════

struct User {
    std::string userId;
    std::string username;
    std::string displayName;
    std::string email;
    std::string status{"active"};   /// active | disabled | locked
    std::int64_t createdAt{0};
};

struct Role {
    std::string roleId;
    std::string name;
    std::vector<std::string> permissionKeys;
    std::int64_t createdAt{0};
};

struct Organization {
    std::string orgId;
    std::string name;
    std::string parentId;
    std::int64_t createdAt{0};
};

struct Session {
    std::string sessionId;
    std::string userId;
    std::string token;
    std::int64_t issuedAt{0};
    std::int64_t expiresAt{0};
};

struct PermissionPolicy {
    std::string policyId;
    std::string scope;          /// page | object | action | model | runtime
    std::string resourceId;
    std::string effect;         /// allow | deny
    std::vector<std::string> actions;
    std::int64_t createdAt{0};
};

struct PermissionGrant {
    std::string grantId;
    std::string roleId;
    std::string policyId;
    std::int64_t createdAt{0};
};

}  // namespace huayan::domain::security

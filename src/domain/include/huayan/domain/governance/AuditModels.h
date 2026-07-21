#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace huayan::domain::governance {

// ═══════════════════════════════════════════════════════════════════
//  Governance — 审计追溯
//  记录用户操作、动作执行、配置变更、发布部署、权限变更、关键运行事件
// ═══════════════════════════════════════════════════════════════════

struct AuditRecord {
    std::string recordId;
    std::string actor;           /// user or system component
    std::string action;          /// login | deploy | config-change | permission-change | action-exec
    std::string target;
    std::string result{"success"};  /// success | failure
    std::string detail;
    std::int64_t timestamp{0};
};

struct AuditEvent {
    std::string eventId;
    std::string eventType;       /// operation | config | deploy | permission | runtime
    std::string source;
    std::string payload;
    std::int64_t timestamp{0};
};

}  // namespace huayan::domain::governance

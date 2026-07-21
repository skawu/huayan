#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace huayan::domain::diagnostics {

// ═══════════════════════════════════════════════════════════════════
//  Diagnostics — 健康诊断
//  聚合服务健康、连接状态、数据质量、点位延迟、队列积压、节点状态、异常原因、诊断事件
// ═══════════════════════════════════════════════════════════════════

struct ServiceHealth {
    std::string serviceName;
    std::string status{"healthy"};   /// healthy | degraded | unhealthy | unknown
    std::int64_t lastHeartbeat{0};
    std::string detail;
};

struct ConnectionState {
    std::string connId;
    std::string target;
    std::string status{"connected"};  /// connected | disconnected | reconnecting
    std::int64_t latencyMs{0};
};

struct DataQuality {
    std::string sourceId;
    std::string quality{"good"};      /// good | uncertain | bad
    double badRatio{0.0};
};

struct DiagnosticEvent {
    std::string eventId;
    std::string level;            /// info | warning | error
    std::string source;
    std::string message;
    std::int64_t timestamp{0};
};

struct NodeStatus {
    std::string nodeId;
    double cpuLoad{0.0};
    double memLoad{0.0};
    std::string status{"ready"};      /// ready | busy | offline
};

}  // namespace huayan::domain::diagnostics

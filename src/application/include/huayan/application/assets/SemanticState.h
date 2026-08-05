#pragma once

#include <string>
#include <string_view>
#include <vector>

// 工业语义状态合成（纯 C++，无 Qt）。
//
// 设计原则（AT-03）：质量状态、告警严重度、时效、仿真、在线状态是正交维度，
// 不以单一字符串枚举替代全部状态；关键状态必须包含颜色以外的文本/图标/形状线索。

namespace huayan::application::assets {

// 质量维度（Good 为正常基线）
enum class QualityState {
    Good,       // 正常
    Uncertain,  // 不确定（数据可疑但未失效）
    Bad,        // 坏点 / 失效
};

// 告警严重度维度（可叠加于质量之上）
enum class AlarmSeverity {
    None,
    Warning,    // 预警
    Critical,   // 严重
};

// 时效维度
enum class Freshness {
    Live,       // 实时
    Stale,      // 陈旧 / 超时
};

// 仿真维度
enum class Simulation {
    Real,       // 真实数据
    Simulated,  // 仿真数据
};

// 在线维度
enum class OnlineState {
    Online,
    Offline,
};

// 合成后的状态快照（只读投影，不含业务控制逻辑）
struct SemanticStateView {
    QualityState quality{QualityState::Good};
    AlarmSeverity severity{AlarmSeverity::None};
    Freshness freshness{Freshness::Live};
    Simulation simulation{Simulation::Real};
    OnlineState online{OnlineState::Online};

    // 主色（QML 侧用于底色，但必须配合形状/图标/文本）
    [[nodiscard]] std::string colorToken() const
    {
        if (online == OnlineState::Offline) return "state-offline";
        if (quality == QualityState::Bad) return "state-bad";
        if (severity == AlarmSeverity::Critical) return "state-critical";
        if (severity == AlarmSeverity::Warning) return "state-warning";
        if (quality == QualityState::Uncertain) return "state-uncertain";
        if (freshness == Freshness::Stale) return "state-stale";
        if (simulation == Simulation::Simulated) return "state-simulated";
        return "state-good";
    }

    // 非颜色提示：文本标签（颜色盲/无障碍可读）
    [[nodiscard]] std::string textLabel() const
    {
        std::string s;
        if (online == OnlineState::Offline) return "OFFLINE";
        if (quality == QualityState::Bad) s = "BAD";
        else if (quality == QualityState::Uncertain) s = "UNCERTAIN";
        else s = "OK";
        if (severity == AlarmSeverity::Critical) s += " / CRIT";
        else if (severity == AlarmSeverity::Warning) s += " / WARN";
        if (freshness == Freshness::Stale) s += " / STALE";
        if (simulation == Simulation::Simulated) s += " / SIM";
        return s;
    }

    // 非颜色提示：形状标识（QML 侧映射到 ShapeType）
    [[nodiscard]] std::string shapeToken() const
    {
        if (online == OnlineState::Offline) return "diamond";
        if (quality == QualityState::Bad) return "x";
        if (severity == AlarmSeverity::Critical) return "triangle";
        if (severity == AlarmSeverity::Warning) return "triangle";
        if (quality == QualityState::Uncertain) return "question";
        if (freshness == Freshness::Stale) return "clock";
        if (simulation == Simulation::Simulated) return "wave";
        return "circle";
    }

    // 图标线索（对应 HyIcon 名称）
    [[nodiscard]] std::string iconName() const
    {
        if (online == OnlineState::Offline) return "cloud-off";
        if (quality == QualityState::Bad) return "alert-octagon";
        if (severity == AlarmSeverity::Critical) return "alert-triangle";
        if (severity == AlarmSeverity::Warning) return "alert-triangle";
        if (quality == QualityState::Uncertain) return "help-circle";
        if (freshness == Freshness::Stale) return "clock";
        if (simulation == Simulation::Simulated) return "cpu";
        return "check-circle";
    }

    [[nodiscard]] bool requiresAttention() const noexcept
    {
        return online == OnlineState::Offline || quality == QualityState::Bad
               || severity != AlarmSeverity::None || freshness == Freshness::Stale;
    }
};

[[nodiscard]] inline SemanticStateView composeState(
    QualityState q = QualityState::Good,
    AlarmSeverity sev = AlarmSeverity::None,
    Freshness fr = Freshness::Live,
    Simulation sim = Simulation::Real,
    OnlineState on = OnlineState::Online)
{
    SemanticStateView v;
    v.quality = q;
    v.severity = sev;
    v.freshness = fr;
    v.simulation = sim;
    v.online = on;
    return v;
}

// 全部可组合状态维度值的稳定字符串集合（供 QML 声明 supportedStates）
[[nodiscard]] inline std::vector<std::string> allStateTokens()
{
    return {"good",      "uncertain", "bad",    "warning", "critical",
            "stale",     "simulated", "offline"};
}

}  // namespace huayan::application::assets

#pragma once

#include <huayan/application/assets/AssetTypes.h>

#include <string>
#include <string_view>
#include <vector>

// 工业语义状态合成（纯 C++，无 Qt）——application 层唯一事实源。
//
// 设计原则（AT-03）：质量状态、告警严重度、时效、仿真、在线状态是正交维度，
// 不以单一字符串枚举替代全部状态；关键状态必须包含颜色以外的文本/图标/形状线索。
// QML 的 HySemanticState 只消费本层 composeState() 返回的只读状态投影，
// 不得自行重复优先级与文案规则。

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

// 主状态优先级（用于 QML 主视觉，但并存维度不丢失）
enum class PrimaryState {
    Good,
    Uncertain,
    Bad,
    Warning,
    Critical,
    Stale,
    Simulated,
    Offline,
};

// 前向声明（primary() 在类内调用 primaryOf）
struct SemanticStateView;
[[nodiscard]] inline PrimaryState primaryOf(const SemanticStateView& v) noexcept;

[[nodiscard]] constexpr std::string_view toString(PrimaryState p) noexcept
{
    switch (p) {
        case PrimaryState::Good: return "good";
        case PrimaryState::Uncertain: return "uncertain";
        case PrimaryState::Bad: return "bad";
        case PrimaryState::Warning: return "warning";
        case PrimaryState::Critical: return "critical";
        case PrimaryState::Stale: return "stale";
        case PrimaryState::Simulated: return "simulated";
        case PrimaryState::Offline: return "offline";
    }
    return "unknown";
}

// 合成后的状态快照（只读投影，不含业务控制逻辑）
struct SemanticStateView {
    QualityState quality{QualityState::Good};
    AlarmSeverity severity{AlarmSeverity::None};
    Freshness freshness{Freshness::Live};
    Simulation simulation{Simulation::Real};
    OnlineState online{OnlineState::Online};

    // ── 完整正交只读投影（QML 唯一消费源）──────────────────
    [[nodiscard]] std::string primaryColorToken() const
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
    // 兼容旧字段名（DesignerAssetModel.toMap 使用 primaryColorToken）
    [[nodiscard]] std::string colorToken() const { return primaryColorToken(); }

    // 各正交维度保留：QML 可据此渲染并存徽标，主状态之外的维度不丢失
    [[nodiscard]] std::string qualityToken() const
    {
        switch (quality) {
            case QualityState::Good: return "good";
            case QualityState::Uncertain: return "uncertain";
            case QualityState::Bad: return "bad";
        }
        return "good";
    }
    [[nodiscard]] std::string severityToken() const
    {
        switch (severity) {
            case AlarmSeverity::None: return "none";
            case AlarmSeverity::Warning: return "warning";
            case AlarmSeverity::Critical: return "critical";
        }
        return "none";
    }
    [[nodiscard]] std::string freshnessToken() const
    {
        return freshness == Freshness::Stale ? "stale" : "live";
    }
    [[nodiscard]] std::string simulationToken() const
    {
        return simulation == Simulation::Simulated ? "simulated" : "real";
    }
    [[nodiscard]] std::string onlineToken() const
    {
        return online == OnlineState::Offline ? "offline" : "online";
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

    // 非颜色提示：无障碍描述（屏幕阅读器）
    [[nodiscard]] std::string accessibleDescription() const
    {
        std::string s = "状态：";
        if (online == OnlineState::Offline) s += "离线";
        else s += "在线";
        s += "，质量";
        if (quality == QualityState::Bad) s += "坏点";
        else if (quality == QualityState::Uncertain) s += "不确定";
        else s += "正常";
        if (severity == AlarmSeverity::Critical) s += "，严重告警";
        else if (severity == AlarmSeverity::Warning) s += "，预警";
        if (freshness == Freshness::Stale) s += "，数据陈旧";
        if (simulation == Simulation::Simulated) s += "，仿真";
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
    [[nodiscard]] std::string iconToken() const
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
    [[nodiscard]] std::string iconName() const { return iconToken(); }

    // 非颜色提示：线型线索
    [[nodiscard]] std::string lineStyle() const
    {
        if (online == OnlineState::Offline) return "dashed";
        if (quality == QualityState::Bad) return "solid-heavy";
        if (freshness == Freshness::Stale) return "dotted";
        if (simulation == Simulation::Simulated) return "dash-dot";
        return "solid";
    }

    // 非颜色提示：纹理线索
    [[nodiscard]] std::string textureToken() const
    {
        if (online == OnlineState::Offline) return "hatch";
        if (quality == QualityState::Bad) return "diagonal";
        if (severity == AlarmSeverity::Critical) return "cross";
        if (quality == QualityState::Uncertain) return "dots";
        return "none";
    }

    // 主状态（用于主视觉优先级）
    [[nodiscard]] PrimaryState primary() const noexcept { return primaryOf(*this); }

    // 并存维度徽标（主状态之外的维度不丢失）
    [[nodiscard]] std::vector<std::string> overlayBadges() const
    {
        std::vector<std::string> out;
        const PrimaryState p = primary();
        if (p != PrimaryState::Offline && online == OnlineState::Offline) out.push_back("offline");
        if (p != PrimaryState::Warning && severity == AlarmSeverity::Warning) out.push_back("warning");
        if (p != PrimaryState::Critical && severity == AlarmSeverity::Critical) out.push_back("critical");
        if (p != PrimaryState::Stale && freshness == Freshness::Stale) out.push_back("stale");
        if (p != PrimaryState::Simulated && simulation == Simulation::Simulated) out.push_back("simulated");
        if (p != PrimaryState::Bad && quality == QualityState::Bad) out.push_back("bad");
        if (p != PrimaryState::Uncertain && quality == QualityState::Uncertain) out.push_back("uncertain");
        return out;
    }

    [[nodiscard]] bool requiresAttention() const noexcept
    {
        return online == OnlineState::Offline || quality == QualityState::Bad
               || severity != AlarmSeverity::None || freshness == Freshness::Stale;
    }
};

[[nodiscard]] inline PrimaryState primaryOf(const SemanticStateView& v) noexcept
{
    if (v.online == OnlineState::Offline) return PrimaryState::Offline;
    if (v.quality == QualityState::Bad) return PrimaryState::Bad;
    if (v.severity == AlarmSeverity::Critical) return PrimaryState::Critical;
    if (v.severity == AlarmSeverity::Warning) return PrimaryState::Warning;
    if (v.quality == QualityState::Uncertain) return PrimaryState::Uncertain;
    if (v.freshness == Freshness::Stale) return PrimaryState::Stale;
    if (v.simulation == Simulation::Simulated) return PrimaryState::Simulated;
    return PrimaryState::Good;
}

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

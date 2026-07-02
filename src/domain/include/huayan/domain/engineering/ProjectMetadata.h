#pragma once

#include <cstdint>
#include <string>
#include <string_view>

namespace huayan::domain::engineering {

/// 工程标识符
struct EngineeringProjectId {
    std::string value;

    [[nodiscard]] bool empty() const noexcept { return value.empty(); }

    [[nodiscard]] explicit operator bool() const noexcept { return !value.empty(); }
};

/// 工程状态
enum class ProjectStatus : std::uint8_t {
    Draft,       /// 草稿——创建后未发布
    Active,      /// 活跃——正常编辑中
    Frozen,      /// 冻结——已生成发布快照，不可编辑
    Archived,    /// 归档——不再使用
};

/// 工程摘要信息
struct ProjectMetadata {
    EngineeringProjectId id;
    std::string name;
    std::string description;
    std::string version{"1.0.0"};
    ProjectStatus status{ProjectStatus::Draft};
    std::string createdBy;
    std::int64_t createdAt{0};           /// Unix 时间戳（秒）
    std::string updatedBy;
    std::int64_t updatedAt{0};           /// Unix 时间戳（秒）
    std::string industry;           /// 行业标签（可选，不绑定）
    std::string scenario;           /// 场景标签（可选，不绑定）
};

/// 工程状态转字符串
[[nodiscard]] constexpr std::string_view toString(ProjectStatus status) noexcept
{
    using namespace std::string_view_literals;
    switch (status) {
    case ProjectStatus::Draft:    return "draft"sv;
    case ProjectStatus::Active:   return "active"sv;
    case ProjectStatus::Frozen:   return "frozen"sv;
    case ProjectStatus::Archived: return "archived"sv;
    }
    return "unknown"sv;
}

}  // namespace huayan::domain::engineering

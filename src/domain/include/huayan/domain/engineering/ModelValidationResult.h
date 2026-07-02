#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace huayan::domain::engineering {

/// 校验严重等级
enum class ValidationSeverity : std::uint8_t {
    Blocker,    /// 阻断项——必须修复
    Error,      /// 错误——建议修复
    Warning,    /// 警告——参考信息
    Suggestion, /// 建议——优化提示
};

/// 单条校验结果
struct ValidationItem {
    ValidationSeverity severity{ValidationSeverity::Blocker};
    std::string code;               /// 校验码，如 "E-001"
    std::string category;           /// 分类，如 "structure"、"reference"
    std::string message;
    std::string sourceId;           /// 出错的实体 ID
    std::string suggestion;         /// 修复建议
};

/// 模型校验结果
struct ModelValidationResult {
    std::string projectId;
    int64_t revision{0};
    std::vector<ValidationItem> blockers;
    std::vector<ValidationItem> errors;
    std::vector<ValidationItem> warnings;
    std::vector<ValidationItem> suggestions;
    std::string summary;            /// 校验摘要文本
};

/// 严重等级转字符串
[[nodiscard]] constexpr std::string_view toString(ValidationSeverity s) noexcept
{
    using namespace std::string_view_literals;
    switch (s) {
    case ValidationSeverity::Blocker:    return "blocker"sv;
    case ValidationSeverity::Error:      return "error"sv;
    case ValidationSeverity::Warning:    return "warning"sv;
    case ValidationSeverity::Suggestion: return "suggestion"sv;
    }
    return "unknown"sv;
}

/// 检查校验是否通过（无阻断项）
[[nodiscard]] inline bool isValidationPassed(const ModelValidationResult& result) noexcept
{
    return result.blockers.empty();
}

}  // namespace huayan::domain::engineering

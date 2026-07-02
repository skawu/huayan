#pragma once

#include <huayan/domain/engineering/ProjectDocument.h>

#include <cstdint>
#include <string>
#include <string_view>

namespace huayan::domain::engineering {

/// 工程修订版本
struct ProjectRevision {
    std::int64_t revision{0};            /// 递增修订号
    std::string createdBy;
    std::int64_t createdAt{0};           /// Unix 时间戳（秒）
    std::string changeSummary;      /// 变更摘要描述
    std::int64_t preChangeRevision{0};   /// 前一个修订号
};

}  // namespace huayan::domain::engineering

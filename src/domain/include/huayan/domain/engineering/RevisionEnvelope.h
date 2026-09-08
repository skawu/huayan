#pragma once

#include <huayan/domain/engineering/CanonicalId.h>

#include <cstdint>
#include <string>

namespace huayan::domain::engineering {

// WBS-04 RevisionEnvelope：canonical 修订的不可变事实头。
//
// 初始修订：sequence=0，parentRevision 为空（Absent）。
// 后续修订：sequence 单调递增，parentRevision 指向上一修订 revisionId。
// sourceRevision 仅在从外部导入/复制/迁移产生新修订时填写（可选）。
struct RevisionEnvelope {
    CanonicalId revisionId;        /// 本修订唯一标识（UUIDv4）。REQUIRED
    std::int64_t sequence{0};      /// 单调递增序号；初始为 0。REQUIRED
    CanonicalId parentRevision;    /// 父修订 revisionId；初始修订为空。OPTIONAL
    CanonicalId sourceRevision;    /// 来源修订（导入/迁移）；无则为空。OPTIONAL
    std::string committedAt;       /// ISO-8601 提交时间。REQUIRED
    std::string committedBy;       /// 提交者标识。REQUIRED
    std::string changeSummary;     /// 变更摘要。REQUIRED
};

}  // namespace huayan::domain::engineering

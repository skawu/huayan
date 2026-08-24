#pragma once

#include <huayan/domain/engineering/CanonicalId.h>

#include <cstdint>
#include <string>

namespace huayan::domain::engineering {

// WBS-04 §5 RevisionEnvelope：current committed engineering revision 的唯一身份/序列/
// 父/源/actor/time/change provenance 入口。revisionId 使用 CanonicalId（ADR-HY-015）。
//
// 固定规则：
//  - initial committed revision：sequence = 0，parentRevision = Absent；
//  - 每次成功保存形成 exactly one 新 committed revision，后续 sequence = base+1；
//  - parentRevision exactly 指向该事务 expectedBaseRevision；
//  - sourceRevision 用于 copy/import 来源关系，不得冒充同工程 parent 链。
struct RevisionEnvelope {
    CanonicalId revisionId;                 /// 当前修订身份（CanonicalId）
    std::int64_t sequence{0};               /// RevisionSequence（initial=0）
    CanonicalId parentRevision;             /// 父修订（Absent 表示 initial）
    CanonicalId sourceRevision;             /// 来源修订（copy/import；可 Absent）
    std::string committedAt;                /// 提交时间戳（ISO-8601，UTC）
    std::string committedBy;                /// 提交主体（ActorRef）
    std::string changeSummary;             /// 变更摘要
};

}  // namespace huayan::domain::engineering

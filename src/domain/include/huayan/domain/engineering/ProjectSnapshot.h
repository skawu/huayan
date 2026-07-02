#pragma once

#include <huayan/domain/engineering/ProjectDocument.h>
#include <huayan/domain/engineering/ProjectModel.h>

#include <cstdint>
#include <string>

namespace huayan::domain::engineering {

/// 工程发布快照——冻结的工程模型视图
struct ProjectSnapshot {
    std::string snapshotId;
    std::string projectId;
    int64_t revision{0};            /// 生成快照时的修订号
    ProjectModel model;             /// 冻结的模型副本
    std::vector<AssetReferenceItem> assetReferences;
    int64_t createdAt{0};           /// Unix 时间戳（秒）
};

}  // namespace huayan::domain::engineering

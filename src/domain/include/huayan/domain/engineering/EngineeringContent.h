#pragma once

#include <huayan/domain/engineering/ProjectModel.h>

#include <string>
#include <vector>

namespace huayan::domain::engineering {

// EngineeringContent：ProjectDocument REQUIRED `content` 唯一一级工程子域组织（WBS-02 §2）。
// exactly 12 OPTIONAL domain slots，一级 closed core。
//
// Current→Target 映射（WBS-02 M1~M8）：
//   objects      ← model.objects
//   data         ← model.tagBindings + model.adapterMappings
//   presentation ← model.pages
//   behavior     ← model.actions + model.rules
//   monitoring   ← model.alarms + model.trendConfigs
//   references   ← root assetReferences/deploymentProfileRef（落在 root references，见 ProjectDocument）
//
// 其余 domain（settings/definitions/applications/semantics/resources/releaseConfig/
// provenance）在 V0.0 尚未冻结内部 item schema，采用不增加产品语义、可 round-trip
// 保留的 opaque JSON-object blob 实现（默认空对象 "{}"，序列化时省略）。
struct EngineeringContent {
    // ── 已冻结映射 domain ──
    std::vector<ModelObject> objects;
    std::vector<ModelPage> presentation;
    std::vector<ModelAction> behaviorActions;
    std::vector<ModelRule> behaviorRules;
    std::vector<ModelAlarm> monitoringAlarms;
    std::vector<ModelTrendConfig> monitoringTrends;
    std::vector<ModelTagBinding> dataTagBindings;
    std::vector<AdapterMapping> dataAdapterMappings;

    // ── 未冻结 domain：opaque 保留（不增产品语义）──
    std::string settings;        // JSON object blob
    std::string definitions;     // JSON object blob
    std::string applications;    // JSON object blob
    std::string semantics;       // JSON object blob
    std::string resources;       // JSON object blob（工程自有资源描述集合）
    std::string releaseConfig;   // JSON object blob（环境无关发布意图）
    std::string provenance;      // JSON object blob（来源/导入/复制/迁移追踪入口）
};

}  // namespace huayan::domain::engineering

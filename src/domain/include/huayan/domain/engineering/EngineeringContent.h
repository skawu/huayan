#pragma once

#include <string>

namespace huayan::domain::engineering {

// EngineeringContent：ProjectDocument REQUIRED `content` 唯一一级工程子域组织（WBS-02 §2）。
// exactly 12 OPTIONAL domain slots，一级 closed core，一级不得出现第 13 个 canonical domain。
//
// Current→Target 语义归属（WBS-02 M1~M8，仅事实归属映射，不在本文件定义 item schema）：
//   objects      ← model.objects
//   data         ← model.tagBindings + model.adapterMappings
//   presentation ← model.pages
//   behavior     ← model.actions + model.rules
//   monitoring   ← model.alarms + model.trendConfigs
//   references   ← root assetReferences/deploymentProfileRef（落在 root references，见 ProjectDocument）
//
// WBS-02 §9：本 WBS 不定义各 domain 内 item 的完整字段级 JSON schema。因此 12 个
// canonical 一级 slot 一律采用 **opaque JSON-object 值**：值必须是合法 JSON object
// 文本（默认空对象 "{}"），内部结构由各 domain owner 在其子 schema 冻结，本契约只
// 保证一级 key 恰好 12 个、closed core、可 round-trip 无损保留（RapidJSON DOM opaque）。
//
// #2199 冻结契约（Review 5017686292 R5）：data/behavior/monitoring 不得把其 Existing
// 子结构（tagBindings/adapterMappings/actions/rules/alarms/trendConfigs）拆成新的
// 一级 domain；它们统一落在各自单一 slot 内。legacy model 扁平结构作为 C++ 内存兼容
// 结构存在，canonical 持久化只输出这 12 个 slot（R2）。
struct EngineeringContent {
    // exactly 12 OPTIONAL canonical domain slots，每 slot 为 opaque JSON-object 文本。
    // 序列化时为空对象（"{}"）可省略；非空时经 RapidJSON DOM 写入/读回，类型与内容
    // 无损 round-trip。
    std::string settings;        // 工程级环境无关设置
    std::string definitions;     // 本工程正式拥有的本地定义
    std::string objects;         // 对象实例/配置/Part-Relation 拓扑
    std::string applications;    // 工业应用实例/角色分配/实例配置
    std::string presentation;    // 页面/导航/组件实例/表现绑定
    std::string data;            // 数据源/Data Connection/Adapter 映射/数据语义绑定
    std::string behavior;        // Trigger/Condition/Rule/Action/Action Plan 配置
    std::string monitoring;      // Alarm/Trend/History/Diagnostic 设计定义与工程配置
    std::string semantics;       // 本体/语义映射选择与配置
    std::string resources;       // 工程自有资源逻辑清单/描述
    std::string releaseConfig;   // 环境无关发布意图
    std::string provenance;      // 来源/导入/复制/迁移追踪入口

    // 返回 12 个 canonical slot key 的冻结顺序（与 WBS-02 §2 一致）。
    static constexpr const char* kCanonicalSlotNames[12] = {
        "settings", "definitions", "objects", "applications", "presentation",
        "data", "behavior", "monitoring", "semantics", "resources",
        "releaseConfig", "provenance"};
};

}  // namespace huayan::domain::engineering

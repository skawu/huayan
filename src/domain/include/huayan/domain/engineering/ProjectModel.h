#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace huayan::domain::engineering {

/// 工程模型中单个对象
struct ModelObject {
    std::string id;
    std::string name;
    std::string type;
    std::string parentId;          /// 父对象 ID（空表示根对象）
};

/// 点位映射
struct ModelTagBinding {
    std::string tagId;
    std::string objectId;          /// 绑定的对象 ID
    std::string propertyName;
    std::string adapterId;         /// 适配器 ID
};

/// 页面定义
struct ModelPage {
    std::string id;
    std::string title;
    std::string layoutPath;
    std::vector<std::string> componentIds;
};

/// 动作定义
struct ModelAction {
    std::string id;
    std::string name;
    std::string actionType;
    std::string targetId;
};

/// 规则定义
struct ModelRule {
    std::string id;
    std::string name;
    std::string ruleType;          /// interlock / derived / conditional
    std::string expression;
};

/// 告警定义
struct ModelAlarm {
    std::string id;
    std::string name;
    std::string sourceTagId;
    std::string condition;
    std::string severity;
};

/// 趋势配置
struct ModelTrendConfig {
    std::string id;
    std::string tagId;
    std::int32_t sampleIntervalMs{1000};
    std::int32_t retentionPeriodSec{3600};
};

/// 接入映射: 适配器 -> 采集点
struct AdapterMapping {
    std::string adapterId;
    std::string protocol;
    std::vector<std::string> mappedTagIds;
};

/// 当前工程模型集合
struct ProjectModel {
    std::vector<ModelObject> objects;
    std::vector<ModelTagBinding> tagBindings;
    std::vector<ModelPage> pages;
    std::vector<ModelAction> actions;
    std::vector<ModelRule> rules;
    std::vector<ModelAlarm> alarms;
    std::vector<ModelTrendConfig> trendConfigs;
    std::vector<AdapterMapping> adapterMappings;
};

}  // namespace huayan::domain::engineering

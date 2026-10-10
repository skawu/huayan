// #973（TD-03）：canonical ProjectDocument → 运行时结构化读取（ingestion）。
//
// 冻结依据：LegacyProjectConverter（#960）将 legacy 字段单向映射入 canonical
// EngineeringContent 的 12 个 opaque slot（dataSources -> content.data 等）。
// 本头提供从 canonical 读回运行时结构化数据的有界助手，供 Runtime/Designer 等
// 消费者在迁移到 canonical 时使用。与 converter 方向相反，但同样零 Qt 依赖、
// 不静默丢失：slot 缺失或为空即视为空结果，不抛异常、不中止。
//
// 落点契约（与 converter 矩阵一致）：
//   * dataSources -> content.data["dataSources"]
// 后续可按需增补 tags / alarmRules / trendConfigs / pages 等读模型。

#ifndef HUAYAN_INFRASTRUCTURE_ENGINEERING_CANONICAL_PROJECT_READER_H
#define HUAYAN_INFRASTRUCTURE_ENGINEERING_CANONICAL_PROJECT_READER_H

#include <huayan/domain/engineering/ProjectDocument.h>

#include <rapidjson/document.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace huayan::infrastructure::engineering {

// 从 canonical content.data opaque JSON 抽取的数据源读模型。
// 字段与遗留 DataSourceNode 对齐（#973 迁移目标），但 Qt-free：
//   config / tagMappings 以 JSON 文本保留（协议特定，不在此拆结构）。
struct CanonicalDataSourceNode {
    std::string type;                          // mock / static / modbusTcp / modbusRtu / mqtt / opcua
    std::string id;                            // 唯一标识
    std::string label;                         // 显示标签
    bool enabled = true;                       // 是否启用
    std::string config;                        // 协议特定配置（JSON 文本，opaque）
    std::vector<std::string> tagMappings;      // tag 映射（每个元素为 JSON 对象文本）
    int pollingIntervalMs = 1000;              // 轮询间隔（毫秒）
};

// 从已序列化的 content.data JSON 文本抽取 dataSources 数组。
// 文本为空 / 解析失败 / 无 dataSources 成员 / 非数组 -> 返回空 vector。
// 单个元素非对象 -> 跳过（不影响其余元素）。绝不抛异常。
[[nodiscard]] inline std::vector<CanonicalDataSourceNode> extractDataSources(
    std::string_view contentDataJson)
{
    std::vector<CanonicalDataSourceNode> out;
    if (contentDataJson.empty()) return out;

    rapidjson::Document doc;
    doc.Parse(contentDataJson.data(), contentDataJson.size());
    if (doc.HasParseError() || !doc.IsObject()) return out;
    if (!doc.HasMember("dataSources") || !doc["dataSources"].IsArray()) return out;

    auto getStr = [&](const rapidjson::Value& v, const char* key) -> std::string {
        if (v.HasMember(key) && v[key].IsString())
            return std::string(v[key].GetString(), v[key].GetStringLength());
        return std::string{};
    };
    auto toJsonText = [](const rapidjson::Value& v) -> std::string {
        rapidjson::StringBuffer buf;
        rapidjson::Writer<rapidjson::StringBuffer> w(buf);
        v.Accept(w);
        return std::string(buf.GetString(), buf.GetSize());
    };

    for (const auto& v : doc["dataSources"].GetArray()) {
        if (!v.IsObject()) continue;
        CanonicalDataSourceNode node;
        node.type = getStr(v, "type");
        node.id = getStr(v, "id");
        node.label = getStr(v, "label");
        if (v.HasMember("enabled") && v["enabled"].IsBool())
            node.enabled = v["enabled"].GetBool();
        if (v.HasMember("pollingIntervalMs") && v["pollingIntervalMs"].IsInt())
            node.pollingIntervalMs = v["pollingIntervalMs"].GetInt();
        if (v.HasMember("config") && v["config"].IsObject())
            node.config = toJsonText(v["config"]);
        if (v.HasMember("tagMappings") && v["tagMappings"].IsArray()) {
            for (const auto& m : v["tagMappings"].GetArray()) {
                if (!m.IsObject()) continue;
                node.tagMappings.push_back(toJsonText(m));
            }
        }
        out.push_back(std::move(node));
    }
    return out;
}

// 便捷重载：直接从 canonical ProjectDocument 抽取。
[[nodiscard]] inline std::vector<CanonicalDataSourceNode> extractDataSources(
    const ::huayan::domain::engineering::ProjectDocument& doc)
{
    return extractDataSources(doc.content.data);
}

// ── 通用辅助：RapidJSON value → JSON 文本（opaque 保留，不丢类型）────
namespace {
inline std::string jsonValueToText(const rapidjson::Value& v)
{
    rapidjson::StringBuffer buf;
    rapidjson::Writer<rapidjson::StringBuffer> w(buf);
    v.Accept(w);
    return std::string(buf.GetString(), buf.GetSize());
}
}  // namespace

// 从 canonical content.data opaque JSON 抽取的标签读模型。
// 镜像 legacy ProjectTagModel 形状（#973 迁移目标），但 Qt-free；
// `value` 以 JSON 文本保留（QVariant 不进入标准 C++）。
struct CanonicalProjectTag {
    std::string name;
    std::string dataType = "double";
    std::string valueJson;        // 标签值（opaque JSON 文本；legacy QVariant 值不进入标准 C++）
    std::string description;
    bool isValid = true;
};

// 从已序列化的 content.data JSON 文本抽取 tags 数组。
// 文本为空 / 解析失败 / 无 tags 成员 / 非数组 -> 返回空 vector；单个非对象元素跳过。
[[nodiscard]] inline std::vector<CanonicalProjectTag> extractTags(
    std::string_view contentDataJson)
{
    std::vector<CanonicalProjectTag> out;
    if (contentDataJson.empty()) return out;

    rapidjson::Document doc;
    doc.Parse(contentDataJson.data(), contentDataJson.size());
    if (doc.HasParseError() || !doc.IsObject()) return out;
    if (!doc.HasMember("tags") || !doc["tags"].IsArray()) return out;

    auto getStr = [&](const rapidjson::Value& v, const char* key) -> std::string {
        if (v.HasMember(key) && v[key].IsString())
            return std::string(v[key].GetString(), v[key].GetStringLength());
        return std::string{};
    };

    for (const auto& v : doc["tags"].GetArray()) {
        if (!v.IsObject()) continue;
        CanonicalProjectTag tag;
        tag.name = getStr(v, "name");
        tag.dataType = (v.HasMember("dataType") && v["dataType"].IsString())
                           ? getStr(v, "dataType")
                           : std::string("double");
        if (v.HasMember("value")) tag.valueJson = jsonValueToText(v["value"]);
        tag.description = getStr(v, "description");
        if (v.HasMember("isValid") && v["isValid"].IsBool())
            tag.isValid = v["isValid"].GetBool();
        out.push_back(std::move(tag));
    }
    return out;
}

// 便捷重载：直接从 canonical ProjectDocument 抽取 tags。
[[nodiscard]] inline std::vector<CanonicalProjectTag> extractTags(
    const ::huayan::domain::engineering::ProjectDocument& doc)
{
    return extractTags(doc.content.data);
}

// pages 数量（仅统计，用于启动日志）；无 presentation / 无 pages 数组 -> 0。
[[nodiscard]] inline std::size_t extractPageCount(
    std::string_view contentPresentationJson)
{
    if (contentPresentationJson.empty()) return 0;
    rapidjson::Document doc;
    doc.Parse(contentPresentationJson.data(), contentPresentationJson.size());
    if (doc.HasParseError() || !doc.IsObject()) return 0;
    if (!doc.HasMember("pages") || !doc["pages"].IsArray()) return 0;
    return doc["pages"].GetArray().Size();
}

[[nodiscard]] inline std::size_t extractPageCount(
    const ::huayan::domain::engineering::ProjectDocument& doc)
{
    return extractPageCount(doc.content.presentation);
}

// 从 canonical content.monitoring opaque JSON 抽取的告警规则读模型。
// 镜像 legacy alarmRules 形状（#973 迁移目标），但 Qt-free；
// 仅做数据抽取，转换为 huayan::runtime::alarm::AlarmRule 由调用方（Qt 上下文）完成
// （Alarm 服务实现属 #973 不做范围，不在此迁移）。
struct CanonicalAlarmRule {
    std::string id;
    std::string tagName;
    std::string condition;     // ">" / "<" / ">=" / "<=" / "==" / "!="
    double threshold = 0.0;
    std::string priority;      // "low" / "medium" / "high" / "critical"
    std::string message;
    bool enabled = true;
    double hysteresis = 0.0;
};

// 抽取 alarmRules（canonical 落点：content.monitoring["alarmRules"]）。
// 文本为空 / 解析失败 / 无 alarmRules 数组 -> 返回空 vector。
[[nodiscard]] inline std::vector<CanonicalAlarmRule> extractAlarmRules(
    std::string_view contentMonitoringJson)
{
    std::vector<CanonicalAlarmRule> out;
    if (contentMonitoringJson.empty()) return out;

    rapidjson::Document doc;
    doc.Parse(contentMonitoringJson.data(), contentMonitoringJson.size());
    if (doc.HasParseError() || !doc.IsObject()) return out;
    if (!doc.HasMember("alarmRules") || !doc["alarmRules"].IsArray()) return out;

    auto getStr = [&](const rapidjson::Value& v, const char* key) -> std::string {
        if (v.HasMember(key) && v[key].IsString())
            return std::string(v[key].GetString(), v[key].GetStringLength());
        return std::string{};
    };

    for (const auto& v : doc["alarmRules"].GetArray()) {
        if (!v.IsObject()) continue;
        CanonicalAlarmRule rule;
        rule.id = getStr(v, "id");
        rule.tagName = getStr(v, "tagName");
        rule.condition = getStr(v, "condition");
        if (v.HasMember("threshold") && v["threshold"].IsNumber())
            rule.threshold = v["threshold"].GetDouble();
        rule.priority = getStr(v, "priority");
        rule.message = getStr(v, "message");
        if (v.HasMember("enabled") && v["enabled"].IsBool())
            rule.enabled = v["enabled"].GetBool();
        if (v.HasMember("hysteresis") && v["hysteresis"].IsNumber())
            rule.hysteresis = v["hysteresis"].GetDouble();
        out.push_back(std::move(rule));
    }
    return out;
}

[[nodiscard]] inline std::vector<CanonicalAlarmRule> extractAlarmRules(
    const ::huayan::domain::engineering::ProjectDocument& doc)
{
    return extractAlarmRules(doc.content.monitoring);
}

// 从 canonical content.monitoring opaque JSON 抽取的趋势采样配置读模型。
// 镜像 legacy trendConfig / trendConfigs 形状（#973 迁移目标），但 Qt-free；
// 仅做数据抽取，转换为 huayan::runtime::trend::TrendConfig 由调用方（Qt 上下文）完成
// （Trend/History 服务实现属 #973 不做范围，不在此迁移）。
// 注意：legacy 别名 trendConfig 与 trendConfigs 互斥，converter 已归一化为 trendConfigs。
struct CanonicalTrendConfig {
    std::string id;                  // 唯一标识（必填）
    std::string tagName;             // 关联标签（必填）
    std::string label;               // 显示标签
    int sampleIntervalMs = 1000;     // 采样间隔（毫秒）
    int maxSamples = 3600;           // 最大样本数
    std::string color;               // 曲线颜色
    bool enabled = true;
    std::string unit;                // 单位
    double scaleMin = 0.0;
    double scaleMax = 100.0;
};

// 抽取 trendConfigs（canonical 落点：content.monitoring["trendConfigs"]）。
// 文本为空 / 解析失败 / 无 trendConfigs 数组 -> 返回空 vector；单个非对象元素跳过。
[[nodiscard]] inline std::vector<CanonicalTrendConfig> extractTrendConfigs(
    std::string_view contentMonitoringJson)
{
    std::vector<CanonicalTrendConfig> out;
    if (contentMonitoringJson.empty()) return out;

    rapidjson::Document doc;
    doc.Parse(contentMonitoringJson.data(), contentMonitoringJson.size());
    if (doc.HasParseError() || !doc.IsObject()) return out;
    if (!doc.HasMember("trendConfigs") || !doc["trendConfigs"].IsArray()) return out;

    auto getStr = [&](const rapidjson::Value& v, const char* key) -> std::string {
        if (v.HasMember(key) && v[key].IsString())
            return std::string(v[key].GetString(), v[key].GetStringLength());
        return std::string{};
    };

    for (const auto& v : doc["trendConfigs"].GetArray()) {
        if (!v.IsObject()) continue;
        CanonicalTrendConfig cfg;
        cfg.id = getStr(v, "id");
        cfg.tagName = getStr(v, "tagName");
        cfg.label = getStr(v, "label");
        if (v.HasMember("sampleIntervalMs") && v["sampleIntervalMs"].IsInt())
            cfg.sampleIntervalMs = v["sampleIntervalMs"].GetInt();
        if (v.HasMember("maxSamples") && v["maxSamples"].IsInt())
            cfg.maxSamples = v["maxSamples"].GetInt();
        cfg.color = getStr(v, "color");
        if (v.HasMember("enabled") && v["enabled"].IsBool())
            cfg.enabled = v["enabled"].GetBool();
        cfg.unit = getStr(v, "unit");
        if (v.HasMember("scaleMin") && v["scaleMin"].IsNumber())
            cfg.scaleMin = v["scaleMin"].GetDouble();
        if (v.HasMember("scaleMax") && v["scaleMax"].IsNumber())
            cfg.scaleMax = v["scaleMax"].GetDouble();
        out.push_back(std::move(cfg));
    }
    return out;
}

[[nodiscard]] inline std::vector<CanonicalTrendConfig> extractTrendConfigs(
    const ::huayan::domain::engineering::ProjectDocument& doc)
{
    return extractTrendConfigs(doc.content.monitoring);
}

}  // namespace huayan::infrastructure::engineering

#endif  // HUAYAN_INFRASTRUCTURE_ENGINEERING_CANONICAL_PROJECT_READER_H

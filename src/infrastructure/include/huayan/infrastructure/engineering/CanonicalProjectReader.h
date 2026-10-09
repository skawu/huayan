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

}  // namespace huayan::infrastructure::engineering

#endif  // HUAYAN_INFRASTRUCTURE_ENGINEERING_CANONICAL_PROJECT_READER_H

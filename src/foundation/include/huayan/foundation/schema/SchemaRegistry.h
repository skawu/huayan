#pragma once

#include <rapidjson/document.h>
#include <rapidjson/error/en.h>
#include <rapidjson/schema.h>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace huayan::foundation::schema {

// 基于 rapidjson 的 schema 接线工具集。
//
// 背景约束：
//   * rapidjson 的 SchemaDocument 仅实现 JSON Schema **draft-04**。本仓库
//     schemas/ 下的契约多为 draft-2020-12，其中使用 `$defs` / `$ref`（含跨文件
//     `$ref`）的 schema 无法被 rapidjson 校验，且 SchemaDocument 构造遇到不支持
//     的关键字会走 RAPIDJSON_ASSERT 直接 abort()，而非抛异常。
//   * 因此这里采用“探测降级”策略：若 schema 含 `$defs` / `$ref`，则仅做顶层
//     required 字段存在性检查（纯 DOM，绝不构造 SchemaDocument，避免进程崩溃）；
//     否则走完整 rapidjson SchemaDocument 校验。
//   * 运行时通过环境变量 HUAYAN_SCHEMA_DIR 定位 schema 根目录；未设置时所有校验
//     自动跳过（Skipped），不影响服务启动。

enum class SchemaCheckStatus {
    Skipped,          // 未配置 HUAYAN_SCHEMA_DIR，跳过
    SchemaLoadError,  // schema 文件无法读取/解析
    DocParseError,    // 待校验文档解析失败
    Valid,            // 通过校验
    Invalid           // 未通过校验（detail 含原因）
};

inline const char* schemaCheckStatusName(SchemaCheckStatus s)
{
    switch (s) {
    case SchemaCheckStatus::Skipped: return "Skipped";
    case SchemaCheckStatus::SchemaLoadError: return "SchemaLoadError";
    case SchemaCheckStatus::DocParseError: return "DocParseError";
    case SchemaCheckStatus::Valid: return "Valid";
    case SchemaCheckStatus::Invalid: return "Invalid";
    }
    return "Unknown";
}

// 从环境变量 HUAYAN_SCHEMA_DIR 解析 schema 根目录；未设置时回退到随安装/构建分发的
// 内置 schema 目录（HUAYAN_DEFAULT_SCHEMA_DIR），使普通用户无需手动环境变量即可获得
// 真实、已签发的 canonical schema 校验。仅当二者皆缺失时返回空路径（调用方 fail-closed）。
inline std::filesystem::path schemaDirFromEnv()
{
    const char* v = std::getenv("HUAYAN_SCHEMA_DIR");
    if (v != nullptr && v[0] != '\0') {
        return std::filesystem::path(v);
    }
#ifdef HUAYAN_DEFAULT_SCHEMA_DIR
    return std::filesystem::path(HUAYAN_DEFAULT_SCHEMA_DIR);
#else
    return std::filesystem::path();
#endif
}

// 递归探测 schema 是否使用了 rapidjson(draft-04) 不支持的特性：
// 任意位置的 "$defs" 或 "$ref" 关键字。
inline bool usesUnsupportedRefs(const rapidjson::Value& v)
{
    if (!v.IsObject() && !v.IsArray()) return false;
    if (v.IsObject()) {
        for (auto it = v.MemberBegin(); it != v.MemberEnd(); ++it) {
            const std::string key(it->name.GetString(), it->name.GetStringLength());
            if (key == "$defs" || key == "$ref") return true;
            if (usesUnsupportedRefs(it->value)) return true;
        }
    } else {
        for (auto it = v.Begin(); it != v.End(); ++it) {
            if (usesUnsupportedRefs(*it)) return true;
        }
    }
    return false;
}

// 从 schema 根对象收集顶层 "required" 字符串键列表。
inline std::vector<std::string> topLevelRequired(const rapidjson::Value& schema)
{
    std::vector<std::string> out;
    if (!schema.IsObject()) return out;
    const auto it = schema.FindMember("required");
    if (it == schema.MemberEnd() || !it->value.IsArray()) return out;
    for (const auto& e : it->value.GetArray()) {
        if (e.IsString()) out.emplace_back(e.GetString(), e.GetStringLength());
    }
    return out;
}

// 用 schema 文件校验 JSON 文档。
//   schemaRelPath : 相对 HUAYAN_SCHEMA_DIR 的 schema 路径
//   docJson       : 待校验文档文本
//   detail        : 输出错误详情（失败时）
// 返回值见 SchemaCheckStatus。本函数不抛异常、不 abort。
inline SchemaCheckStatus validateDocument(
    const std::filesystem::path& schemaRelPath,
    std::string_view docJson,
    std::string& detail)
{
    detail.clear();
    const auto dir = schemaDirFromEnv();
    if (dir.empty()) return SchemaCheckStatus::Skipped;

    const auto schemaPath = dir / schemaRelPath;
    std::ifstream in(schemaPath, std::ios::binary);
    if (!in) {
        detail = "无法打开 schema 文件: " + schemaPath.string();
        return SchemaCheckStatus::SchemaLoadError;
    }
    std::stringstream ss;
    ss << in.rdbuf();
    const std::string schemaStr = ss.str();

    rapidjson::Document schemaDoc;
    schemaDoc.Parse(schemaStr.data(), schemaStr.size());
    if (schemaDoc.HasParseError()) {
        detail = std::string("schema 解析失败: ")
            + rapidjson::GetParseError_En(schemaDoc.GetParseError());
        return SchemaCheckStatus::SchemaLoadError;
    }

    rapidjson::Document doc;
    doc.Parse(docJson.data(), docJson.size());
    if (doc.HasParseError()) {
        detail = std::string("文档解析失败: ")
            + rapidjson::GetParseError_En(doc.GetParseError());
        return SchemaCheckStatus::DocParseError;
    }

    // 降级分支：rapidjson 无法处理 $defs/$ref，仅做顶层 required 存在性检查。
    if (usesUnsupportedRefs(schemaDoc)) {
        if (!doc.IsObject()) {
            detail = "待校验文档根必须是对象";
            return SchemaCheckStatus::Invalid;
        }
        for (const auto& key : topLevelRequired(schemaDoc)) {
            if (!doc.HasMember(key.c_str())) {
                detail = "缺少必需字段: " + key;
                return SchemaCheckStatus::Invalid;
            }
        }
        return SchemaCheckStatus::Valid;
    }

    // 完整分支：rapidjson SchemaDocument 校验（已排除 $defs/$ref，不会 abort）。
    rapidjson::SchemaDocument schema(schemaDoc);
    rapidjson::SchemaValidator validator(schema);
    if (doc.Accept(validator)) return SchemaCheckStatus::Valid;

    detail = "校验失败关键字: " + std::string(validator.GetInvalidSchemaKeyword());
    return SchemaCheckStatus::Invalid;
}

}  // namespace huayan::foundation::schema

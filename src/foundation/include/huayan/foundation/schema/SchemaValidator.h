#pragma once

#include <rapidjson/document.h>
#include <rapidjson/error/en.h>
#include <rapidjson/schema.h>

#include <filesystem>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace huayan::foundation::schema {

// 基于 rapidjson 的 JSON Schema 校验工具（header-only，供各 hy-service-* 校验
// 输入/持久化 JSON 是否符合 schemas/ 下的契约）。
//
// 用法示例：
//   SchemaValidator v;
//   if (!v.loadFromFile("schemas/project/project.schema.json")) {
//       std::cerr << v.lastError() << "\n";
//       return;
//   }
//   rapidjson::Document doc;
//   doc.Parse(input.data(), input.size());
//   if (!v.validate(doc)) {
//       for (const auto& e : v.errors()) std::cerr << e << "\n";
//   }
class SchemaValidator {
public:
    // 从字符串加载 schema；失败信息见 lastError()
    bool loadFromString(std::string_view schemaContent)
    {
        m_schemaDoc.Parse(schemaContent.data(), schemaContent.size());
        if (m_schemaDoc.HasParseError()) {
            m_lastError = std::string("schema 解析失败: ")
                + rapidjson::GetParseError_En(m_schemaDoc.GetParseError());
            m_schema.reset();
            return false;
        }
        if (!m_schemaDoc.IsObject()) {
            m_lastError = "schema 根必须是 JSON 对象";
            m_schema.reset();
            return false;
        }
        m_schema = std::make_unique<rapidjson::SchemaDocument>(m_schemaDoc);
        m_lastError.clear();
        return true;
    }

    // 从文件加载 schema（路径须为已解析的绝对/相对路径）
    bool loadFromFile(const std::filesystem::path& path)
    {
        std::ifstream in(path, std::ios::binary);
        if (!in) {
            m_lastError = "无法打开 schema 文件: " + path.string();
            m_schema.reset();
            return false;
        }
        std::stringstream ss;
        ss << in.rdbuf();
        return loadFromString(ss.str());
    }

    // 校验 doc 是否符合已加载的 schema；不通过时细节见 errors()
    bool validate(const rapidjson::Value& doc)
    {
        m_errors.clear();
        if (!m_schema) {
            m_lastError = "schema 未加载";
            return false;
        }
        rapidjson::SchemaValidator validator(*m_schema);
        if (doc.Accept(validator)) {
            m_lastError.clear();
            return true;
        }
        const std::string msg =
            "schema 路径: " + validator.GetInvalidSchemaPointer().ToString()
            + " ; 文档路径: " + validator.GetInvalidDocumentPointer().ToString()
            + " ; 关键字: " + validator.GetInvalidSchemaKeyword();
        m_errors.push_back(msg);
        m_lastError = msg;
        return false;
    }

    const std::vector<std::string>& errors() const { return m_errors; }
    const std::string& lastError() const { return m_lastError; }

private:
    rapidjson::Document m_schemaDoc;  // 持有 schema DOM，SchemaDocument 引用之
    std::unique_ptr<rapidjson::SchemaDocument> m_schema;
    std::vector<std::string> m_errors;
    std::string m_lastError;
};

// 便捷函数：用 schema 文件校验 JSON 文本。
// 返回 (是否通过, 错误列表)；schema 自身加载失败也返回 (false, [...])。
inline std::pair<bool, std::vector<std::string>> validateJsonAgainstSchema(
    const std::filesystem::path& schemaPath, std::string_view jsonContent)
{
    SchemaValidator v;
    if (!v.loadFromFile(schemaPath)) {
        return {false, {v.lastError()}};
    }
    rapidjson::Document doc;
    doc.Parse(jsonContent.data(), jsonContent.size());
    if (doc.HasParseError()) {
        return {false,
            {std::string("JSON 解析失败: ")
                + rapidjson::GetParseError_En(doc.GetParseError())}};
    }
    if (!doc.IsObject()) {
        return {false, {"待校验 JSON 根必须是对象"}};
    }
    const bool ok = v.validate(doc);
    return {ok, v.errors()};
}

}  // namespace huayan::foundation::schema

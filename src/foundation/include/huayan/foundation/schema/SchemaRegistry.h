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
#include <utility>
#include <vector>

namespace huayan::foundation::schema {

// 基于 rapidjson 的 schema 接线工具集。
//
// 背景约束：
//   * rapidjson 的 SchemaDocument 仅实现 JSON Schema **draft-04**。本仓库
//     schemas/ 下的契约多为 draft-2020-12，其中使用 `$defs` / `$ref`（含跨文件
//     `$ref`）的 schema 无法被 rapidjson 校验，且 SchemaDocument 构造遇到不支持
//     的关键字会走 RAPIDJSON_ASSERT 直接 abort()，而非抛异常。
//   * 因此这里先把本仓库实际使用的本地/相对文件 `$defs` + `$ref` 内联展开为
//     rapidjson(draft-04) 可完整校验的等价 schema；展开不成功（悬空引用、
//     未知引用形态、循环引用、文件损坏）一律返回 SchemaLoadError，绝不明知
//     无法完整校验却降级为部分检查并返回 Valid。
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

// 解析 JSON Pointer（只支持对象路径；本仓库 schema 的引用均为命名定义）。
inline const rapidjson::Value* resolveJsonPointer(const rapidjson::Value& root,
                                                  std::string_view pointer)
{
    if (!pointer.empty() && pointer.front() == '#') pointer.remove_prefix(1);
    const rapidjson::Value *current = &root;
    while (!pointer.empty()) {
        if (pointer.front() != '/') return nullptr;
        pointer.remove_prefix(1);
        const auto pos = pointer.find('/');
        std::string token(pointer.substr(0, pos));
        for (std::size_t i = 0; i + 1 < token.size(); ++i) {
            if (token[i] == '~' && token[i + 1] == '1') {
                token.replace(i, 2, "/");
            } else if (token[i] == '~' && token[i + 1] == '0') {
                token.replace(i, 2, "~");
            }
        }
        if (!current->IsObject() || !current->HasMember(token.c_str())) return nullptr;
        current = &(*current)[token.c_str()];
        if (pos == std::string_view::npos) break;
        // Keep the separator so the next iteration still starts with '/'.
        pointer.remove_prefix(pos);
    }
    return current;
}

inline bool loadSchemaDocument(const std::filesystem::path& path,
                               rapidjson::Document& out, std::string& detail)
{
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        detail = "无法打开引用的 schema: " + path.string();
        return false;
    }
    std::stringstream ss;
    ss << in.rdbuf();
    const std::string raw = ss.str();
    out.Parse(raw.data(), raw.size());
    if (out.HasParseError()) {
        detail = "引用的 schema 解析失败: " + path.string() + ": "
            + rapidjson::GetParseError_En(out.GetParseError());
        return false;
    }
    return true;
}

// 把 draft-2020-12 的本地/相对文件 $defs/$ref 内联展开成 draft-04 等价 schema。
// 任何无法证明等价的引用都返回 false，由调用方 fail-closed。
inline bool normalizeSchemaNode(rapidjson::Value& node,
                                const rapidjson::Value& root,
                                const std::filesystem::path& currentPath,
                                rapidjson::Document::AllocatorType& alloc,
                                std::vector<std::string>& refStack,
                                std::string& detail, int depth)
{
    if (depth > 64) {
        detail = "schema $ref 嵌套过深";
        return false;
    }

    if (node.IsObject()) {
        if (node.HasMember("$ref")) {
            const auto& refValue = node["$ref"];
            if (!refValue.IsString()) {
                detail = "$ref 必须是字符串";
                return false;
            }
            const std::string ref(refValue.GetString(), refValue.GetStringLength());
            const std::string refKey = currentPath.string() + "|" + ref;
            for (const auto& active : refStack) {
                if (active == refKey) {
                    detail = "检测到循环 $ref: " + ref;
                    return false;
                }
            }
            refStack.push_back(refKey);

            const auto applyTarget = [&](const rapidjson::Value& target,
                                         const rapidjson::Value& targetRoot,
                                         const std::filesystem::path& targetPath) {
                node = rapidjson::Value(target, alloc);
                return normalizeSchemaNode(node, targetRoot, targetPath,
                                           alloc, refStack, detail, depth + 1);
            };

            bool ok = false;
            if (ref.rfind("#/$defs/", 0) == 0) {
                const auto* target = resolveJsonPointer(root, std::string_view(ref).substr(1));
                if (target == nullptr) {
                    detail = "悬空本地 $ref: " + ref;
                } else {
                    ok = applyTarget(*target, root, currentPath);
                }
            } else if (ref.front() != '#') {
                const auto hash = ref.find('#');
                const std::string pathPart = ref.substr(0, hash);
                std::string fragment = hash == std::string::npos
                    ? std::string() : ref.substr(hash + 1);
                if (!fragment.empty() && fragment.front() == '/') fragment.erase(fragment.begin());
                if (pathPart.empty()
                    || pathPart.rfind("http://", 0) == 0
                    || pathPart.rfind("https://", 0) == 0) {
                    detail = "不支持的远程 $ref: " + ref;
                } else {
                    const auto extPath = (currentPath.parent_path() / pathPart).lexically_normal();
                    rapidjson::Document extDoc;
                    if (!loadSchemaDocument(extPath, extDoc, detail)) {
                        ok = false;
                    } else if (fragment.empty()) {
                        ok = applyTarget(extDoc, extDoc, extPath);
                    } else if (fragment.rfind("$defs/", 0) == 0) {
                        const auto* target = resolveJsonPointer(extDoc, "/" + fragment);
                        if (target == nullptr) {
                            detail = "悬空跨文件 $ref: " + ref;
                        } else {
                            ok = applyTarget(*target, extDoc, extPath);
                        }
                    } else {
                        detail = "不支持的跨文件 $ref 片段: " + ref;
                    }
                }
            } else {
                detail = "不支持的本地 $ref: " + ref;
            }

            refStack.pop_back();
            return ok;
        }

        std::vector<std::string> keys;
        keys.reserve(node.MemberCount());
        for (auto it = node.MemberBegin(); it != node.MemberEnd(); ++it) {
            keys.emplace_back(it->name.GetString(), it->name.GetStringLength());
        }
        for (const auto& key : keys) {
            if (key == "$defs") continue;  // inlined at every use site; never validated directly
            auto it = node.FindMember(key.c_str());
            if (it == node.MemberEnd()) continue;
            if (!normalizeSchemaNode(it->value, root, currentPath,
                                     alloc, refStack, detail, depth + 1)) return false;
        }
        if (node.HasMember("$defs")) node.RemoveMember("$defs");
    } else if (node.IsArray()) {
        for (auto& item : node.GetArray()) {
            if (!normalizeSchemaNode(item, root, currentPath,
                                     alloc, refStack, detail, depth + 1)) return false;
        }
    }
    return true;
}

inline bool normalizeDraft2020Refs(rapidjson::Document& schemaDoc,
                                   const std::filesystem::path& schemaPath,
                                   std::string& detail)
{
    if (!usesUnsupportedRefs(schemaDoc)) return true;
    std::vector<std::string> refStack;
    if (!normalizeSchemaNode(schemaDoc, schemaDoc, schemaPath,
                             schemaDoc.GetAllocator(), refStack, detail, 0)) {
        detail = "无法展开 schema 的 $defs/$ref（" + schemaPath.string() + "）: " + detail;
        return false;
    }
    if (usesUnsupportedRefs(schemaDoc)) {
        detail = "schema 仍含未展开的 $defs/$ref: " + schemaPath.string();
        return false;
    }
    return true;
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

    // 只内联本仓库可证明等价的引用；无法展开时 fail-closed，绝不降级为
    // 顶层 required 检查后返回 Valid。
    if (!normalizeDraft2020Refs(schemaDoc, schemaPath, detail)) {
        return SchemaCheckStatus::SchemaLoadError;
    }

    // 完整分支：rapidjson SchemaDocument 校验（已排除 $defs/$ref，不会 abort）。
    rapidjson::SchemaDocument schema(schemaDoc);
    rapidjson::SchemaValidator validator(schema);
    if (doc.Accept(validator)) return SchemaCheckStatus::Valid;

    detail = "校验失败关键字: " + std::string(validator.GetInvalidSchemaKeyword());
    return SchemaCheckStatus::Invalid;
}

}  // namespace huayan::foundation::schema

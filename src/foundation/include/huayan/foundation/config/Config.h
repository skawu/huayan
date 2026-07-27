#pragma once

#include <rapidjson/document.h>
#include <rapidjson/error/en.h>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <regex>
#include <sstream>
#include <string>
#include <string_view>

namespace huayan::foundation::config {

// 简单配置加载器：基于 rapidjson（第三方 JSON 库，不重复造轮子）。
//
// 能力：
//  - 从文件或字符串加载 JSON；
//  - 展开 ${ENV_VAR} 与 $ENV_VAR 形式的环境变量占位符；
//  - 类型化读取（string / bool / int / double），缺失或类型不符时返回默认值；
//  - 支持点分嵌套键（如 "storage.root"）。
//
// 用法示例：
//   auto cfg = Config::loadFromFile("config/default.json");
//   auto root = cfg.getStringExpanded("storageRoot",
//       "/userdata/huayan/projects");  // 支持 ${ENV} 替换
//   auto port = cfg.getInt("port", 8080);
class Config {
public:
    // 从文件加载；文件不存在或解析失败抛 std::runtime_error
    static Config loadFromFile(const std::filesystem::path& path)
    {
        std::ifstream in(path, std::ios::binary);
        if (!in) {
            throw std::runtime_error("无法打开配置文件: " + path.string());
        }
        std::stringstream ss;
        ss << in.rdbuf();
        return loadFromString(ss.str());
    }

    // 从字符串加载；解析失败或根非对象抛 std::runtime_error
    static Config loadFromString(std::string_view content)
    {
        rapidjson::Document doc;
        doc.Parse(content.data(), content.size());
        if (doc.HasParseError()) {
            throw std::runtime_error(
                std::string("JSON 解析失败: ")
                + rapidjson::GetParseError_En(doc.GetParseError()));
        }
        if (!doc.IsObject()) {
            throw std::runtime_error("配置根必须是 JSON 对象");
        }
        return Config(std::move(doc));
    }

    // 展开字符串中的环境变量占位符 ${VAR} 或 $VAR；未设置的变量替换为空串
    static std::string expandEnv(std::string_view value)
    {
        static const std::regex re(R"(\$\{([^}]+)\}|\$([A-Za-z_][A-Za-z0-9_]*))");
        const std::string input(value);
        std::string out;
        std::string::const_iterator start = input.cbegin();
        std::smatch m;
        while (std::regex_search(start, input.cend(), m, re)) {
            out += m.prefix().str();
            const std::string name = m[1].matched ? m[1].str() : m[2].str();
            if (const char* env = std::getenv(name.c_str())) {
                out.append(env);
            }
            start = m.suffix().first;
        }
        out.append(start, input.cend());
        return out;
    }

    std::string getString(std::string_view key,
        std::string_view defaultValue = "") const
    {
        if (const auto* v = find(key)) {
            if (v->IsString()) {
                return std::string(v->GetString(), v->GetStringLength());
            }
        }
        return std::string(defaultValue);
    }

    // 读取字符串并展开其中的环境变量占位符
    std::string getStringExpanded(std::string_view key,
        std::string_view defaultValue = "") const
    {
        return expandEnv(getString(key, defaultValue));
    }

    bool getBool(std::string_view key, bool defaultValue = false) const
    {
        if (const auto* v = find(key)) {
            if (v->IsBool()) {
                return v->GetBool();
            }
        }
        return defaultValue;
    }

    long long getInt(std::string_view key, long long defaultValue = 0) const
    {
        if (const auto* v = find(key)) {
            if (v->IsInt64()) {
                return v->GetInt64();
            }
            if (v->IsUint64()) {
                return static_cast<long long>(v->GetUint64());
            }
        }
        return defaultValue;
    }

    double getDouble(std::string_view key, double defaultValue = 0.0) const
    {
        if (const auto* v = find(key)) {
            if (v->IsNumber()) {
                return v->GetDouble();
            }
        }
        return defaultValue;
    }

    bool contains(std::string_view key) const { return find(key) != nullptr; }

    // 原始 DOM 访问（高级用法）
    const rapidjson::Document& document() const { return m_doc; }

private:
    explicit Config(rapidjson::Document doc) : m_doc(std::move(doc)) {}

    // 按点分路径定位 Value；找不到返回 nullptr
    const rapidjson::Value* find(std::string_view key) const
    {
        const auto* cur = static_cast<const rapidjson::Value*>(&m_doc);
        std::string segment;
        std::size_t start = 0;
        while (true) {
            const std::size_t dot = key.find('.', start);
            const std::size_t len = (dot == std::string_view::npos)
                ? std::string_view::npos
                : dot - start;
            segment = std::string(key.substr(start, len));
            if (!cur->IsObject()) {
                return nullptr;
            }
            const auto it = cur->FindMember(segment.c_str());
            if (it == cur->MemberEnd()) {
                return nullptr;
            }
            cur = &it->value;
            if (dot == std::string_view::npos) {
                break;
            }
            start = dot + 1;
        }
        return cur;
    }

    rapidjson::Document m_doc;
};

}  // namespace huayan::foundation::config

#pragma once

#include <huayan/foundation/config/Config.h>

#include <cstdlib>
#include <memory>
#include <string>
#include <string_view>

namespace huayan::foundation::config {

// 服务通用命令行参数（--health-check / --print-config）
struct ServiceCli {
    bool healthCheck = false;
    bool printConfig = false;
};

inline ServiceCli parseServiceCli(int argc, char** argv)
{
    ServiceCli cli;
    for (int i = 1; i < argc; ++i) {
        const std::string a{argv[i]};
        if (a == "--health-check") {
            cli.healthCheck = true;
        } else if (a == "--print-config") {
            cli.printConfig = true;
        }
    }
    return cli;
}

// 配置提供器：环境变量为主，可选 JSON 文件覆盖。
// 若设置了 HUAYAN_CONFIG_FILE，则从该 JSON 加载；JSON 中字段优先于环境变量。
// JSON 值支持 ${ENV_VAR} 展开。未设置 HUAYAN_CONFIG_FILE 时退化为纯环境变量行为，
// 与改造前一致，向后兼容。
//
// 读取优先级：JSON 点分键（展开 ${ENV}）> 环境变量 > 默认值。
class ServiceConfigProvider {
public:
    ServiceConfigProvider()
    {
        if (const char* file = std::getenv("HUAYAN_CONFIG_FILE")) {
            m_cfg = std::make_unique<Config>(Config::loadFromFile(file));
        }
    }

    // 字符串：优先 JSON 点分键（展开 ${ENV}），其次环境变量，最后默认值
    std::string get(std::string_view jsonKey, const char* envName,
        std::string_view defaultValue) const
    {
        if (m_cfg && m_cfg->contains(jsonKey)) {
            return m_cfg->getStringExpanded(jsonKey, defaultValue);
        }
        if (const char* env = std::getenv(envName)) {
            return std::string(env);
        }
        return std::string(defaultValue);
    }

    long long getInt(std::string_view jsonKey, const char* envName,
        long long defaultValue) const
    {
        if (m_cfg && m_cfg->contains(jsonKey)) {
            return m_cfg->getInt(jsonKey, defaultValue);
        }
        if (const char* env = std::getenv(envName)) {
            try {
                return std::stoll(env);
            } catch (...) {
                // 非法数字保留默认
            }
        }
        return defaultValue;
    }

    bool getBool(std::string_view jsonKey, const char* envName,
        bool defaultValue) const
    {
        if (m_cfg && m_cfg->contains(jsonKey)) {
            return m_cfg->getBool(jsonKey, defaultValue);
        }
        if (const char* env = std::getenv(envName)) {
            const std::string v{env};
            return v == "true" || v == "1";
        }
        return defaultValue;
    }

    double getDouble(std::string_view jsonKey, const char* envName,
        double defaultValue) const
    {
        if (m_cfg && m_cfg->contains(jsonKey)) {
            return m_cfg->getDouble(jsonKey, defaultValue);
        }
        if (const char* env = std::getenv(envName)) {
            try {
                return std::stod(env);
            } catch (...) {
                // 非法数字保留默认
            }
        }
        return defaultValue;
    }

private:
    std::unique_ptr<Config> m_cfg;  // 为空表示未使用 JSON 文件
};

}  // namespace huayan::foundation::config

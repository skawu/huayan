#pragma once

#include <huayan/domain/runtime/RuntimeModels.h>
#include <unordered_map>

#include <chrono>
#include <memory>
#include <optional>
#include <sstream>
#include <string_view>
#include <vector>

namespace huayan::infrastructure::runtime {

template<typename T>
class RuntimeRepository {
public:
    explicit RuntimeRepository() { loadFromDisk(); }
    void save(const T& obj) { m_data[obj.instanceId] = obj; }
    std::optional<T> get(std::string_view id) const {
        auto it = m_data.find(std::string(id));
        if (it == m_data.end()) return std::nullopt;
        return it->second;
    }
    std::vector<T> list() const {
        std::vector<T> result;
        for (const auto& [_, v] : m_data) result.push_back(v);
        return result;
    }
    void remove(std::string_view id) { m_data.erase(std::string(id)); }

private:
    std::unordered_map<std::string, T> m_data;
    void loadFromDisk() { m_data.clear(); }
};

struct RuntimeServiceConfig {
    std::string serviceName{"hy-service-runtime-binding"};
    std::string srvRoot{"/userdata/huayan/runtime/binding"};
    std::string tempRoot{"/userdata/huayan/temp/runtime-binding"};
    bool healthCheckEnabled{true};
    std::string logLevel{"info"};
};

inline RuntimeServiceConfig loadRuntimeConfig(const char* srv) {
    return RuntimeServiceConfig{};
}

}  // namespace huayan::infrastructure::runtime

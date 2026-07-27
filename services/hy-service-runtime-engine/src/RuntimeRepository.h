#include <optional>
#pragma once
#include <filesystem>
#include <string>
#include <unordered_map>
#include <huayan/domain/runtime/RuntimeModels.h>

namespace huayan::infrastructure::runtime {

class RuntimeEngineRepository {
public:
    explicit RuntimeEngineRepository(std::filesystem::path instancesRoot, std::filesystem::path contextsRoot)
        : m_instancesRoot(std::move(instancesRoot)), m_contextsRoot(std::move(contextsRoot))
    {
        std::filesystem::create_directories(m_instancesRoot);
        std::filesystem::create_directories(m_contextsRoot);
        loadFromDisk();
    }

    void saveInstance(const domain::runtime::RuntimeInstance& obj) { m_instances[obj.instanceId] = obj; }
    std::optional<domain::runtime::RuntimeInstance> getInstance(std::string_view id) const {
        validateId(id, "instanceId");
        auto it = m_instances.find(std::string(id));
        if (it == m_instances.end()) return std::nullopt;
        return it->second;
    }
    std::vector<domain::runtime::RuntimeInstance> listInstances() const {
        std::vector<domain::runtime::RuntimeInstance> result;
        for (const auto& [_, v] : m_instances) result.push_back(v);
        return result;
    }

private:
    std::filesystem::path m_instancesRoot;
    std::filesystem::path m_contextsRoot;
    std::unordered_map<std::string, domain::runtime::RuntimeInstance> m_instances;

    void loadFromDisk() { m_instances.clear(); }
    static void validateId(std::string_view id, const char* label) {
        if (id.empty()) throw std::runtime_error(std::string("ENGINE_PARAM_ERROR: ") + label + " is empty");
        if (id.find('/') != std::string::npos) throw std::runtime_error(std::string("ENGINE_PARAM_ERROR: ") + label + " contains '/'");
        if (id.find('\\') != std::string::npos) throw std::runtime_error(std::string("ENGINE_PARAM_ERROR: ") + label + " contains '\\'");
        if (id.find("..") != std::string::npos) throw std::runtime_error(std::string("ENGINE_PARAM_ERROR: ") + label + " contains '..'");
    }
};

// 别名：RuntimeServiceImpl 使用 RuntimeRepository 作为类型名
// TODO：后续扩展 RuntimeEngineRepository 方法（loadPackage / registerAction / evaluateRule 等）
//       后移除此别名，改为直接实现完整 RuntimeRepository
using RuntimeRepository = RuntimeEngineRepository;

}  // namespace huayan::infrastructure::runtime

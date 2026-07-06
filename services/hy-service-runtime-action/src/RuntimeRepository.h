#include <optional>
#pragma once
#include <filesystem>
#include <string>
#include <unordered_map>
#include <huayan/domain/runtime/RuntimeModels.h>

namespace huayan::infrastructure::runtime {

class RuntimeActionRepository {
public:
    explicit RuntimeActionRepository(std::filesystem::path actionsRoot, std::filesystem::path executionsRoot)
        : m_actionsRoot(std::move(actionsRoot)), m_executionsRoot(std::move(executionsRoot))
    { loadFromDisk(); }

    void saveAction(const domain::runtime::RuntimeAction& a) { m_actions[a.actionId] = a; }
    std::optional<domain::runtime::RuntimeAction> getAction(std::string_view id) const {
        validateId(id, "actionId"); auto it = m_actions.find(std::string(id)); if (it == m_actions.end()) return std::nullopt; return it->second;
    }
    void saveExecution(const domain::runtime::ActionExecution& e) { m_executions[e.executionId] = e; }
    std::optional<domain::runtime::ActionExecution> getExecution(std::string_view id) const {
        validateId(id, "executionId"); auto it = m_executions.find(std::string(id)); if (it == m_executions.end()) return std::nullopt; return it->second;
    }

private:
    std::filesystem::path m_actionsRoot, m_executionsRoot;
    std::unordered_map<std::string, domain::runtime::RuntimeAction> m_actions;
    std::unordered_map<std::string, domain::runtime::ActionExecution> m_executions;
    void loadFromDisk() { m_actions.clear(); m_executions.clear(); }
    static void validateId(std::string_view id, const char* label) {
        if (id.empty()) throw std::runtime_error(std::string("ACTION_PARAM_ERROR: ") + label + " is empty");
        if (id.find('/') != std::string::npos) throw std::runtime_error(std::string("ACTION_PARAM_ERROR: ") + label + " contains '/'");
        if (id.find('\\') != std::string::npos) throw std::runtime_error(std::string("ACTION_PARAM_ERROR: ") + label + " contains '\\'");
        if (id.find("..") != std::string::npos) throw std::runtime_error(std::string("ACTION_PARAM_ERROR: ") + label + " contains '..'");
    }
};

}  // namespace huayan::infrastructure::runtime

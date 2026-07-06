#include <optional>
#pragma once
#include <filesystem>
#include <string>
#include <unordered_map>
#include <huayan/domain/runtime/RuntimeModels.h>

namespace huayan::infrastructure::runtime {

class RuntimeRuleRepository {
public:
    explicit RuntimeRuleRepository(std::filesystem::path rulesRoot, std::filesystem::path evaluationsRoot)
        : m_rulesRoot(std::move(rulesRoot)), m_evaluationsRoot(std::move(evaluationsRoot))
    { std::filesystem::create_directories(m_rulesRoot); std::filesystem::create_directories(m_evaluationsRoot); loadFromDisk(); }

    void saveRule(const domain::runtime::RuntimeRule& r) { m_rules[r.ruleId] = r; }
    std::optional<domain::runtime::RuntimeRule> getRule(std::string_view id) const {
        validateId(id, "ruleId"); auto it = m_rules.find(std::string(id)); if (it == m_rules.end()) return std::nullopt; return it->second;
    }
    std::vector<domain::runtime::RuntimeRule> listRules() const {
        std::vector<domain::runtime::RuntimeRule> r; for (const auto& [_, v] : m_rules) r.push_back(v); return r;
    }

private:
    std::filesystem::path m_rulesRoot, m_evaluationsRoot;
    std::unordered_map<std::string, domain::runtime::RuntimeRule> m_rules;
    void loadFromDisk() { m_rules.clear(); }
    static void validateId(std::string_view id, const char* label) {
        if (id.empty()) throw std::runtime_error(std::string("RULE_PARAM_ERROR: ") + label + " is empty");
        if (id.find('/') != std::string::npos) throw std::runtime_error(std::string("RULE_PARAM_ERROR: ") + label + " contains '/'");
        if (id.find('\\') != std::string::npos) throw std::runtime_error(std::string("RULE_PARAM_ERROR: ") + label + " contains '\\'");
        if (id.find("..") != std::string::npos) throw std::runtime_error(std::string("RULE_PARAM_ERROR: ") + label + " contains '..'");
    }
};

}  // namespace huayan::infrastructure::runtime

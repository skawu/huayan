#include <optional>
#pragma once
#include <filesystem>
#include <string>
#include <unordered_map>
#include <huayan/domain/runtime/RuntimeModels.h>

namespace huayan::infrastructure::runtime {

class RuntimeStateRepository {
public:
    explicit RuntimeStateRepository(std::filesystem::path valuesRoot, std::filesystem::path snapshotsRoot, std::filesystem::path subscriptionsRoot)
        : m_valuesRoot(std::move(valuesRoot)), m_snapshotsRoot(std::move(snapshotsRoot)), m_subscriptionsRoot(std::move(subscriptionsRoot))
    { loadFromDisk(); }

    void saveValue(const domain::runtime::RuntimeStateValue& v) { m_values[v.valueId] = v; }
    std::optional<domain::runtime::RuntimeStateValue> getValue(std::string_view id) const {
        validateId(id, "valueId"); auto it = m_values.find(std::string(id)); if (it == m_values.end()) return std::nullopt; return it->second;
    }

private:
    std::filesystem::path m_valuesRoot, m_snapshotsRoot, m_subscriptionsRoot;
    std::unordered_map<std::string, domain::runtime::RuntimeStateValue> m_values;
    void loadFromDisk() { m_values.clear(); }
    static void validateId(std::string_view id, const char* label) {
        if (id.empty()) throw std::runtime_error(std::string("STATE_PARAM_ERROR: ") + label + " is empty");
        if (id.find('/') != std::string::npos) throw std::runtime_error(std::string("STATE_PARAM_ERROR: ") + label + " contains '/'");
        if (id.find('\\') != std::string::npos) throw std::runtime_error(std::string("STATE_PARAM_ERROR: ") + label + " contains '\\'");
        if (id.find("..") != std::string::npos) throw std::runtime_error(std::string("STATE_PARAM_ERROR: ") + label + " contains '..'");
    }
};

}  // namespace huayan::infrastructure::runtime

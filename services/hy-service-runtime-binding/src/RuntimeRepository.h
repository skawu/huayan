#include <optional>
#pragma once
#include <filesystem>
#include <string>
#include <unordered_map>
#include <huayan/domain/runtime/RuntimeModels.h>

namespace huayan::infrastructure::runtime {

class RuntimeBindingRepository {
public:
    explicit RuntimeBindingRepository(std::filesystem::path bindingsRoot, std::filesystem::path evaluationsRoot)
        : m_bindingsRoot(std::move(bindingsRoot)), m_evaluationsRoot(std::move(evaluationsRoot))
    { loadFromDisk(); }

    void saveBinding(const domain::runtime::RuntimeBinding& b) { m_bindings[b.bindingId] = b; }
    std::optional<domain::runtime::RuntimeBinding> getBinding(std::string_view id) const {
        validateId(id, "bindingId"); auto it = m_bindings.find(std::string(id)); if (it == m_bindings.end()) return std::nullopt; return it->second;
    }
    std::vector<domain::runtime::RuntimeBinding> listByInstance(std::string_view instanceId) const {
        std::vector<domain::runtime::RuntimeBinding> r; for (const auto& [_, b] : m_bindings) { if (b.instanceId == instanceId) r.push_back(b); } return r;
    }

private:
    std::filesystem::path m_bindingsRoot, m_evaluationsRoot;
    std::unordered_map<std::string, domain::runtime::RuntimeBinding> m_bindings;
    void loadFromDisk() { m_bindings.clear(); }
    static void validateId(std::string_view id, const char* label) {
        if (id.empty()) throw std::runtime_error(std::string("BINDING_PARAM_ERROR: ") + label + " is empty");
        if (id.find('/') != std::string::npos) throw std::runtime_error(std::string("BINDING_PARAM_ERROR: ") + label + " contains '/'");
        if (id.find('\\') != std::string::npos) throw std::runtime_error(std::string("BINDING_PARAM_ERROR: ") + label + " contains '\\'");
        if (id.find("..") != std::string::npos) throw std::runtime_error(std::string("BINDING_PARAM_ERROR: ") + label + " contains '..'");
    }
};

}  // namespace huayan::infrastructure::runtime

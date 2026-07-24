#pragma once

#include <huayan/domain/runtime/RuntimeModels.h>

#include <filesystem>
#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace huayan::infrastructure::runtime {

/// @brief 运行绑定仓储 — 管理运行状态→UI 属性的映射
class BindingRepository {
public:
    explicit BindingRepository(std::filesystem::path storageRoot);
    ~BindingRepository() = default;

    domain::runtime::RuntimeBinding registerBinding(const domain::runtime::RuntimeBinding& b);
    std::optional<domain::runtime::RuntimeBinding> getBinding(std::string_view bindingId) const;
    std::vector<domain::runtime::RuntimeBinding> listBindings(std::string_view instanceId = "") const;

    domain::runtime::BindingEvaluation evaluate(const domain::runtime::BindingInput& input);
    domain::runtime::BindingOutput evaluateOutput(const domain::runtime::BindingInput& input);

    static std::string makeId(std::string_view prefix);
    static int64_t nowSec();

private:
    std::filesystem::path m_storageRoot;
    mutable std::mutex m_mutex;
    std::map<std::string, domain::runtime::RuntimeBinding> m_bindings;
};

}  // namespace huayan::infrastructure::runtime

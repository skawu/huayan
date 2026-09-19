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

    /// 删除绑定；不存在 ⇒ `false`。
    /// `#2836` 片 b4：`application::runtime::IBindingService::removeBinding` 需要落地能力，
    /// 而仓储此前**无删除入口**（端口签名为 `void` ⇒ 适配层将忽略返回值，未知 id 作静默 no-op）。
    bool removeBinding(std::string_view bindingId);

    static std::string makeId(std::string_view prefix);
    static int64_t nowSec();

private:
    std::filesystem::path m_storageRoot;
    mutable std::mutex m_mutex;
    std::map<std::string, domain::runtime::RuntimeBinding> m_bindings;
};

}  // namespace huayan::infrastructure::runtime

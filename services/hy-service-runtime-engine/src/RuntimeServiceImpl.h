#pragma once

#include "RuntimeRepository.h"

#include <memory>
#include <string_view>

namespace huayan::infrastructure::runtime {

/// @brief 运行引擎服务 — 封装引擎/状态/规则/动作的业务逻辑
class RuntimeServiceImpl {
public:
    explicit RuntimeServiceImpl(std::shared_ptr<RuntimeRepository> repo)
        : m_repo(std::move(repo)) {}

    // ── 实例管理 ──
    domain::runtime::RuntimeLoadResult loadAndStart(const domain::runtime::RuntimeLoadRequest& req);
    domain::runtime::RuntimeStatus         getStatus(std::string_view instanceId) const;
    bool                                   stop(std::string_view instanceId);
    bool                                   unload(std::string_view instanceId);

    // ── 状态操作 ──
    void setValue(const domain::runtime::RuntimeStateValue& val);
    std::optional<domain::runtime::RuntimeStateValue> getValue(
        std::string_view instanceId, std::string_view name) const;

    // ── 规则 → 动作链路 ──
    void registerRule(const domain::runtime::RuntimeRule& rule);
    domain::runtime::RuleEvaluationResult evaluateAndAct(const domain::runtime::RuleEvaluationRequest& req);

    // ── 动作 ──
    void registerAction(const domain::runtime::RuntimeAction& action);
    // executeAction 已通过 evaluateAndAct 自动触发

private:
    std::shared_ptr<RuntimeRepository> m_repo;
};

}  // namespace huayan::infrastructure::runtime

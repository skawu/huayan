#include "BindingPortService.h"

namespace huayan::infrastructure::runtime {

domain::runtime::RuntimeBinding BindingPortService::registerBinding(
    const domain::runtime::RuntimeBinding& binding)
{
    return m_repo.registerBinding(binding);
}

std::optional<domain::runtime::RuntimeBinding> BindingPortService::getBinding(
    std::string_view bindingId) const
{
    return m_repo.getBinding(bindingId);
}

std::vector<domain::runtime::RuntimeBinding> BindingPortService::listBindings(
    std::string_view instanceId) const
{
    return m_repo.listBindings(instanceId);
}

domain::runtime::BindingEvaluation BindingPortService::evaluateBinding(
    const domain::runtime::BindingInput& input)
{
    // 有损点 2：仓储既有 MVP 求值语义（仅属性直映射）；失败经 errors 反馈，不外泄异常。
    return m_repo.evaluate(input);
}

void BindingPortService::removeBinding(std::string_view bindingId)
{
    // 端口签名为 void ⇒ 未知 id 的失败结果被忽略（静默 no-op）。
    (void)m_repo.removeBinding(bindingId);
}

}  // namespace huayan::infrastructure::runtime

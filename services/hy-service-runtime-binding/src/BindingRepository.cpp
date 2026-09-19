#include "BindingRepository.h"

#include <chrono>
#include <random>
#include <sstream>
#include <stdexcept>

namespace huayan::infrastructure::runtime {

int64_t BindingRepository::nowSec()
{
    return std::chrono::duration_cast<std::chrono::seconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
}

std::string BindingRepository::makeId(std::string_view prefix)
{
    static thread_local std::mt19937 rng(std::random_device{}());
    std::ostringstream oss;
    oss << prefix << "_" << std::hex << rng();
    return oss.str();
}

BindingRepository::BindingRepository(std::filesystem::path storageRoot)
    : m_storageRoot(std::move(storageRoot))
{
    std::filesystem::create_directories(m_storageRoot);
}

domain::runtime::RuntimeBinding BindingRepository::registerBinding(const domain::runtime::RuntimeBinding& b)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    auto binding = b;
    binding.bindingId = b.bindingId.empty() ? makeId("bind") : b.bindingId;
    binding.createdAt = nowSec();
    binding.updatedAt = binding.createdAt;
    m_bindings[binding.bindingId] = binding;
    return binding;
}

std::optional<domain::runtime::RuntimeBinding> BindingRepository::getBinding(
    std::string_view bindingId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_bindings.find(std::string(bindingId));
    return (it != m_bindings.end()) ? std::optional{it->second} : std::nullopt;
}

std::vector<domain::runtime::RuntimeBinding> BindingRepository::listBindings(
    std::string_view instanceId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    std::vector<domain::runtime::RuntimeBinding> result;
    for (const auto& [_, b] : m_bindings) {
        if (instanceId.empty() || b.instanceId == instanceId)
            result.push_back(b);
    }
    return result;
}

domain::runtime::BindingEvaluation BindingRepository::evaluate(
    const domain::runtime::BindingInput& input)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    domain::runtime::BindingEvaluation eval;
    eval.evaluationId = makeId("beval");
    eval.bindingId    = input.bindingId;
    eval.evaluatedAt  = nowSec();

    auto it = m_bindings.find(input.bindingId);
    if (it == m_bindings.end()) {
        eval.success = false;
        eval.errors.push_back("binding not found: " + input.bindingId);
        return eval;
    }

    const auto& b = it->second;

    // 输入表达式形如 "temperature > 30 ? 'danger' : 'normal'"
    // MVP：仅处理 property 直接映射
    const auto& expr = b.inputExpression;
    auto valIt = input.stateValues.find(expr);
    if (valIt != input.stateValues.end()) {
        eval.outputValue = valIt->second;
        eval.success = true;
    } else {
        // 尝试简单三元判断: "<var> <op> <num> ? <true> : <false>"
        eval.outputValue = expr;
        eval.success = false;
        eval.errors.push_back("expression evaluation not yet implemented for: " + expr);
    }

    return eval;
}

bool BindingRepository::removeBinding(std::string_view bindingId)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_bindings.erase(std::string(bindingId)) > 0;
}

domain::runtime::BindingOutput BindingRepository::evaluateOutput(
    const domain::runtime::BindingInput& input)
{
    auto eval = evaluate(input);
    domain::runtime::BindingOutput out;
    out.bindingId = eval.bindingId;
    out.property  = "value";
    out.value     = eval.outputValue;
    out.success   = eval.success;
    return out;
}

}  // namespace huayan::infrastructure::runtime

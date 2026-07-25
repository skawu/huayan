#include "BindingServiceImpl.h"

namespace huayan::infrastructure::runtime {

domain::runtime::RuntimeBinding BindingServiceImpl::registerFromModel(
    std::string_view instanceId, std::string_view name,
    std::string_view inputExpr, std::string_view outputType)
{
    domain::runtime::RuntimeBinding b;
    b.instanceId       = std::string(instanceId);
    b.bindingName      = std::string(name);
    b.inputExpression  = std::string(inputExpr);
    b.outputProperty   = std::string(name);
    b.outputType       = std::string(outputType);
    b.status = "active";
    return m_repo->registerBinding(b);
}

domain::runtime::BindingOutput BindingServiceImpl::resolve(
    std::string_view bindingId, const std::map<std::string, std::string>& stateValues)
{
    domain::runtime::BindingInput input;
    input.bindingId    = std::string(bindingId);
    input.stateValues  = stateValues;
    return m_repo->evaluateOutput(input);
}

}  // namespace huayan::infrastructure::runtime

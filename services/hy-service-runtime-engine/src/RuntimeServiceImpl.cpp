#include "RuntimeServiceImpl.h"

namespace huayan::infrastructure::runtime {

domain::runtime::RuntimeLoadResult RuntimeServiceImpl::loadAndStart(
    const domain::runtime::RuntimeLoadRequest& req)
{
    domain::runtime::RuntimeLoadResult result;
    try {
        auto inst = m_repo->loadPackage(req);
        result.instanceId = inst.instanceId;
        result.success    = true;
        result.message    = "loaded: " + inst.instanceId;
    } catch (const std::exception& e) {
        result.success = false;
        result.message = e.what();
    }
    return result;
}

domain::runtime::RuntimeStatus RuntimeServiceImpl::getStatus(std::string_view instanceId) const
{
    return m_repo->getStatus(instanceId);
}

bool RuntimeServiceImpl::stop(std::string_view instanceId)
{
    return m_repo->stopInstance(instanceId);
}

bool RuntimeServiceImpl::unload(std::string_view instanceId)
{
    return m_repo->unloadInstance(instanceId);
}

void RuntimeServiceImpl::setValue(const domain::runtime::RuntimeStateValue& val)
{
    m_repo->setStateValue(val);
}

std::optional<domain::runtime::RuntimeStateValue> RuntimeServiceImpl::getValue(
    std::string_view instanceId, std::string_view name) const
{
    return m_repo->getStateValue(instanceId, name);
}

void RuntimeServiceImpl::registerRule(const domain::runtime::RuntimeRule& rule)
{
    m_repo->registerRule(rule);
}

domain::runtime::RuleEvaluationResult RuntimeServiceImpl::evaluateAndAct(
    const domain::runtime::RuleEvaluationRequest& req)
{
    // 1. 评估规则
    auto evalResult = m_repo->evaluateRule(req);

    // 2. 如果规则通过且有输出动作，自动触发
    if (evalResult.passed && !evalResult.output.empty()) {
        domain::runtime::ActionRequest actionReq;
        actionReq.actionId    = evalResult.output;
        actionReq.requestedBy = req.requestedBy;
        actionReq.reason      = "rule triggered: " + req.ruleId;

        m_repo->executeAction(actionReq);
    }

    return evalResult;
}

void RuntimeServiceImpl::registerAction(const domain::runtime::RuntimeAction& action)
{
    m_repo->registerAction(action);
}

}  // namespace huayan::infrastructure::runtime

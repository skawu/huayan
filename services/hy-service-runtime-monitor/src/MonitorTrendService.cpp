#include "MonitorTrendService.h"

namespace huayan::infrastructure::runtime {

domain::runtime::TrendPoint MonitorTrendService::registerTrendPoint(
    const domain::runtime::TrendPoint& point)
{
    return m_repo.registerPoint(point);
}

void MonitorTrendService::appendTrendSample(const domain::runtime::TrendSample& sample)
{
    m_repo.addSample(sample);
}

std::vector<domain::runtime::TrendSample> MonitorTrendService::queryRecentSamples(
    std::string_view pointId, int limit) const
{
    // 有损点 3：以**条数**为准（时间过滤固定 since=0）；limit <= 0 ⇒ 空（fail-closed）。
    if (limit <= 0) return {};

    auto all = m_repo.getSamples(pointId, 0);
    if (static_cast<int>(all.size()) <= limit) return all;  // 保持升序
    return std::vector<domain::runtime::TrendSample>(all.end() - limit, all.end());
}

domain::runtime::TrendSubscription MonitorTrendService::createTrendSubscription(
    const domain::runtime::TrendSubscription& sub)
{
    // 有损点 1：只登记（沿用 D73 Q3=A）；callbackInfo 原样保存、不解释。
    return m_repo.createTrendSubscription(sub);
}

void MonitorTrendService::removeTrendSubscription(std::string_view subscriptionId)
{
    // 端口签名为 void ⇒ 未知 id 的失败结果被忽略（静默 no-op）。
    (void)m_repo.removeTrendSubscription(subscriptionId);
}

}  // namespace huayan::infrastructure::runtime

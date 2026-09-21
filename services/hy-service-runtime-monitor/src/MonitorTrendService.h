#pragma once
/// Huayan V0.5.x — 趋势端口适配器（`#2836` 片 `b4`）
///
/// 角色：把 `huayan::infrastructure::runtime::MonitorRepository`（运行监控仓储的 **Trend 子域**）
///       适配为应用层端口 `huayan::application::runtime::ITrendService`；
///       与 `MonitorAlarmService`（同仓储的 Alarm 子域 → `IAlarmService`）并列，构成"一个仓储、两个端口"。
///
/// 映射口径：
/// | 端口 | 落地 |
/// |---|---|
/// | `registerTrendPoint(point) → TrendPoint` | `repo.registerPoint()`（`pointId` 为空则生成 `tpt_*`；`createdAt` = **秒**） |
/// | `appendTrendSample(sample)` | `repo.addSample()`（`timestamp == 0` ⇒ 补当前**秒**；每点上限 **1000** 条 FIFO 裁剪） |
/// | `queryRecentSamples(pointId, limit) → vector` | `repo.getSamples(pointId, since=0)` 后取**末尾 `limit` 条**（保持升序） |
/// | `createTrendSubscription(sub) → TrendSubscription` | `repo.createTrendSubscription()`：**只登记**（沿用 D73 Q3=A） |
/// | `removeTrendSubscription(id)` | `repo.removeTrendSubscription()`；未知 id ⇒ 静默 no-op（端口签名为 `void`） |
///
/// **有损点（延续 D65 登记范式）**
///   1. **订阅无投递**（沿用 D73 Q3=A）：只登记、不推送；`TrendSubscription::callbackInfo` 仅作
///      **不透明字符串**原样保存（不解释、不据此回调）。投递语义（线程/背压/关闭顺序）属应用层/架构口径。
///   2. **`getPoint` / `getSeries` 未纳入端口契约**：仓储具备（点元数据与连续序列），但 `ITrendService`
///      未声明对应方法 ⇒ 端口调用方取不到；如需须扩端口（契约级变更，本载体不做，仅登记）。
///   3. **`limit` 语义由本适配层定义**：以**条数**为准（时间过滤固定 `since = 0`），
///      与仓储 `getSamples(pointId, since)` 的**时间**过滤语义不同；`limit <= 0` ⇒ 返回**空**（fail-closed）。

#include <huayan/application/runtime/IRuntimeServices.h>

#include "MonitorRepository.h"

namespace huayan::infrastructure::runtime {

/// 应用层端口实现（`b4`：`ITrendService`）。
class MonitorTrendService final : public application::runtime::ITrendService
{
public:
    explicit MonitorTrendService(MonitorRepository& repo) : m_repo(repo) {}

    [[nodiscard]] domain::runtime::TrendPoint registerTrendPoint(
        const domain::runtime::TrendPoint& point) override;

    void appendTrendSample(const domain::runtime::TrendSample& sample) override;

    [[nodiscard]] std::vector<domain::runtime::TrendSample> queryRecentSamples(
        std::string_view pointId, int limit) const override;

    [[nodiscard]] domain::runtime::TrendSubscription createTrendSubscription(
        const domain::runtime::TrendSubscription& sub) override;

    void removeTrendSubscription(std::string_view subscriptionId) override;

private:
    MonitorRepository& m_repo;
};

}  // namespace huayan::infrastructure::runtime

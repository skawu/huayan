/// `#2836` 片 b4 —— 趋势端口适配器单测（`MonitorRepository` → `application::runtime::ITrendService`）
///
/// 断言口径：① 经**基类引用**调用（证明端口契约可用，而非仅具体类）；② `queryRecentSamples` 的
/// **条数语义**（末尾 N 条、保持升序、`limit <= 0` ⇒ 空）；③ 订阅**只登记**（沿用 D73 Q3=A）；
/// ④ 错误语义不外泄异常。

#include <huayan/application/runtime/IRuntimeServices.h>

#include "MonitorRepository.h"
#include "MonitorTrendService.h"

#include <chrono>
#include <filesystem>
#include <iostream>
#include <string>

using huayan::application::runtime::ITrendService;
using huayan::domain::runtime::TrendPoint;
using huayan::domain::runtime::TrendSample;
using huayan::domain::runtime::TrendSubscription;
using huayan::infrastructure::runtime::MonitorRepository;
using huayan::infrastructure::runtime::MonitorTrendService;

namespace {

int passed = 0;
int failed = 0;

void CHECK(bool condition, const char* what)
{
    if (condition) {
        ++passed;
    } else {
        ++failed;
        std::cout << "  [FAIL] " << what << std::endl;
    }
}

std::string tempRoot()
{
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    auto dir = std::filesystem::temp_directory_path() / ("huayan_trend_port_" + std::to_string(stamp));
    std::filesystem::create_directories(dir);
    return dir.string();
}

}  // namespace

int main()
{
    const std::string root = tempRoot();
    MonitorRepository repo(root);
    MonitorTrendService impl(repo);

    // ① 经基类引用调用 —— 证明端口契约（而非仅是具体类）可用
    ITrendService& port = impl;

    // ── ② 点注册（工厂口径：id 可生成、createdAt 由仓储盖章）──
    TrendPoint spec;
    spec.name = "温度";
    spec.instanceId = "inst-1";
    spec.unit = "degC";
    const auto point = port.registerTrendPoint(spec);
    CHECK(!point.pointId.empty(), "trend port: pointId generated");
    CHECK(point.createdAt > 0, "trend port: point createdAt stamped (seconds)");
    CHECK(point.unit == "degC", "trend port: unit preserved");

    // ── ③ 采样写入 + 最近 N 条（条数语义）──
    for (int i = 1; i <= 5; ++i) {
        TrendSample s;
        s.pointId = point.pointId;
        s.value = static_cast<double>(i);
        s.timestamp = 1000 + i;  // 显式时间戳（升序）
        port.appendTrendSample(s);
    }
    const auto recent2 = port.queryRecentSamples(point.pointId, 2);
    CHECK(recent2.size() == 2, "trend port: recent limit respected");
    CHECK(recent2.size() == 2 && recent2.front().timestamp == 1004 && recent2.back().timestamp == 1005,
          "trend port: recent keeps tail and ascending order");
    CHECK(port.queryRecentSamples(point.pointId, 99).size() == 5, "trend port: limit > size ⇒ all");
    CHECK(port.queryRecentSamples(point.pointId, 0).empty(), "trend port: limit == 0 ⇒ empty");
    CHECK(port.queryRecentSamples(point.pointId, -3).empty(), "trend port: negative limit ⇒ empty");
    CHECK(port.queryRecentSamples("no-such-point", 5).empty(), "trend port: unknown point ⇒ empty");

    // timestamp==0 ⇒ 仓储补当前秒（非 0）
    TrendSample autoStamp;
    autoStamp.pointId = point.pointId;
    autoStamp.value = 9.0;
    port.appendTrendSample(autoStamp);
    const auto afterAuto = port.queryRecentSamples(point.pointId, 1);
    CHECK(afterAuto.size() == 1 && afterAuto.front().timestamp > 0,
          "trend port: zero timestamp stamped by repository");

    // ── ④ 订阅：只登记（D73 Q3=A），含 callbackInfo 原样保存 ──
    TrendSubscription subSpec;
    subSpec.pointId = point.pointId;
    subSpec.callbackInfo = "opaque-not-interpreted";
    const auto sub = port.createTrendSubscription(subSpec);
    CHECK(!sub.subscriptionId.empty(), "trend port: subscription id generated");
    CHECK(sub.status == "active", "trend port: subscription status default");
    CHECK(sub.createdAt > 0, "trend port: subscription createdAt stamped");
    CHECK(sub.callbackInfo == "opaque-not-interpreted", "trend port: callbackInfo stored verbatim");
    CHECK(repo.listTrendSubscriptions(point.pointId).size() == 1, "trend port: subscription listed by point");
    port.removeTrendSubscription(sub.subscriptionId);
    CHECK(!repo.getTrendSubscription(sub.subscriptionId).has_value(),
          "trend port: removed subscription gone");
    port.removeTrendSubscription("no-such-sub");  // 未知 ⇒ 静默 no-op

    std::cout << "test_MonitorTrendService: passed=" << passed << " failed=" << failed << std::endl;
    std::filesystem::remove_all(root);
    return failed == 0 ? 0 : 1;
}

#pragma once
/// Huayan V0.5.x — 趋势服务**端口外观**（`#2836` 端口消费侧接线样板；裁定 D86-a=A / D86-b=(a) / D86-c / D89）
///
/// 角色：把 `apps/runtime` 的 `trendService` 上下文属性从"既有 `HistoryService` 直连"改为
/// **经应用层端口 `application::runtime::ITrendService`**（实现 = `MonitorTrendService`，片 b4）。
///
/// 事实与取舍（均已取证/裁定，**逐条标注**）：
/// 1. **QML 未消费趋势服务**：`apps/runtime/qml/**` 中 `trendService.` **0 命中** ⇒ 本外观只需保持
///    `QObject` 可 `setContextProperty`，并保留 `main.cpp` 已使用的 `setProjectDir()`（转发既有实现）。
/// 2. **端口侧 5 个方法全部经端口**（无 Qt 面同构冲突）：`registerTrendPoint` / `appendTrendSample` /
///    `queryRecentSamples` / `createTrendSubscription` / `removeTrendSubscription`。
/// 3. **既有实现保留能力**（端口未覆盖）：`setProjectDir()` ⇒ 走 `HistoryService`。
/// 4. **已登记语义变更**：趋势采样经由端口仓储（进程内、每点 1000 条 FIFO）而非既有 JSONL 历史文件；
///    因 QML/C++ 当前均不读取趋势数据，**无行为影响**；若将来需要文件化趋势，须扩端口或改接线。
///
/// 头文件即全部实现（thin delegator）⇒ 依赖 AUTOMOC 处理 `Q_OBJECT`。

#include <huayan/application/runtime/IRuntimeServices.h>

#include "core/services/impl/historyservice.h"

#include <QObject>
#include <QString>
#include <QVariantList>
#include <QVariantMap>

namespace huayan::runtime::trend {

/// 趋势端口外观：QML 面 `trendService` 的替代装配对象。
class TrendServiceFacade : public QObject
{
    Q_OBJECT

public:
    /// @param port   应用层趋势端口（`MonitorTrendService`；调用方保证生命周期）
    /// @param legacy 既有 `HistoryService`（仅用于端口未覆盖能力；可为 nullptr）
    /// @param parent QObject 父对象
    explicit TrendServiceFacade(huayan::application::runtime::ITrendService& port,
                                HistoryService* legacy = nullptr,
                                QObject* parent = nullptr)
        : QObject(parent), m_port(port), m_legacy(legacy)
    {
    }

    /// 端口未覆盖：设置历史文件落盘目录（转发既有实现；无 legacy 时 no-op）。
    Q_INVOKABLE void setProjectDir(const QString& dir)
    {
        if (m_legacy) m_legacy->setProjectDir(dir);
    }

    // ── 端口方法（全部经应用层端口）──────────────────────────────────

    /// 注册趋势点；返回其 `pointId`（空串表示失败）。
    Q_INVOKABLE QString registerTrendPoint(const QString& name,
                                           const QString& instanceId,
                                           const QString& unit)
    {
        huayan::domain::runtime::TrendPoint spec;
        spec.name = name.toStdString();
        spec.instanceId = instanceId.toStdString();
        spec.unit = unit.toStdString();
        return QString::fromStdString(m_port.registerTrendPoint(spec).pointId);
    }

    /// 追加采样（`timestamp == 0` ⇒ 由仓储补当前秒）。
    Q_INVOKABLE void appendTrendSample(const QString& pointId, double value, qint64 timestamp = 0)
    {
        huayan::domain::runtime::TrendSample sample;
        sample.pointId = pointId.toStdString();
        sample.value = value;
        sample.timestamp = static_cast<std::int64_t>(timestamp);
        m_port.appendTrendSample(sample);
    }

    /// 最近 `limit` 条采样（条数语义；`limit <= 0` ⇒ 空）。
    /// 返回 `QVariantList`，元素为 `{ "timestamp": qint64, "value": double }`。
    Q_INVOKABLE QVariantList queryRecentSamples(const QString& pointId, int limit) const
    {
        QVariantList out;
        const auto samples = m_port.queryRecentSamples(pointId.toStdString(), limit);
        out.reserve(static_cast<int>(samples.size()));
        for (const auto& s : samples) {
            QVariantMap item;
            item.insert(QStringLiteral("timestamp"), static_cast<qlonglong>(s.timestamp));
            item.insert(QStringLiteral("value"), s.value);
            out.append(item);
        }
        return out;
    }

    /// 订阅登记（**只登记、不投递**，沿用 D73 Q3=A）；返回 `subscriptionId`（空串表示失败）。
    Q_INVOKABLE QString createTrendSubscription(const QString& pointId,
                                                const QString& callbackInfo = QString())
    {
        huayan::domain::runtime::TrendSubscription spec;
        spec.pointId = pointId.toStdString();
        spec.callbackInfo = callbackInfo.toStdString();
        return QString::fromStdString(m_port.createTrendSubscription(spec).subscriptionId);
    }

    /// 注销订阅（未知 id 为静默 no-op）。
    Q_INVOKABLE void removeTrendSubscription(const QString& subscriptionId)
    {
        m_port.removeTrendSubscription(subscriptionId.toStdString());
    }

private:
    huayan::application::runtime::ITrendService& m_port;
    HistoryService* m_legacy = nullptr;  ///< 端口未覆盖能力的转发目标（不持有所有权）
};

}  // namespace huayan::runtime::trend

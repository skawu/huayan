#pragma once
/// Huayan V0.5.x — 告警服务**端口外观**（`#2836` 片 b5-2；裁定 D89 / **D91-a=A：混合最小接线**）
///
/// 角色：把 QML 上下文属性 `alarmService` 从「既有 Qt `AlarmService` 直连」改为**混合外观**：
///         - `acknowledgeAlarm` **经应用层端口** `application::runtime::IAlarmService`；
///         - 其余方法/信号 **走既有** `huayan::runtime::alarm::AlarmService`（QML 契约不变 ⇒ UI 零风险）。
///
/// 实现方式：**继承** Qt 侧接口 `huayan::runtime::alarm::IAlarmService`（QML 原先看到的就是该接口，
/// 且其方法均为 `Q_INVOKABLE`、信号已注册元类型）⇒ 外观对 QML **完全同形**，只有
/// `acknowledgeAlarm` 一个方法被改道。这比"新造一个 QObject + 重写同名方法"风险更低（不会
/// 因签名/元对象细节差异而破坏在用 UI）。
///
/// ── 逐方法标注（按 D89「真实但不夸大」）─────────────────────────────
/// | QML 方法 / 信号 | 归类 | 说明 |
/// |---|---|---|
/// | `acknowledgeAlarm(id)` | **经端口** ✅ | `AlarmAck{alarmId=id}` ⇒ `port.acknowledgeAlarm()`；端口实现 = `LegacyAlarmPortAdapter`（**与 QML 读的同一存储**） |
/// | `activeAlarms()` | **走既有** | 端口 `listActiveAlarms()` 返 `AlarmState`，**无** `tagName`/`threshold`/`message`/`priority` 快照字段 ⇒ 投影会丢字段（UI 风险）⇒ 不改道 |
/// | `alarmHistory()` / `alarmRules()` / `addAlarmRule()` / `addAlarmRules()` / `removeAlarmRule()` / `clearAlarm()` | **走既有** | 端口 6 方法**未覆盖**规则管理与历史 |
/// | `alarmTriggered` / `alarmAcknowledged` / `alarmCleared` / `alarmStateChanged` | **走既有（转发）** | 端口为**拉取式**，无通知面 |
///
/// **端口覆盖率：1/7 QML 方法**（`acknowledgeAlarm`）；其余 6 方法与 4 个信号为既有直通 ⇒ 本载体
/// **不夸大消费侧收益**：目的只是把"确认"这一动作接入端口，并验证"混合外观"范式在**在用 UI 路径**上可行。
/// 若要提升端口覆盖率，须把「`AlarmState` 扩快照字段 + 规则管理 3 方法 + 触发通知」上提端口契约
/// （**契约级变更**，需 HR-02 裁定；见 D91-a 选项 B）。
///
/// ⚠️ **分离存储禁令**：本外观的端口实参**必须是** `LegacyAlarmPortAdapter`（包既有服务），
/// **不得**使用 `MonitorAlarmService`（独立 `MonitorRepository`）——否则"确认"与"读列表"分属两个
/// 存储 ⇒ 点击确认后告警不消失。
///
/// 头文件即全部实现（thin delegator + 信号转发）⇒ 依赖 AUTOMOC 处理 `Q_OBJECT`。

#include <huayan/application/runtime/IRuntimeServices.h>

#include "core/services/ialarmservice.h"
#include "core/services/impl/alarmservice.h"

#include <QObject>
#include <QString>

namespace huayan::runtime::alarm {

/// 告警端口外观：QML 面 `alarmService` 的替代装配对象（与既有接口同形）。
class AlarmServiceFacade final : public IAlarmService
{
    Q_OBJECT

public:
    /// @param port   应用层告警端口（应为 `LegacyAlarmPortAdapter`；调用方保证生命周期）
    /// @param legacy 既有 `AlarmService`（其余方法与信号的直通目标）
    /// @param parent QObject 父对象
    AlarmServiceFacade(huayan::application::runtime::IAlarmService& port,
                       AlarmService& legacy,
                       QObject* parent = nullptr)
        : IAlarmService(parent), m_port(port), m_legacy(legacy)
    {
        // 既有通知面原样转发（含 `alarmTriggered` ⇒ `HyAlarmNotificationBar.qml` 的 `.connect` 语义不变）
        connect(&m_legacy, &AlarmService::alarmTriggered, this, &AlarmServiceFacade::alarmTriggered);
        connect(&m_legacy, &AlarmService::alarmAcknowledged, this,
                &AlarmServiceFacade::alarmAcknowledged);
        connect(&m_legacy, &AlarmService::alarmCleared, this, &AlarmServiceFacade::alarmCleared);
        connect(&m_legacy, &AlarmService::alarmStateChanged, this,
                &AlarmServiceFacade::alarmStateChanged);
    }

    // ── 唯一改道方法：**经应用层端口**（D91-a=A）──────────────────────
    /// 确认告警；`acknowledgedBy`/`acknowledgedAt` 由外观补（QML 只传 id），端口侧**有损登记**。
    Q_INVOKABLE void acknowledgeAlarm(const QString& alarmId) override
    {
        huayan::domain::runtime::AlarmAck ack;
        ack.alarmId = alarmId.toStdString();
        ack.acknowledgedAt = QDateTime::currentSecsSinceEpoch();
        (void)m_port.acknowledgeAlarm(ack);
    }

    // ── 以下为既有直通（端口未覆盖；QML 契约不变）──────────────────
    Q_INVOKABLE QList<AlarmEvent> activeAlarms() const override { return m_legacy.activeAlarms(); }

    Q_INVOKABLE QList<AlarmEvent> alarmHistory() const override { return m_legacy.alarmHistory(); }

    Q_INVOKABLE void clearAlarm(const QString& alarmId) override { m_legacy.clearAlarm(alarmId); }

    Q_INVOKABLE void addAlarmRule(const AlarmRule& rule) override { m_legacy.addAlarmRule(rule); }

    Q_INVOKABLE void addAlarmRules(const QList<AlarmRule>& rules) override
    {
        m_legacy.addAlarmRules(rules);
    }

    Q_INVOKABLE void removeAlarmRule(const QString& ruleId) override
    {
        m_legacy.removeAlarmRule(ruleId);
    }

    Q_INVOKABLE QList<AlarmRule> alarmRules() const override { return m_legacy.alarmRules(); }

private:
    huayan::application::runtime::IAlarmService& m_port;  ///< 应用层端口（确认动作）
    AlarmService& m_legacy;                               ///< 既有服务（其余直通 + 信号源）
};

}  // namespace huayan::runtime::alarm

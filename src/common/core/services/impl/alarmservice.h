#ifndef HUAYAN_CORE_SERVICES_IMPL_ALARMSERVICE_H
#define HUAYAN_CORE_SERVICES_IMPL_ALARMSERVICE_H

#include "huayanshared_export.h"

#include "../ialarmservice.h"
#include "../itagservice.h"

#include <QMap>
#include <QPair>
#include <QSet>
#include <QString>

// #2751（D41）：告警模型已收敛到 huayan::runtime::alarm（原全局定义）；
// 本头文件在其自身作用域内提供别名，避免污染使用方（不引入新的类型定义）。
using huayan::runtime::alarm::AlarmCondition;
using huayan::runtime::alarm::AlarmEvent;
using huayan::runtime::alarm::AlarmPriority;
using huayan::runtime::alarm::AlarmRule;
using huayan::runtime::alarm::AlarmState;

/// @brief AlarmService 告警最小状态机实现
///
/// V1.1 告警状态机实现，监听 ITagService::tagValueChanged 信号，
/// 根据规则比较阈值，驱动告警状态机转换。
///
/// 状态机：
///   Inactive ──(条件触发)──→ Active ──(确认)──→ Acknowledged
///      ↑                        │                    │
///      └──────(清除/条件恢复)────┘────────(清除/条件恢复)──┘
///
/// V1.1 范围：
/// - 内存态告警规则管理
/// - 阈值比较触发告警
/// - 状态机（inactive / active / acknowledged）
/// - 回差（hysteresis）防抖
/// - 非法转换拒绝 + 结构化日志
///
/// V1.1 不纳入：
/// - 告警持久化 → V1.2+
/// - 告警通知 → V1.2+
/// - 分级/升级 → V1.2+
/// - 抑制/屏蔽 → V1.2+
///
class HUAYANSHARED_EXPORT AlarmService : public huayan::runtime::alarm::IAlarmService
{
    Q_OBJECT

public:
    /// @param tagService tag 服务指针（非拥有）
    /// @param parent     QObject 父对象
    explicit AlarmService(ITagService *tagService, QObject *parent = nullptr);
    ~AlarmService() override;

    // ── IAlarmService 接口 ──────────────────────────────────

    QList<AlarmEvent> activeAlarms() const override;
    QList<AlarmEvent> alarmHistory() const override;
    void acknowledgeAlarm(const QString &alarmId) override;
    void clearAlarm(const QString &alarmId) override;
    void addAlarmRule(const AlarmRule &rule) override;
    void addAlarmRules(const QList<AlarmRule> &rules) override;
    void removeAlarmRule(const QString &ruleId) override;
    QList<AlarmRule> alarmRules() const override;

private slots:
    /// @brief 处理 tag 值变化，评估告警规则
    void onTagValueChanged(const QString &tagName, const QVariant &newValue);

private:
    /// @brief 评估规则条件是否满足
    bool evaluateCondition(double value, const AlarmRule &rule) const;

    /// @brief 评估变化率告警（读取 m_tagHistory）
    bool evaluateRocAlarm(const QString &tagName, double currentValue,
                          const AlarmRule &rule) const;

    /// @brief 评估位模式告警
    bool evaluateBitPatternAlarm(double currentValue, const AlarmRule &rule) const;

    /// @brief 当条件不再满足时，检查值是否已回落到阈值-回差范围
    bool hasReturnedToNormal(double currentValue, const AlarmRule &rule,
                             double currentRate = 0.0) const;

    /// @brief 创建告警事件并触发 Active 状态
    /// @param rule 触发的规则
    /// @param tagValue 触发时的 tag 值
    void fireAlarm(const AlarmRule &rule, double tagValue);

    /// @brief 告警条件描述文本
    QString conditionToString(AlarmCondition cond) const;

    /// @brief 告警优先级描述文本
    QString priorityToString(AlarmPriority prio) const;

    ITagService *m_tagService;               ///< tag 服务（非拥有）
    QList<AlarmRule> m_rules;                ///< 告警规则列表
    QMap<QString, AlarmEvent> m_activeAlarms; ///< 活跃告警 eventId → AlarmEvent
    QList<AlarmEvent> m_history;              ///< 全部告警历史
    QMap<QString, double> m_tagValues;        ///< 最新 tag 值缓存 tagName → value
    /// @brief 变化率告警历史数据 tagName → [(timestamp, value)]
    QMap<QString, QList<QPair<QDateTime, double>>> m_tagHistory;
    qint64 m_nextEventSeq = 1;                ///< 事件序号计数器
};

#endif // HUAYAN_CORE_SERVICES_IMPL_ALARMSERVICE_H

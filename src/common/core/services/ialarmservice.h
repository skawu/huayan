#ifndef HUAYAN_CORE_SERVICES_IALARMSERVICE_H
#define HUAYAN_CORE_SERVICES_IALARMSERVICE_H

#include "huayanshared_export.h"

#include <QObject>
#include <QString>
#include <QStringList>
#include <QDateTime>
#include <QList>
#include <cstdint>

// #2751（D41）：本文件原在**全局命名空间**定义 `AlarmRule` / `AlarmEvent` / `IAlarmService`，
// 与其它命名空间内的同名类型构成 `global-ns` 冲突。按 D41“全局定义入 `huayan::` 子命名空间、
// 保留类名与语义”收敛到 `huayan::runtime::alarm`（本层为 Qt 面向的运行时告警模型；核心域模型
// 仍归 `huayan::domain::alarm`，两者结构不同、不做合并）。
namespace huayan::runtime::alarm {

// ─────────────────────────────────────────────────────────────
//  告警数据模型
// ─────────────────────────────────────────────────────────────

/// @brief 告警优先级
enum class AlarmPriority {
    Low,
    Medium,
    High,
    Critical
};

/// @brief 告警比较条件
enum class AlarmCondition {
    GreaterThan,         ///< >
    LessThan,            ///< <
    GreaterOrEqual,      ///< >=
    LessOrEqual,         ///< <=
    Equal,               ///< ==
    NotEqual,            ///< !=
    RateOfChange,        ///< |d/dt| > rocThreshold
    BitPattern           ///< (value & bitMask) == bitMask
};

/// @brief 告警状态
enum class AlarmState {
    Inactive,            ///< 正常状态，无告警
    Active,              ///< 告警激活
    Acknowledged         ///< 已确认（但可能仍超限）
};

/// @brief 告警规则
struct AlarmRule {
    QString id;                    ///< 规则唯一标识
    QString tagName;               ///< 监控的 tag 名称
    AlarmCondition condition = AlarmCondition::GreaterThan;  ///< 比较条件
    double threshold = 0.0;        ///< 阈值
    AlarmPriority priority = AlarmPriority::Medium;  ///< 优先级
    QString message;               ///< 告警消息模板
    bool enabled = true;           ///< 是否启用
    double hysteresis = 0.0;       ///< 回差（防抖）
    double rocThreshold = 0.0;     ///< 变化率阈值（每秒变化量）
    int rocWindowMs = 1000;        ///< 变化率采样窗口（毫秒）
    uint16_t bitMask = 0;          ///< 位掩码（BitPattern 条件使用）
};

/// @brief 告警事件
///
/// `Q_GADGET` + `Q_PROPERTY`（`#2836` 片3）：`apps/runtime/qml/alarm/*.qml` 已按
/// `eventData.id` / `.tagName` / `.priority` / `.message` / `.triggeredAt` 读取本结构字段，
/// 但此前**未注册元对象** ⇒ QML 实际读到的一律是 `undefined`，QML 侧又用 `|| ""` 兜底
/// ⇒ **静默降级**为"无字段的通知"。此处补齐元对象信息，使既有 QML 代码按设计意图工作；
/// 属**只增不改**（无字段增删、无签名变化）的兼容性补齐。
/// 未暴露：`condition` / `state`（QML 当前不消费；`state` 为 `enum class`，暴露需 `Q_ENUM`，
/// 待有消费需求时再加）。
/// 注：加 `HUAYANSHARED_EXPORT` 是因为 `Q_GADGET` 会生成 `staticMetaObject` 等静态成员，
/// 跨 DLL 边界（`HuayanShared` → `HuayanRuntime` 等）使用时必须导出，否则链接期报未解析符号。
struct HUAYANSHARED_EXPORT AlarmEvent {
    Q_GADGET
    Q_PROPERTY(QString id MEMBER id)
    Q_PROPERTY(QString ruleId MEMBER ruleId)
    Q_PROPERTY(QString tagName MEMBER tagName)
    Q_PROPERTY(double tagValue MEMBER tagValue)
    Q_PROPERTY(double threshold MEMBER threshold)
    Q_PROPERTY(QString priority MEMBER priority)
    Q_PROPERTY(QString message MEMBER message)
    Q_PROPERTY(QDateTime triggeredAt MEMBER triggeredAt)
    Q_PROPERTY(QString operatorName MEMBER operatorName)

public:
    QString id;                    ///< 告警事件唯一标识
    QString ruleId;                ///< 关联的规则 ID
    QString tagName;               ///< 触发告警的 tag 名称
    double tagValue = 0.0;         ///< 触发时的 tag 值
    double threshold = 0.0;        ///< 阈值
    QString condition;             ///< 比较条件描述
    QString priority;              ///< 优先级描述
    QString message;               ///< 告警消息
    AlarmState state = AlarmState::Inactive;  ///< 当前状态
    QDateTime triggeredAt;         ///< 触发时间
    QDateTime acknowledgedAt;      ///< 确认时间
    QDateTime clearedAt;           ///< 清除时间
    /// 操作员（确认/处理人）。#2836（D49）：为与核心域 `domain::runtime::AlarmEvent::m_operator`
    /// 对齐而新增；属审计必要信息，缺省为空串。
    QString operatorName;
};

// ─────────────────────────────────────────────────────────────
//  告警服务接口
// ─────────────────────────────────────────────────────────────

/// @brief 告警服务接口
///
/// 负责管理告警规则、监听 tag 值变化、触发告警事件。
///
/// 数据流：
///   ITagService::tagValueChanged → IAlarmService → AlarmEvent → UI
///
/// V1.1 范围：
/// - 告警规则管理（增删查）
/// - 阈值比较触发告警
/// - 告警状态机（inactive → active → acknowledged → inactive）
/// - 回差（Hysteresis）防抖
/// - 内存态告警存储
///
/// V1.1 不纳入：
/// - 告警持久化 → V1.2+
/// - 告警通知（邮件/短信）→ V1.2+
/// - 告警分级/升级 → V1.2+
/// - 告警抑制/屏蔽 → V1.2+
///
class HUAYANSHARED_EXPORT IAlarmService : public QObject
{
    Q_OBJECT

public:
    explicit IAlarmService(QObject *parent = nullptr) : QObject(parent) {}
    ~IAlarmService() override = default;

    // ── 告警查询 ─────────────────────────────────────────────

    /// @brief 获取当前活跃告警列表
    /// @return 活跃告警事件列表
    Q_INVOKABLE virtual QList<AlarmEvent> activeAlarms() const = 0;

    /// @brief 获取告警历史（内存）
    /// @return 所有告警事件列表
    Q_INVOKABLE virtual QList<AlarmEvent> alarmHistory() const = 0;

    // ── 告警操作 ─────────────────────────────────────────────

    /// @brief 确认告警
    /// @param alarmId 告警事件 ID
    Q_INVOKABLE virtual void acknowledgeAlarm(const QString &alarmId) = 0;

    /// @brief 清除告警
    /// @param alarmId 告警事件 ID
    Q_INVOKABLE virtual void clearAlarm(const QString &alarmId) = 0;

    // ── 告警规则管理 ─────────────────────────────────────────

    /// @brief 添加告警规则
    /// @param rule 告警规则
    Q_INVOKABLE virtual void addAlarmRule(const AlarmRule &rule) = 0;

    /// @brief 批量添加告警规则
    /// @param rules 告警规则列表
    Q_INVOKABLE virtual void addAlarmRules(const QList<AlarmRule> &rules) = 0;

    /// @brief 移除告警规则
    /// @param ruleId 规则 ID
    Q_INVOKABLE virtual void removeAlarmRule(const QString &ruleId) = 0;

    /// @brief 获取所有告警规则
    /// @return 告警规则列表
    Q_INVOKABLE virtual QList<AlarmRule> alarmRules() const = 0;

signals:
    /// @brief 告警触发
    void alarmTriggered(const AlarmEvent &event);

    /// @brief 告警已确认
    void alarmAcknowledged(const QString &alarmId);

    /// @brief 告警已清除
    void alarmCleared(const QString &alarmId);

    /// @brief 告警状态变化
    void alarmStateChanged(const AlarmEvent &event);
};

}  // namespace huayan::runtime::alarm

// `#2836` 片3：注册为元类型，使 `AlarmEvent` 可作为 `QVariant`/信号参数跨越 QML 边界
// 并被 QML 按属性访问（配合上面的 `Q_GADGET`/`Q_PROPERTY`）。
Q_DECLARE_METATYPE(huayan::runtime::alarm::AlarmEvent)

#endif // HUAYAN_CORE_SERVICES_IALARMSERVICE_H

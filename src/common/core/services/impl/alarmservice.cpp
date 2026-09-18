#include "alarmservice.h"

#include <QDebug>
#include <QDateTime>
#include <QUuid>
#include <QtMath>
#include <cmath>

// #2751（D41）：告警模型/接口已收敛到 huayan::runtime::alarm（原全局定义）。
using huayan::runtime::alarm::AlarmCondition;
using huayan::runtime::alarm::AlarmEvent;
using huayan::runtime::alarm::AlarmPriority;
using huayan::runtime::alarm::AlarmRule;
using huayan::runtime::alarm::AlarmState;

AlarmService::AlarmService(ITagService *tagService, QObject *parent)
    : huayan::runtime::alarm::IAlarmService(parent)
    , m_tagService(tagService)
{
    if (m_tagService) {
        connect(m_tagService, &ITagService::tagValueChanged,
                this, &AlarmService::onTagValueChanged);
    }

    qDebug().noquote() << "[AlarmService] created: tagService =" << m_tagService;
}

AlarmService::~AlarmService() = default;

// ── 告警查询 ─────────────────────────────────────────────

QList<AlarmEvent> AlarmService::activeAlarms() const
{
    return QList<AlarmEvent>(m_activeAlarms.values());
}

QList<AlarmEvent> AlarmService::alarmHistory() const
{
    return m_history;
}

// ── 告警操作 ─────────────────────────────────────────────

void AlarmService::acknowledgeAlarm(const QString &alarmId)
{
    auto it = m_activeAlarms.find(alarmId);
    if (it == m_activeAlarms.end()) {
        qWarning().noquote()
            << "[AlarmService] acknowledgeAlarm rejected:'" << alarmId
            << "'- not found in active alarms";
        return;
    }

    if (it->state != AlarmState::Active) {
        qWarning().noquote()
            << "[AlarmService] acknowledgeAlarm rejected:'" << alarmId
            << "'- illegal transition from state" << static_cast<int>(it->state);
        return;
    }

    it->state = AlarmState::Acknowledged;
    it->acknowledgedAt = QDateTime::currentDateTime();
    emit alarmAcknowledged(alarmId);
    emit alarmStateChanged(*it);

    qDebug().noquote()
        << "[AlarmService] alarm acknowledged: id='" << alarmId
        << "'tag='" << it->tagName << "'";
}

void AlarmService::clearAlarm(const QString &alarmId)
{
    auto it = m_activeAlarms.find(alarmId);
    if (it == m_activeAlarms.end()) {
        qWarning().noquote()
            << "[AlarmService] clearAlarm rejected:'" << alarmId
            << "'- not found in active alarms";
        return;
    }

    if (it->state != AlarmState::Active && it->state != AlarmState::Acknowledged) {
        qWarning().noquote()
            << "[AlarmService] clearAlarm rejected:'" << alarmId
            << "'- illegal transition from state" << static_cast<int>(it->state);
        return;
    }

    it->state = AlarmState::Inactive;
    it->clearedAt = QDateTime::currentDateTime();
    emit alarmCleared(alarmId);
    emit alarmStateChanged(*it);

    m_history.append(*it);
    m_activeAlarms.erase(it);

    qDebug().noquote()
        << "[AlarmService] alarm cleared: id='" << alarmId << "'";
}

// ── 告警规则管理 ─────────────────────────────────────────

void AlarmService::addAlarmRule(const AlarmRule &rule)
{
    m_rules.append(rule);
    qDebug().noquote()
        << "[AlarmService] addAlarmRule: id='" << rule.id
        << "'tag='" << rule.tagName << "'";
}

void AlarmService::addAlarmRules(const QList<AlarmRule> &rules)
{
    m_rules.append(rules);
    qDebug().noquote()
        << "[AlarmService] addAlarmRules:" << rules.size() << "rules added";
}

void AlarmService::removeAlarmRule(const QString &ruleId)
{
    auto it = std::find_if(m_rules.begin(), m_rules.end(),
                           [&](const AlarmRule &r) { return r.id == ruleId; });
    if (it == m_rules.end()) {
        qWarning().noquote()
            << "[AlarmService] removeAlarmRule: rule not found - id='" << ruleId << "'";
        return;
    }
    m_rules.erase(it);
    qDebug().noquote()
        << "[AlarmService] removeAlarmRule: id='" << ruleId << "'";
}

QList<AlarmRule> AlarmService::alarmRules() const
{
    return m_rules;
}

// ── Tag 值变化处理 ───────────────────────────────────────

void AlarmService::onTagValueChanged(const QString &tagName, const QVariant &newValue)
{
    if (!newValue.canConvert<double>()) {
        return;
    }

    const double value = newValue.toDouble();
    m_tagValues[tagName] = value;

    // 遍历匹配 tagName 的规则
    for (const AlarmRule &rule : m_rules) {
        if (rule.tagName != tagName || !rule.enabled) {
            continue;
        }

        // ── 变化率告警：独立处理 ──────────────────────────
        if (rule.condition == AlarmCondition::RateOfChange) {
            // 追加当前值到历史
            m_tagHistory[tagName].append({QDateTime::currentDateTime(), value});

            // 修剪超出时间窗口的旧条目
            auto &history = m_tagHistory[tagName];
            const QDateTime cutoff = QDateTime::currentDateTime().addMSecs(-rule.rocWindowMs);
            while (!history.isEmpty() && history.first().first < cutoff) {
                history.removeFirst();
            }

            const bool rocConditionMet = evaluateRocAlarm(tagName, value, rule);

            // 计算当前变化率用于回差检查
            double currentRate = 0.0;
            if (history.size() >= 2) {
                const double windowSeconds = rule.rocWindowMs / 1000.0;
                if (windowSeconds > 0.0)
                    currentRate = (history.last().second - history.first().second) / windowSeconds;
            }

            // 查找此规则是否已有活跃告警
            AlarmEvent *existingEvent = nullptr;
            QString existingEventId;
            for (auto it = m_activeAlarms.begin(); it != m_activeAlarms.end(); ++it) {
                if (it->ruleId == rule.id) {
                    existingEvent = &it.value();
                    existingEventId = it.key();
                    break;
                }
            }

            if (rocConditionMet && !existingEvent) {
                fireAlarm(rule, value);
            } else if (!rocConditionMet && existingEvent
                       && hasReturnedToNormal(value, rule, currentRate)) {
                clearAlarm(existingEventId);
            }
            continue;
        }

        const bool conditionMet = evaluateCondition(value, rule);

        // 查找此规则是否已有活跃告警
        AlarmEvent *existingEvent = nullptr;
        QString existingEventId;
        for (auto it = m_activeAlarms.begin(); it != m_activeAlarms.end(); ++it) {
            if (it->ruleId == rule.id) {
                existingEvent = &it.value();
                existingEventId = it.key();
                break;
            }
        }

        if (conditionMet && !existingEvent) {
            // Inactive → Active: 条件触发
            fireAlarm(rule, value);
        } else if (!conditionMet && existingEvent
                   && hasReturnedToNormal(value, rule)) {
            // Active/Acknowledged → Inactive: 条件恢复
            clearAlarm(existingEventId);
        }
        // 条件已满足且已有告警 → 无状态变化（可能更新 tagValue）
    }
}

// ── 内部工具 ─────────────────────────────────────────────

bool AlarmService::evaluateCondition(double value, const AlarmRule &rule) const
{
    switch (rule.condition) {
    case AlarmCondition::GreaterThan:
        return value > rule.threshold;
    case AlarmCondition::LessThan:
        return value < rule.threshold;
    case AlarmCondition::GreaterOrEqual:
        return value >= rule.threshold;
    case AlarmCondition::LessOrEqual:
        return value <= rule.threshold;
    case AlarmCondition::Equal:
        return qFuzzyCompare(value, rule.threshold);
    case AlarmCondition::NotEqual:
        return !qFuzzyCompare(value, rule.threshold);
    case AlarmCondition::RateOfChange:
        return false; // handled separately in onTagValueChanged
    case AlarmCondition::BitPattern:
        return evaluateBitPatternAlarm(value, rule);
    }
    return false;
}

bool AlarmService::evaluateRocAlarm(const QString &tagName, double /*currentValue*/,
                                     const AlarmRule &rule) const
{
    auto it = m_tagHistory.constFind(tagName);
    if (it == m_tagHistory.constEnd() || it->size() < 2)
        return false;

    const auto &history = *it;
    const double windowSeconds = rule.rocWindowMs / 1000.0;
    if (windowSeconds <= 0.0)
        return false;

    const double rate = (history.last().second - history.first().second) / windowSeconds;
    return std::abs(rate) > rule.rocThreshold;
}

bool AlarmService::evaluateBitPatternAlarm(double currentValue, const AlarmRule &rule) const
{
    double intPart;
    if (std::modf(currentValue, &intPart) != 0.0)
        return false; // not integer-compatible
    return (static_cast<uint64_t>(currentValue) & rule.bitMask) == rule.bitMask;
}

bool AlarmService::hasReturnedToNormal(double currentValue, const AlarmRule &rule,
                                       double currentRate) const
{
    switch (rule.condition) {
    case AlarmCondition::GreaterThan:
    case AlarmCondition::GreaterOrEqual:
        return currentValue <= rule.threshold - rule.hysteresis;
    case AlarmCondition::LessThan:
    case AlarmCondition::LessOrEqual:
        return currentValue >= rule.threshold + rule.hysteresis;
    case AlarmCondition::Equal:
        return !qFuzzyCompare(currentValue, rule.threshold);
    case AlarmCondition::NotEqual:
        return qFuzzyCompare(currentValue, rule.threshold);
    case AlarmCondition::RateOfChange:
        return std::abs(currentRate) <= rule.rocThreshold * 0.9;
    case AlarmCondition::BitPattern:
        return !evaluateBitPatternAlarm(currentValue, rule);
    }
    return false;
}

void AlarmService::fireAlarm(const AlarmRule &rule, double tagValue)
{
    const QString eventId = QUuid::createUuid().toString(QUuid::Id128);

    AlarmEvent event;
    event.id = eventId;
    event.ruleId = rule.id;
    event.tagName = rule.tagName;
    event.tagValue = tagValue;
    event.threshold = rule.threshold;
    event.condition = conditionToString(rule.condition);
    event.priority = priorityToString(rule.priority);
    event.message = rule.message;
    event.state = AlarmState::Active;
    event.triggeredAt = QDateTime::currentDateTime();

    m_activeAlarms.insert(eventId, event);
    m_history.append(event);

    emit alarmTriggered(event);
    emit alarmStateChanged(event);

    qDebug().noquote()
        << "[AlarmService] alarm triggered: eventId='" << eventId
        << "'rule='" << rule.id
        << "'tag='" << rule.tagName
        << "'value=" << tagValue
        << "'threshold=" << rule.threshold;
}

QString AlarmService::conditionToString(AlarmCondition cond) const
{
    switch (cond) {
    case AlarmCondition::GreaterThan:    return QStringLiteral(">");
    case AlarmCondition::LessThan:       return QStringLiteral("<");
    case AlarmCondition::GreaterOrEqual: return QStringLiteral(">=");
    case AlarmCondition::LessOrEqual:    return QStringLiteral("<=");
    case AlarmCondition::Equal:          return QStringLiteral("==");
    case AlarmCondition::NotEqual:       return QStringLiteral("!=");
    case AlarmCondition::RateOfChange:   return QStringLiteral("d/dt");
    case AlarmCondition::BitPattern:     return QStringLiteral("bitmask");
    }
    return QStringLiteral("unknown");
}

QString AlarmService::priorityToString(AlarmPriority prio) const
{
    switch (prio) {
    case AlarmPriority::Low:      return QStringLiteral("low");
    case AlarmPriority::Medium:   return QStringLiteral("medium");
    case AlarmPriority::High:     return QStringLiteral("high");
    case AlarmPriority::Critical: return QStringLiteral("critical");
    }
    return QStringLiteral("unknown");
}

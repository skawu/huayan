#include "alarmservice.h"

#include <QDebug>
#include <QDateTime>
#include <QUuid>
#include <QtMath>

AlarmService::AlarmService(ITagService *tagService, QObject *parent)
    : IAlarmService(parent)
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

        const bool conditionMet = evaluateCondition(value, rule.threshold, rule.condition);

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
                   && hasReturnedToNormal(value, rule.threshold, rule.condition, rule.hysteresis)) {
            // Active/Acknowledged → Inactive: 条件恢复
            clearAlarm(existingEventId);
        }
        // 条件已满足且已有告警 → 无状态变化（可能更新 tagValue）
    }
}

// ── 内部工具 ─────────────────────────────────────────────

bool AlarmService::evaluateCondition(double value, double threshold,
                                     AlarmCondition condition) const
{
    switch (condition) {
    case AlarmCondition::GreaterThan:
        return value > threshold;
    case AlarmCondition::LessThan:
        return value < threshold;
    case AlarmCondition::GreaterOrEqual:
        return value >= threshold;
    case AlarmCondition::LessOrEqual:
        return value <= threshold;
    case AlarmCondition::Equal:
        return qFuzzyCompare(value, threshold);
    case AlarmCondition::NotEqual:
        return !qFuzzyCompare(value, threshold);
    }
    return false;
}

bool AlarmService::hasReturnedToNormal(double currentValue, double threshold,
                                       AlarmCondition condition, double hysteresis) const
{
    switch (condition) {
    case AlarmCondition::GreaterThan:
    case AlarmCondition::GreaterOrEqual:
        return currentValue <= threshold - hysteresis;
    case AlarmCondition::LessThan:
    case AlarmCondition::LessOrEqual:
        return currentValue >= threshold + hysteresis;
    case AlarmCondition::Equal:
        return !qFuzzyCompare(currentValue, threshold);
    case AlarmCondition::NotEqual:
        return qFuzzyCompare(currentValue, threshold);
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

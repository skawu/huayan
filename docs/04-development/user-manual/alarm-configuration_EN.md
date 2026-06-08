> Status: canonical-draft
> Language: EN
> Maintainer: Project Owner
> Last updated: 2026-06-06
> Pair: docs/04-development/user-manual/alarm-configuration.md
> History: 2026-06-06 created for V0.8.1.0 documentation supplementation

# Huayan Alarm Configuration Guide

## Alarm Model Overview

The Huayan alarm system has three core concepts:

### Severity Levels

| Level | Name | Description |
|-------|------|-------------|
| 1 | Warning | Informational alarm, needs attention but not urgent |
| 2 | Critical | Requires operator acknowledgment and handling |
| 3 | Emergency | Immediate action required |

### Alarm Types

| Type | Identifier | Description |
|------|-----------|-------------|
| High | HI | Triggers when value exceeds the threshold |
| High-High | HI_HI | Triggers when value exceeds a higher threshold (secondary alert) |
| Rate of Change | ROC | Triggers when value change rate exceeds the threshold |
| Low | LO | Triggers when value drops below threshold (reserved) |
| Low-Low | LO_LO | Triggers when value drops below a lower threshold (reserved) |
| Digital | Digital | Triggers on digital state change (reserved) |

### Alarm Data Sources

Alarm rules bind to project tags automatically. Each tag can have multiple alarm rules, supporting both HI and ROC rules on the same tag.

## Creating Alarm Definitions

Alarm rules can be configured in Designer via AlarmConfigDialog, or managed dynamically through the AlarmManager QML interface.

### Via AlarmManager QML Interface

AlarmManager exposes these methods to QML:

- `addRule(tagId, type, threshold, description, severity, deadband)` — Add an alarm rule
- `removeRule(ruleId)` — Remove a rule
- `updateRule(ruleId, tagId, type, threshold, description, severity, deadband)` — Update a rule
- `setRuleEnabled(ruleId, enabled)` — Enable or disable a rule

### Rule Parameters

- **tagId**: Format is `area/device/tag`, matching the MQTT tag path
- **threshold**: Trigger threshold (double)
- **deadband**: Hysteresis zone to prevent frequent toggling near threshold
- **description**: Alarm description text
- **severity**: `warning`, `critical`, or `emergency`

## Configuring Thresholds and Hysteresis

### Threshold Settings

Example for HI alarm:
- Set `threshold = 100.0`
- Alarm triggers when tag value >= 100.0
- Alarm clears when value drops below `100.0 - deadband`

### Hysteresis (Deadband)

Hysteresis prevents the alarm from toggling rapidly near the threshold:
- Set `deadband = 5.0`, `threshold = 100.0`
- Trigger condition: value >= 100.0
- Clear condition: value < 95.0 (threshold minus deadband)
- In the 95.0 to 100.0 range, alarm state stays unchanged

### Rate of Change (ROC) Alarms

ROC alarms monitor the speed of value change:
- threshold represents the maximum allowed change per second
- Example: `threshold = 10.0` means change faster than 10.0 per second triggers alarm
- AlarmManager caches previous value and timestamp for each tag to compute the rate

## Alarm Acknowledgment Workflow

AlarmManager implements a complete alarm lifecycle:

```
Raise -> Acknowledge -> Clear
```

### Raise
- `evaluateTag()` is called each time a tag value changes
- If the value satisfies rule conditions, an AlarmEvent is created and `alarmRaised` signal is emitted
- Alarm event state becomes `Active` (unacknowledged, uncleared)

### Acknowledge
- Operator calls `acknowledgeAlarm(eventId)` for a single alarm
- Or calls `acknowledgeAll()` to acknowledge all unacknowledged alarms
- Alarm state changes to `Acknowledged`
- `alarmAcknowledged` signal is emitted

### Clear
- When the tag value returns to the normal range (including deadband zone), the alarm can be cleared
- Call `clearAlarm(eventId)` to clear a specific alarm
- Cleared alarms enter the history record

## Alarm Logging and History

### Persistence

AlarmManager persists data to fcntl-locked JSON files:

- `rules.json`: All alarm rule definitions
- `events.json`: All alarm event records (including cleared history)

JSON files use an atomic write strategy: write to a temp file, then rename to the target path.

### Query Interface

AlarmManager provides QML access via:
- `activeAlarmsAsVariant()` — Currently active (uncleared) alarms
- `alarmHistoryAsVariant()` — Full alarm history (including cleared)
- `unacknowledgedCount()` — Unacknowledged alarm count
- `alarmRulesAsVariant()` — Current rule list

### UI Components

- **AlarmListPanel.qml**: Alarm list panel showing active alarms with acknowledge support
- **AlarmConfigDialog.qml**: Alarm rule configuration dialog for add/edit/delete
- **AlarmNotificationBar.qml**: Floating notification bar with slide-in animation on new alarms

## Best Practices

1. Configure tiered alarms (HI + HI_HI) for critical equipment to avoid missed alerts from a single threshold
2. Set a reasonable deadband (typically 5%-10% of threshold) to reduce chatter
3. Use ROC alarms for rapidly fluctuating tags instead of fixed thresholds
4. Review alarm history periodically and tune rule parameters to reduce false positives
5. Add handling notes when acknowledging alarms for audit traceability

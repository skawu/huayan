#include "DIBlock.h"

#include <QtMath>

DIBlock::DIBlock(QObject *parent)
    : BasicFunctionBlock(parent)
{
    // ── 事件端口 ──────────────────────────────────────────────
    eventInputs.append({QStringLiteral("UPDATE"), true /* isInput */});
    eventOutputs.append({QStringLiteral("UPDATED"), false /* isInput */});
    eventOutputs.append({QStringLiteral("ERROR"),   false /* isInput */});

    // ── 数据输入 ──────────────────────────────────────────────
    dataInputs.append({QStringLiteral("DEBOUNCE_MS"), QVariant(10),  QVariant(10), true});
    dataInputs.append({QStringLiteral("INVERT"),      QVariant(false), QVariant(false), true});

    // ── 数据输出 ──────────────────────────────────────────────
    dataOutputs.append({QStringLiteral("VALUE"),      QVariant(false), QVariant(false), false});
    dataOutputs.append({QStringLiteral("RAW_VALUE"),  QVariant(false), QVariant(false), false});
    dataOutputs.append({QStringLiteral("QUALITY"),    QVariant(false), QVariant(false), false});

    // ── ECC 自环 ──────────────────────────────────────────────
    ecc.initialState = QStringLiteral("UPDATE_STATE");

    ECState updateState;
    updateState.name = QStringLiteral("UPDATE_STATE");
    updateState.actions = { QStringLiteral("UPDATE") };
    ecc.states.append(updateState);

    ECTransition t;
    t.sourceState = QStringLiteral("UPDATE_STATE");
    t.targetState = QStringLiteral("UPDATE_STATE");
    t.eventInput = QStringLiteral("UPDATE");
    ecc.transitions.append(t);
}

// ── Q_PROPERTY 访问器 ────────────────────────────────────────────────────────

int DIBlock::debounceMs() const
{
    for (const auto &di : dataInputs) {
        if (di.name == QStringLiteral("DEBOUNCE_MS"))
            return di.value.toInt();
    }
    return 10;
}

void DIBlock::setDebounceMs(int v)
{
    for (auto &di : dataInputs) {
        if (di.name == QStringLiteral("DEBOUNCE_MS")) {
            di.value = QVariant(v);
            emit debounceMsChanged();
            return;
        }
    }
}

bool DIBlock::invert() const
{
    for (const auto &di : dataInputs) {
        if (di.name == QStringLiteral("INVERT"))
            return di.value.toBool();
    }
    return false;
}

void DIBlock::setInvert(bool v)
{
    for (auto &di : dataInputs) {
        if (di.name == QStringLiteral("INVERT")) {
            di.value = QVariant(v);
            emit invertChanged();
            return;
        }
    }
}

// ── 算法 ──────────────────────────────────────────────────────────────────────

void DIBlock::executeAlgorithm(const QString &name)
{
    if (name != QStringLiteral("UPDATE")) {
        triggerOutputEvent(QStringLiteral("ERROR"));
        return;
    }

    int debounceMsVal = 10;
    bool invertVal = false;
    bool rawValue = false;

    for (const auto &di : dataInputs) {
        if (di.name == QStringLiteral("DEBOUNCE_MS"))
            debounceMsVal = di.value.toInt();
        else if (di.name == QStringLiteral("INVERT"))
            invertVal = di.value.toBool();
    }

    // 读取 RAW_VALUE（输出端口作为暂存）
    for (const auto &dout : dataOutputs) {
        if (dout.name == QStringLiteral("RAW_VALUE")) {
            rawValue = dout.value.toBool();
            break;
        }
    }

    if (debounceMsVal < 0) {
        for (auto &dout : dataOutputs) {
            if (dout.name == QStringLiteral("QUALITY"))
                dout.value = QVariant(false);
        }
        triggerOutputEvent(QStringLiteral("ERROR"));
        return;
    }

    // 消抖逻辑：若 RAW_VALUE 未变化则递增稳定计数，变化则重置计数
    bool value = false;
    if (debounceMsVal > 0) {
        if (rawValue == m_prevRawValue) {
            m_stableCountMs += 1; // 每次 UPDATE = 1ms 固定步进
            if (m_stableCountMs >= debounceMsVal) {
                value = rawValue;
                m_stableCountMs = debounceMsVal; // 饱和
            } else {
                // 保持上次输出不变（未达到消抖时间）
                for (const auto &dout : dataOutputs) {
                    if (dout.name == QStringLiteral("VALUE")) {
                        value = dout.value.toBool();
                        break;
                    }
                }
            }
        } else {
            m_stableCountMs = 1; // 从 1 开始计数，与 debounceMsVal >= 比较一致
            m_prevRawValue = rawValue;
            // 保持上次输出
            for (const auto &dout : dataOutputs) {
                if (dout.name == QStringLiteral("VALUE")) {
                    value = dout.value.toBool();
                    break;
                }
            }
        }
    } else {
        // debounceMsVal == 0：无消抖，直通
        value = rawValue;
    }

    // 反相
    if (invertVal)
        value = !value;

    // 写输出
    for (auto &dout : dataOutputs) {
        if (dout.name == QStringLiteral("VALUE"))
            dout.value = QVariant(value);
        else if (dout.name == QStringLiteral("QUALITY"))
            dout.value = QVariant(true);
    }

    triggerOutputEvent(QStringLiteral("UPDATED"));
}

// ── 序列化 ────────────────────────────────────────────────────────────────────

QJsonObject DIBlock::toJson() const
{
    QJsonObject obj = BasicFunctionBlock::toJson();
    obj[QStringLiteral("blockType")] = QString::fromLatin1(BLOCK_TYPE);
    obj[QStringLiteral("prevRawValue")] = m_prevRawValue;
    obj[QStringLiteral("stableCountMs")] = m_stableCountMs;
    return obj;
}

void DIBlock::fromJson(const QJsonObject &json)
{
    BasicFunctionBlock::fromJson(json);
    m_prevRawValue = json.value(QStringLiteral("prevRawValue")).toBool(false);
    m_stableCountMs = json.value(QStringLiteral("stableCountMs")).toInt(0);
}

#include "DOBlock.h"

DOBlock::DOBlock(QObject *parent)
    : BasicFunctionBlock(parent)
{
    // ── 事件端口 ──────────────────────────────────────────────
    eventInputs.append({QStringLiteral("WRITE"), true /* isInput */});
    eventOutputs.append({QStringLiteral("WRITTEN"), false /* isInput */});
    eventOutputs.append({QStringLiteral("ERROR"),   false /* isInput */});

    // ── 数据输入 ──────────────────────────────────────────────
    dataInputs.append({QStringLiteral("VALUE"),         QVariant(false), QVariant(false), true});
    dataInputs.append({QStringLiteral("INVERT"),        QVariant(false), QVariant(false), true});
    dataInputs.append({QStringLiteral("INITIAL_STATE"), QVariant(false), QVariant(false), true});

    // ── 数据输出 ──────────────────────────────────────────────
    dataOutputs.append({QStringLiteral("CURRENT_OUTPUT"), QVariant(false), QVariant(false), false});
    dataOutputs.append({QStringLiteral("QUALITY"),        QVariant(false), QVariant(false), false});

    // ── ECC 自环 ──────────────────────────────────────────────
    ecc.initialState = QStringLiteral("WRITE_STATE");

    ECState writeState;
    writeState.name = QStringLiteral("WRITE_STATE");
    writeState.actions = { QStringLiteral("WRITE") };
    ecc.states.append(writeState);

    ECTransition t;
    t.sourceState = QStringLiteral("WRITE_STATE");
    t.targetState = QStringLiteral("WRITE_STATE");
    t.eventInput = QStringLiteral("WRITE");
    ecc.transitions.append(t);
}

// ── Q_PROPERTY 访问器 ────────────────────────────────────────────────────────

bool DOBlock::invert() const
{
    for (const auto &di : dataInputs) {
        if (di.name == QStringLiteral("INVERT"))
            return di.value.toBool();
    }
    return false;
}

void DOBlock::setInvert(bool v)
{
    for (auto &di : dataInputs) {
        if (di.name == QStringLiteral("INVERT")) {
            di.value = QVariant(v);
            emit invertChanged();
            return;
        }
    }
}

bool DOBlock::initialState() const
{
    for (const auto &di : dataInputs) {
        if (di.name == QStringLiteral("INITIAL_STATE"))
            return di.value.toBool();
    }
    return false;
}

void DOBlock::setInitialState(bool v)
{
    for (auto &di : dataInputs) {
        if (di.name == QStringLiteral("INITIAL_STATE")) {
            di.value = QVariant(v);
            emit initialStateOutputChanged();
            return;
        }
    }
}

// ── 算法 ──────────────────────────────────────────────────────────────────────

void DOBlock::executeAlgorithm(const QString &name)
{
    if (name != QStringLiteral("WRITE")) {
        triggerOutputEvent(QStringLiteral("ERROR"));
        return;
    }

    bool value = false, invertVal = false;

    for (const auto &di : dataInputs) {
        if (di.name == QStringLiteral("VALUE"))
            value = di.value.toBool();
        else if (di.name == QStringLiteral("INVERT"))
            invertVal = di.value.toBool();
    }

    // 反相输出
    bool output = invertVal ? !value : value;

    // 首次 WRITE 标记
    m_written = true;

    for (auto &dout : dataOutputs) {
        if (dout.name == QStringLiteral("CURRENT_OUTPUT"))
            dout.value = QVariant(output);
        else if (dout.name == QStringLiteral("QUALITY"))
            dout.value = QVariant(true);
    }

    triggerOutputEvent(QStringLiteral("WRITTEN"));
}

// ── 序列化 ────────────────────────────────────────────────────────────────────

QJsonObject DOBlock::toJson() const
{
    QJsonObject obj = BasicFunctionBlock::toJson();
    obj[QStringLiteral("blockType")] = QString::fromLatin1(BLOCK_TYPE);
    obj[QStringLiteral("written")] = m_written;
    return obj;
}

void DOBlock::fromJson(const QJsonObject &json)
{
    BasicFunctionBlock::fromJson(json);
    m_written = json.value(QStringLiteral("written")).toBool(false);
}

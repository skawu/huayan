#include "AOBlock.h"

#include <QtMath>

AOBlock::AOBlock(QObject *parent)
    : BasicFunctionBlock(parent)
{
    // ── 事件端口 ──────────────────────────────────────────────
    eventInputs.append({QStringLiteral("WRITE"), true /* isInput */});
    eventOutputs.append({QStringLiteral("WRITTEN"), false /* isInput */});
    eventOutputs.append({QStringLiteral("ERROR"),   false /* isInput */});

    // ── 数据输入 ──────────────────────────────────────────────
    dataInputs.append({QStringLiteral("VALUE"),       QVariant(0.0),         QVariant(0.0),         true});
    dataInputs.append({QStringLiteral("RANGE_MIN"),   QVariant(0.0),         QVariant(0.0),         true});
    dataInputs.append({QStringLiteral("RANGE_MAX"),   QVariant(100.0),       QVariant(100.0),       true});
    dataInputs.append({QStringLiteral("OUTPUT_TYPE"), QVariant(QStringLiteral("0-10V")), QVariant(QStringLiteral("0-10V")), true});

    // ── 数据输出 ──────────────────────────────────────────────
    dataOutputs.append({QStringLiteral("CURRENT_OUTPUT"), QVariant(0.0),   QVariant(0.0),   false});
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

double AOBlock::rangeMin() const
{
    for (const auto &di : dataInputs) {
        if (di.name == QStringLiteral("RANGE_MIN"))
            return di.value.toDouble();
    }
    return 0.0;
}

void AOBlock::setRangeMin(double v)
{
    for (auto &di : dataInputs) {
        if (di.name == QStringLiteral("RANGE_MIN")) {
            di.value = QVariant(v);
            emit rangeMinChanged();
            return;
        }
    }
}

double AOBlock::rangeMax() const
{
    for (const auto &di : dataInputs) {
        if (di.name == QStringLiteral("RANGE_MAX"))
            return di.value.toDouble();
    }
    return 100.0;
}

void AOBlock::setRangeMax(double v)
{
    for (auto &di : dataInputs) {
        if (di.name == QStringLiteral("RANGE_MAX")) {
            di.value = QVariant(v);
            emit rangeMaxChanged();
            return;
        }
    }
}

QString AOBlock::outputType() const
{
    for (const auto &di : dataInputs) {
        if (di.name == QStringLiteral("OUTPUT_TYPE"))
            return di.value.toString();
    }
    return QStringLiteral("0-10V");
}

void AOBlock::setOutputType(const QString &v)
{
    for (auto &di : dataInputs) {
        if (di.name == QStringLiteral("OUTPUT_TYPE")) {
            di.value = QVariant(v);
            emit outputTypeChanged();
            return;
        }
    }
}

// ── 算法 ──────────────────────────────────────────────────────────────────────

void AOBlock::executeAlgorithm(const QString &name)
{
    if (name != QStringLiteral("WRITE")) {
        triggerOutputEvent(QStringLiteral("ERROR"));
        return;
    }

    double value = 0.0, rangeMinVal = 0.0, rangeMaxVal = 100.0;

    for (const auto &di : dataInputs) {
        if (di.name == QStringLiteral("VALUE"))
            value = di.value.toDouble();
        else if (di.name == QStringLiteral("RANGE_MIN"))
            rangeMinVal = di.value.toDouble();
        else if (di.name == QStringLiteral("RANGE_MAX"))
            rangeMaxVal = di.value.toDouble();
    }

    // 校验量程
    if (rangeMaxVal <= rangeMinVal) {
        for (auto &dout : dataOutputs) {
            if (dout.name == QStringLiteral("QUALITY"))
                dout.value = QVariant(false);
        }
        triggerOutputEvent(QStringLiteral("ERROR"));
        return;
    }

    // 限幅输出
    double clamped = qBound(rangeMinVal, value, rangeMaxVal);

    for (auto &dout : dataOutputs) {
        if (dout.name == QStringLiteral("CURRENT_OUTPUT"))
            dout.value = QVariant(clamped);
        else if (dout.name == QStringLiteral("QUALITY"))
            dout.value = QVariant(true);
    }

    triggerOutputEvent(QStringLiteral("WRITTEN"));
}

// ── 序列化 ────────────────────────────────────────────────────────────────────

QJsonObject AOBlock::toJson() const
{
    QJsonObject obj = BasicFunctionBlock::toJson();
    obj[QStringLiteral("blockType")] = QString::fromLatin1(BLOCK_TYPE);
    return obj;
}

void AOBlock::fromJson(const QJsonObject &json)
{
    BasicFunctionBlock::fromJson(json);
}

#include "PIDBlock.h"

#include <QtMath>

PIDBlock::PIDBlock(QObject *parent)
    : BasicFunctionBlock(parent)
{
    // ── 事件端口 ──────────────────────────────────────────────
    eventInputs.append({QStringLiteral("CYCLE"), true /* isInput */});
    eventOutputs.append({QStringLiteral("CYCLED"), false /* isInput */});
    eventOutputs.append({QStringLiteral("ERROR"),  false /* isInput */});

    // ── 数据输入 ──────────────────────────────────────────────
    dataInputs.append({QStringLiteral("SETPOINT"),          QVariant(0.0),   QVariant(0.0),   true});
    dataInputs.append({QStringLiteral("PV"),                QVariant(0.0),   QVariant(0.0),   true});
    dataInputs.append({QStringLiteral("KP"),                QVariant(1.0),   QVariant(1.0),   true});
    dataInputs.append({QStringLiteral("KI"),                QVariant(0.0),   QVariant(0.0),   true});
    dataInputs.append({QStringLiteral("KD"),                QVariant(0.0),   QVariant(0.0),   true});
    dataInputs.append({QStringLiteral("INTEGRAL_LIMIT_MIN"), QVariant(-100.0), QVariant(-100.0), true});
    dataInputs.append({QStringLiteral("INTEGRAL_LIMIT_MAX"), QVariant(100.0),  QVariant(100.0),  true});

    // ── 数据输出 ──────────────────────────────────────────────
    dataOutputs.append({QStringLiteral("OUTPUT"),   QVariant(0.0), QVariant(0.0), false});
    dataOutputs.append({QStringLiteral("P_TERM"),   QVariant(0.0), QVariant(0.0), false});
    dataOutputs.append({QStringLiteral("I_TERM"),   QVariant(0.0), QVariant(0.0), false});
    dataOutputs.append({QStringLiteral("D_TERM"),   QVariant(0.0), QVariant(0.0), false});
    dataOutputs.append({QStringLiteral("ERROR_VAL"), QVariant(0.0), QVariant(0.0), false});

    // ── ECC 自环 ──────────────────────────────────────────────
    ecc.initialState = QStringLiteral("CYCLE_STATE");

    ECState cycleState;
    cycleState.name = QStringLiteral("CYCLE_STATE");
    cycleState.actions = { QStringLiteral("CYCLE") };
    ecc.states.append(cycleState);

    ECTransition t;
    t.sourceState = QStringLiteral("CYCLE_STATE");
    t.targetState = QStringLiteral("CYCLE_STATE");
    t.eventInput = QStringLiteral("CYCLE");
    ecc.transitions.append(t);
}

// ── Q_PROPERTY 访问器 ────────────────────────────────────────────────────────

double PIDBlock::setpoint() const
{
    for (const auto &di : dataInputs) {
        if (di.name == QStringLiteral("SETPOINT"))
            return di.value.toDouble();
    }
    return 0.0;
}

void PIDBlock::setSetpoint(double v)
{
    for (auto &di : dataInputs) {
        if (di.name == QStringLiteral("SETPOINT")) {
            di.value = QVariant(v);
            emit setpointChanged();
            return;
        }
    }
}

double PIDBlock::kp() const
{
    for (const auto &di : dataInputs) {
        if (di.name == QStringLiteral("KP"))
            return di.value.toDouble();
    }
    return 1.0;
}

void PIDBlock::setKp(double v)
{
    for (auto &di : dataInputs) {
        if (di.name == QStringLiteral("KP")) {
            di.value = QVariant(v);
            emit kpChanged();
            return;
        }
    }
}

double PIDBlock::ki() const
{
    for (const auto &di : dataInputs) {
        if (di.name == QStringLiteral("KI"))
            return di.value.toDouble();
    }
    return 0.0;
}

void PIDBlock::setKi(double v)
{
    for (auto &di : dataInputs) {
        if (di.name == QStringLiteral("KI")) {
            di.value = QVariant(v);
            emit kiChanged();
            return;
        }
    }
}

double PIDBlock::kd() const
{
    for (const auto &di : dataInputs) {
        if (di.name == QStringLiteral("KD"))
            return di.value.toDouble();
    }
    return 0.0;
}

void PIDBlock::setKd(double v)
{
    for (auto &di : dataInputs) {
        if (di.name == QStringLiteral("KD")) {
            di.value = QVariant(v);
            emit kdChanged();
            return;
        }
    }
}

// ── 算法 ──────────────────────────────────────────────────────────────────────

void PIDBlock::executeAlgorithm(const QString &name)
{
    if (name != QStringLiteral("CYCLE")) {
        triggerOutputEvent(QStringLiteral("ERROR"));
        return;
    }

    // 读取所有输入
    double setpoint = 0.0, pv = 0.0, kp = 1.0, ki = 0.0, kd = 0.0;
    double intLimMin = -100.0, intLimMax = 100.0;

    for (const auto &di : dataInputs) {
        if (di.name == QStringLiteral("SETPOINT"))
            setpoint = di.value.toDouble();
        else if (di.name == QStringLiteral("PV"))
            pv = di.value.toDouble();
        else if (di.name == QStringLiteral("KP"))
            kp = di.value.toDouble();
        else if (di.name == QStringLiteral("KI"))
            ki = di.value.toDouble();
        else if (di.name == QStringLiteral("KD"))
            kd = di.value.toDouble();
        else if (di.name == QStringLiteral("INTEGRAL_LIMIT_MIN"))
            intLimMin = di.value.toDouble();
        else if (di.name == QStringLiteral("INTEGRAL_LIMIT_MAX"))
            intLimMax = di.value.toDouble();
    }

    // 校验
    if (intLimMax <= intLimMin || kp < 0.0 || ki < 0.0 || kd < 0.0) {
        triggerOutputEvent(QStringLiteral("ERROR"));
        return;
    }

    const double dt = 1.0; // 固定采样时间

    // 位置式 PID
    double error = setpoint - pv;

    // P 项
    double pTerm = kp * error;

    // I 项（积分限幅）
    double iTerm = 0.0;
    if (ki > 0.0) {
        m_integralAccum += ki * error * dt;
        m_integralAccum = qBound(intLimMin, m_integralAccum, intLimMax);
        iTerm = m_integralAccum;
    }

    // D 项
    double dTerm = 0.0;
    if (kd > 0.0 && !m_firstCycle) {
        dTerm = kd * (error - m_prevError) / dt;
    }

    // 总输出
    double output = pTerm + iTerm + dTerm;

    // 更新状态
    m_prevError = error;
    m_firstCycle = false;

    // 写出输出
    for (auto &dout : dataOutputs) {
        if (dout.name == QStringLiteral("OUTPUT"))
            dout.value = QVariant(output);
        else if (dout.name == QStringLiteral("P_TERM"))
            dout.value = QVariant(pTerm);
        else if (dout.name == QStringLiteral("I_TERM"))
            dout.value = QVariant(iTerm);
        else if (dout.name == QStringLiteral("D_TERM"))
            dout.value = QVariant(dTerm);
        else if (dout.name == QStringLiteral("ERROR_VAL"))
            dout.value = QVariant(error);
    }

    triggerOutputEvent(QStringLiteral("CYCLED"));
}

// ── 序列化 ────────────────────────────────────────────────────────────────────

QJsonObject PIDBlock::toJson() const
{
    QJsonObject obj = BasicFunctionBlock::toJson();
    obj[QStringLiteral("blockType")] = QString::fromLatin1(BLOCK_TYPE);
    obj[QStringLiteral("integralAccum")] = m_integralAccum;
    obj[QStringLiteral("prevError")] = m_prevError;
    obj[QStringLiteral("firstCycle")] = m_firstCycle;
    return obj;
}

void PIDBlock::fromJson(const QJsonObject &json)
{
    BasicFunctionBlock::fromJson(json);
    m_integralAccum = json.value(QStringLiteral("integralAccum")).toDouble(0.0);
    m_prevError = json.value(QStringLiteral("prevError")).toDouble(0.0);
    m_firstCycle = json.value(QStringLiteral("firstCycle")).toBool(true);
}

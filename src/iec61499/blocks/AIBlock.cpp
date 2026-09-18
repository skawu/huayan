#include "AIBlock.h"

#include <QtMath>

AIBlock::AIBlock(QObject *parent)
    : BasicFunctionBlock(parent)
{
    // ── 事件端口 ──────────────────────────────────────────────
    eventInputs.append({QStringLiteral("UPDATE"), true /* isInput */});
    eventOutputs.append({QStringLiteral("UPDATED"), false /* isInput */});
    eventOutputs.append({QStringLiteral("ERROR"),  false /* isInput */});

    // ── 数据输入 ──────────────────────────────────────────────
    dataInputs.append({QStringLiteral("SCALING_MIN"), QVariant(0.0),   QVariant(0.0),   true});
    dataInputs.append({QStringLiteral("SCALING_MAX"), QVariant(100.0), QVariant(100.0), true});
    dataInputs.append({QStringLiteral("FILTER_TC"),   QVariant(0.0),   QVariant(0.0),   true});

    // ── 数据输出 ──────────────────────────────────────────────
    dataOutputs.append({QStringLiteral("VALUE"),      QVariant(0.0), QVariant(0.0), false});
    dataOutputs.append({QStringLiteral("RAW_VALUE"),  QVariant(0.0), QVariant(0.0), false});
    dataOutputs.append({QStringLiteral("QUALITY"),    QVariant(false), QVariant(false), false});

    // ── ECC 设置 ──────────────────────────────────────────────
    // 自环转移：每个 UPDATE 事件都执行 UPDATE 算法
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

double AIBlock::scalingMin() const
{
    for (const auto &di : dataInputs) {
        if (di.name == QStringLiteral("SCALING_MIN"))
            return di.value.toDouble();
    }
    return 0.0;
}

void AIBlock::setScalingMin(double v)
{
    for (auto &di : dataInputs) {
        if (di.name == QStringLiteral("SCALING_MIN")) {
            di.value = QVariant(v);
            emit scalingMinChanged();
            return;
        }
    }
}

double AIBlock::scalingMax() const
{
    for (const auto &di : dataInputs) {
        if (di.name == QStringLiteral("SCALING_MAX"))
            return di.value.toDouble();
    }
    return 100.0;
}

void AIBlock::setScalingMax(double v)
{
    for (auto &di : dataInputs) {
        if (di.name == QStringLiteral("SCALING_MAX")) {
            di.value = QVariant(v);
            emit scalingMaxChanged();
            return;
        }
    }
}

double AIBlock::filterTc() const
{
    for (const auto &di : dataInputs) {
        if (di.name == QStringLiteral("FILTER_TC"))
            return di.value.toDouble();
    }
    return 0.0;
}

void AIBlock::setFilterTc(double v)
{
    for (auto &di : dataInputs) {
        if (di.name == QStringLiteral("FILTER_TC")) {
            di.value = QVariant(v);
            emit filterTcChanged();
            return;
        }
    }
}

// ── 算法 ──────────────────────────────────────────────────────────────────────

void AIBlock::executeAlgorithm(const QString &name)
{
    if (name != QStringLiteral("UPDATE")) {
        triggerOutputEvent(QStringLiteral("ERROR"));
        return;
    }

    // 读取输入值
    double scalingMinVal = 0.0, scalingMaxVal = 100.0, filterTcVal = 0.0;
    double rawValue = 0.0;
    bool foundAll = true;

    for (const auto &di : dataInputs) {
        if (di.name == QStringLiteral("SCALING_MIN")) {
            scalingMinVal = di.value.toDouble();
        } else if (di.name == QStringLiteral("SCALING_MAX")) {
            scalingMaxVal = di.value.toDouble();
        } else if (di.name == QStringLiteral("FILTER_TC")) {
            filterTcVal = di.value.toDouble();
        }
    }

    // 查找 RAW_VALUE（输出端口兼作原始值暂存区）
    for (auto &dout : dataOutputs) {
        if (dout.name == QStringLiteral("RAW_VALUE")) {
            rawValue = dout.value.toDouble();
            break;
        }
    }

    // 校验量程
    if (scalingMaxVal <= scalingMinVal) {
        for (auto &dout : dataOutputs) {
            if (dout.name == QStringLiteral("QUALITY"))
                dout.value = QVariant(false);
        }
        triggerOutputEvent(QStringLiteral("ERROR"));
        return;
    }

    // 缩放：将 rawValue 映射到 [0,1] 再到 [scalingMin, scalingMax]
    // 假设 RAW_VALUE 范围为 [0, 100]（百分比）
    double normalized = qBound(0.0, rawValue / 100.0, 1.0);
    double scaled = scalingMinVal + normalized * (scalingMaxVal - scalingMinVal);

    // 一阶低通滤波（FILTER_TC > 0 时启用，dt=1.0 固定）
    double filtered = scaled;
    if (filterTcVal > 0.0) {
        const double dt = 1.0;
        double alpha = dt / (filterTcVal + dt); // α = Δt / (Tc + Δt)
        filtered = (1.0 - alpha) * m_prevFilteredValue + alpha * scaled;
        m_prevFilteredValue = filtered;
    } else {
        m_prevFilteredValue = scaled;
    }

    // 写出输出
    for (auto &dout : dataOutputs) {
        if (dout.name == QStringLiteral("VALUE")) {
            dout.value = QVariant(filtered);
        } else if (dout.name == QStringLiteral("QUALITY")) {
            dout.value = QVariant(true);
        }
    }

    triggerOutputEvent(QStringLiteral("UPDATED"));
}

// ── 序列化 ────────────────────────────────────────────────────────────────────

QJsonObject AIBlock::toJson() const
{
    QJsonObject obj = BasicFunctionBlock::toJson();
    obj[QStringLiteral("blockType")] = QString::fromLatin1(BLOCK_TYPE);
    obj[QStringLiteral("prevFilteredValue")] = m_prevFilteredValue;
    return obj;
}

void AIBlock::fromJson(const QJsonObject &json)
{
    BasicFunctionBlock::fromJson(json);
    m_prevFilteredValue = json.value(QStringLiteral("prevFilteredValue")).toDouble(0.0);
}

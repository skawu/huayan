#include "ECCEngine.h"

#include <QtMath>

// ── 公共接口 ────────────────────────────────────────────────────────────────

void ECCEngine::onEvent(BasicFunctionBlock *fb, const QString &eventName)
{
    if (!fb)
        return;

    // 首次调用时初始化当前状态
    if (fb->m_currentState.isEmpty())
        fb->m_currentState = fb->ecc.initialState;

    // 遍历转移表，查找第一个匹配的转移
    for (const auto &t : fb->ecc.transitions) {
        if (t.sourceState != fb->m_currentState)
            continue;
        if (t.eventInput != eventName)
            continue;

        // 守卫条件评估
        if (!t.guardCondition.isEmpty() && !evaluateGuard(fb, t.guardCondition))
            continue;

        // 转移触发：更新当前状态
        fb->m_currentState = t.targetState;

        // 执行目标状态关联的算法动作
        const ECState *target = findState(fb, t.targetState);
        if (target) {
            for (const auto &action : target->actions)
                fb->executeAlgorithm(action);
        }

        // 只处理第一个匹配的转移（IEC 61499 语义）
        return;
    }
}

// ── 守卫评估 ────────────────────────────────────────────────────────────────

bool ECCEngine::evaluateGuard(const BasicFunctionBlock *fb, const QString &guardCondition) const
{
    const QString guard = guardCondition.trimmed();
    if (guard.isEmpty())
        return true;

    // 支持的运算符（按长度降序匹配，防止 ">=" 被误认为 ">"）
    static const QStringList operators = {
        QStringLiteral(">="), QStringLiteral("<="),
        QStringLiteral("=="), QStringLiteral("!="),
        QStringLiteral(">"),  QStringLiteral("<")
    };

    for (const auto &op : operators) {
        const int idx = guard.indexOf(op);
        if (idx <= 0)
            continue;

        const QString dataName = guard.left(idx).trimmed();
        const QString valueStr = guard.mid(idx + op.length()).trimmed();

        const QVariant dataValue = findDataValue(fb, dataName);
        if (!dataValue.isValid())
            return false;

        bool ok1 = false, ok2 = false;
        const double d1 = dataValue.toDouble(&ok1);
        const double d2 = valueStr.toDouble(&ok2);

        if (ok1 && ok2)
            return compareNumeric(d1, op, d2);

        return compareString(dataValue.toString(), op, valueStr);
    }

    // 无运算符：视为布尔检查 — 仅当数据端口值为 truthy 时通过
    const QVariant boolValue = findDataValue(fb, guard);
    return boolValue.isValid() && boolValue.toBool();
}

bool ECCEngine::compareNumeric(double lhs, const QString &op, double rhs) const
{
    if (op == QStringLiteral("==")) return qFuzzyCompare(lhs, rhs);
    if (op == QStringLiteral("!=")) return !qFuzzyCompare(lhs, rhs);
    if (op == QStringLiteral(">"))  return lhs > rhs;
    if (op == QStringLiteral("<"))  return lhs < rhs;
    if (op == QStringLiteral(">=")) return lhs >= rhs;
    if (op == QStringLiteral("<=")) return lhs <= rhs;
    return false;
}

bool ECCEngine::compareString(const QString &lhs, const QString &op, const QString &rhs) const
{
    if (op == QStringLiteral("==")) return lhs == rhs;
    if (op == QStringLiteral("!=")) return lhs != rhs;
    return false;
}

// ── 内部辅助 ────────────────────────────────────────────────────────────────

QVariant ECCEngine::findDataValue(const BasicFunctionBlock *fb, const QString &name) const
{
    for (const auto &di : fb->dataInputs) {
        if (di.name == name)
            return di.value;
    }
    for (const auto &dout : fb->dataOutputs) {
        if (dout.name == name)
            return dout.value;
    }
    return {};
}

const ECState *ECCEngine::findState(const BasicFunctionBlock *fb, const QString &name) const
{
    for (const auto &s : fb->ecc.states) {
        if (s.name == name)
            return &s;
    }
    return nullptr;
}

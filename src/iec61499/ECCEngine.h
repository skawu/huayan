#ifndef HUAYAN_IEC61499_ECCENGINE_H
#define HUAYAN_IEC61499_ECCENGINE_H

#include "FunctionBlock.h"

#include <QString>

/// @brief ECC（执行控制图）执行引擎
///
/// 实现 IEC 61499 基本功能块的事件驱动状态机执行语义。
/// 纯引擎，无 QObject 继承，避免信号循环。
///
/// 执行流程：
/// 1. onEvent() 接收事件输入
/// 2. 从 currentState 查找所有匹配的转移（eventInput 匹配 + guard 通过）
/// 3. 更新 currentState 为 targetState
/// 4. 执行目标状态关联的算法动作
class ECCEngine
{
public:
    ECCEngine() = default;
    ~ECCEngine() = default;

    ECCEngine(const ECCEngine &) = delete;
    ECCEngine &operator=(const ECCEngine &) = delete;

    /// @brief 事件驱动入口
    ///
    /// 当功能块接收到事件输入时调用此方法。
    /// 如果 m_currentState 未初始化，则使用 ecc.initialState。
    ///
    /// @param fb    目标基本功能块
    /// @param eventName 触发事件名称（与 eventInputs 端口名对应）
    void onEvent(BasicFunctionBlock *fb, const QString &eventName);

private:
    bool evaluateGuard(const BasicFunctionBlock *fb, const QString &guardCondition) const;
    bool compareNumeric(double lhs, const QString &op, double rhs) const;
    bool compareString(const QString &lhs, const QString &op, const QString &rhs) const;
    QVariant findDataValue(const BasicFunctionBlock *fb, const QString &name) const;
    const ECState *findState(const BasicFunctionBlock *fb, const QString &name) const;
};

#endif // HUAYAN_IEC61499_ECCENGINE_H

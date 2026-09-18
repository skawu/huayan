#ifndef HUAYAN_IEC61499_BLOCKS_PIDBLOCK_H
#define HUAYAN_IEC61499_BLOCKS_PIDBLOCK_H

#include "huayan_iec61499_model_export.h"

#include "../FunctionBlock.h"

/// @brief PID 控制器功能块（PIDBlock）
///
/// IEC 61499 BasicFunctionBlock，实现标准位置式 PID 控制器。
/// 支持可配置 Kp/Ki/Kd、设定值和积分限幅。
///
/// 端口定义：
/// - 事件输入: CYCLE
/// - 事件输出: CYCLED, ERROR
/// - 数据输入: SETPOINT(REAL), PV(REAL), KP(REAL), KI(REAL), KD(REAL),
///             INTEGRAL_LIMIT_MIN(REAL), INTEGRAL_LIMIT_MAX(REAL)
/// - 数据输出: OUTPUT(REAL), P_TERM(REAL), I_TERM(REAL), D_TERM(REAL), ERROR_VAL(REAL)
///
/// executeAlgorithm "CYCLE":
///   标准位置式 PID 算法，固定采样时间 dt=1.0：
///     error = SETPOINT - PV
///     P = KP * error
///     integral += KI * error * dt（限幅到 [INTEGRAL_LIMIT_MIN, INTEGRAL_LIMIT_MAX]）
///     D = KD * (error - prevError) / dt
///     OUTPUT = P + integral + D
///   Kp/Ki/Kd 固定不变（不自适应）。
class HUAYAN_IEC61499_MODEL_EXPORT PIDBlock : public BasicFunctionBlock
{
    Q_OBJECT
    Q_PROPERTY(double setpoint READ setpoint WRITE setSetpoint NOTIFY setpointChanged)
    Q_PROPERTY(double kp READ kp WRITE setKp NOTIFY kpChanged)
    Q_PROPERTY(double ki READ ki WRITE setKi NOTIFY kiChanged)
    Q_PROPERTY(double kd READ kd WRITE setKd NOTIFY kdChanged)

public:
    explicit PIDBlock(QObject *parent = nullptr);

    // ── Q_PROPERTY 访问器 ────────────────────────────────────
    double setpoint() const;
    void setSetpoint(double v);
    double kp() const;
    void setKp(double v);
    double ki() const;
    void setKi(double v);
    double kd() const;
    void setKd(double v);

    // ── 算法 ──────────────────────────────────────────────────
    void executeAlgorithm(const QString &name) override;

    // ── 算法状态访问（测试用） ──────────────────────────────
    double integralAccum() const { return m_integralAccum; }
    double prevError() const { return m_prevError; }

    // ── 序列化 ────────────────────────────────────────────────
    QJsonObject toJson() const override;
    void fromJson(const QJsonObject &json) override;

    /// @brief JSON 中标识此具体块类型的字段值
    static constexpr const char *BLOCK_TYPE = "PIDBlock";

signals:
    void setpointChanged();
    void kpChanged();
    void kiChanged();
    void kdChanged();

private:
    double m_integralAccum = 0.0;      ///< 积分累积值
    double m_prevError = 0.0;          ///< 上一周期误差（用于微分项）
    bool m_firstCycle = true;          ///< 首个 CYCLE 标记（微分项初始化）
};

#endif // HUAYAN_IEC61499_BLOCKS_PIDBLOCK_H

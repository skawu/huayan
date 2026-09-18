#ifndef HUAYAN_IEC61499_BLOCKS_AIBLOCK_H
#define HUAYAN_IEC61499_BLOCKS_AIBLOCK_H

#include "huayan_iec61499_model_export.h"

#include "../FunctionBlock.h"

/// @brief 模拟量输入功能块（AIBlock）
///
/// IEC 61499 BasicFunctionBlock，实现模拟量采集通道。
/// 支持可配置量程缩放（SCALING_MIN/SCALING_MAX）和一阶低通滤波（FILTER_TC）。
///
/// 端口定义：
/// - 事件输入: UPDATE
/// - 事件输出: UPDATED, ERROR
/// - 数据输入: SCALING_MIN(REAL), SCALING_MAX(REAL), FILTER_TC(REAL)
/// - 数据输出: VALUE(REAL), RAW_VALUE(REAL), QUALITY(BOOL)
///
/// executeAlgorithm "UPDATE":
///   将数据输入端口 RAW_VALUE（通过 customProperties 传入或直接修改 dataInputs）
///   进行量程缩放和可选低通滤波后输出到 VALUE 端口。
class HUAYAN_IEC61499_MODEL_EXPORT AIBlock : public BasicFunctionBlock
{
    Q_OBJECT
    Q_PROPERTY(double scalingMin READ scalingMin WRITE setScalingMin NOTIFY scalingMinChanged)
    Q_PROPERTY(double scalingMax READ scalingMax WRITE setScalingMax NOTIFY scalingMaxChanged)
    Q_PROPERTY(double filterTc READ filterTc WRITE setFilterTc NOTIFY filterTcChanged)

public:
    explicit AIBlock(QObject *parent = nullptr);

    // ── Q_PROPERTY 访问器 ────────────────────────────────────
    double scalingMin() const;
    void setScalingMin(double v);
    double scalingMax() const;
    void setScalingMax(double v);
    double filterTc() const;
    void setFilterTc(double v);

    // ── 算法 ──────────────────────────────────────────────────
    void executeAlgorithm(const QString &name) override;

    // ── 序列化 ────────────────────────────────────────────────
    QJsonObject toJson() const override;
    void fromJson(const QJsonObject &json) override;

    /// @brief JSON 中标识此具体块类型的字段值
    static constexpr const char *BLOCK_TYPE = "AIBlock";

signals:
    void scalingMinChanged();
    void scalingMaxChanged();
    void filterTcChanged();

private:
    double m_prevFilteredValue = 0.0; ///< 上一周期滤波输出（一阶滤波状态）
};

#endif // HUAYAN_IEC61499_BLOCKS_AIBLOCK_H

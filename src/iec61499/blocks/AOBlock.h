#ifndef HUAYAN_IEC61499_BLOCKS_AOBLOCK_H
#define HUAYAN_IEC61499_BLOCKS_AOBLOCK_H

#include "huayan_iec61499_model_export.h"

#include "../FunctionBlock.h"

/// @brief 模拟量输出功能块（AOBlock）
///
/// IEC 61499 BasicFunctionBlock，实现模拟量输出通道。
/// 支持量程限幅（RANGE_MIN/RANGE_MAX）和输出类型标识（OUTPUT_TYPE）。
///
/// 端口定义：
/// - 事件输入: WRITE
/// - 事件输出: WRITTEN, ERROR
/// - 数据输入: VALUE(REAL), RANGE_MIN(REAL), RANGE_MAX(REAL), OUTPUT_TYPE(STRING)
/// - 数据输出: CURRENT_OUTPUT(REAL), QUALITY(BOOL)
///
/// executeAlgorithm "WRITE":
///   将 VALUE 限幅到 [RANGE_MIN, RANGE_MAX] 后输出到 CURRENT_OUTPUT。
class HUAYAN_IEC61499_MODEL_EXPORT AOBlock : public BasicFunctionBlock
{
    Q_OBJECT
    Q_PROPERTY(double rangeMin READ rangeMin WRITE setRangeMin NOTIFY rangeMinChanged)
    Q_PROPERTY(double rangeMax READ rangeMax WRITE setRangeMax NOTIFY rangeMaxChanged)
    Q_PROPERTY(QString outputType READ outputType WRITE setOutputType NOTIFY outputTypeChanged)

public:
    explicit AOBlock(QObject *parent = nullptr);

    // ── Q_PROPERTY 访问器 ────────────────────────────────────
    double rangeMin() const;
    void setRangeMin(double v);
    double rangeMax() const;
    void setRangeMax(double v);
    QString outputType() const;
    void setOutputType(const QString &v);

    // ── 算法 ──────────────────────────────────────────────────
    void executeAlgorithm(const QString &name) override;

    // ── 序列化 ────────────────────────────────────────────────
    QJsonObject toJson() const override;
    void fromJson(const QJsonObject &json) override;

    /// @brief JSON 中标识此具体块类型的字段值
    static constexpr const char *BLOCK_TYPE = "AOBlock";

signals:
    void rangeMinChanged();
    void rangeMaxChanged();
    void outputTypeChanged();
};

#endif // HUAYAN_IEC61499_BLOCKS_AOBLOCK_H

#ifndef HUAYAN_IEC61499_BLOCKS_DOBLOCK_H
#define HUAYAN_IEC61499_BLOCKS_DOBLOCK_H

#include "huayan_iec61499_model_export.h"

#include "../FunctionBlock.h"

/// @brief 数字量输出功能块（DOBlock）
///
/// IEC 61499 BasicFunctionBlock，实现数字量输出通道。
/// 支持输出反相（INVERT）和初始状态设置（INITIAL_STATE）。
///
/// 端口定义：
/// - 事件输入: WRITE
/// - 事件输出: WRITTEN, ERROR
/// - 数据输入: VALUE(BOOL), INVERT(BOOL), INITIAL_STATE(BOOL)
/// - 数据输出: CURRENT_OUTPUT(BOOL), QUALITY(BOOL)
///
/// executeAlgorithm "WRITE":
///   将 VALUE 按 INVERT 反相后输出到 CURRENT_OUTPUT。
///   首次 WRITE 前 CURRENT_OUTPUT 取 INITIAL_STATE 值（不反相）。
class HUAYAN_IEC61499_MODEL_EXPORT DOBlock : public BasicFunctionBlock
{
    Q_OBJECT
    Q_PROPERTY(bool invert READ invert WRITE setInvert NOTIFY invertChanged)
    Q_PROPERTY(bool initialState READ initialState WRITE setInitialState NOTIFY initialStateChanged)

public:
    explicit DOBlock(QObject *parent = nullptr);

    // ── Q_PROPERTY 访问器 ────────────────────────────────────
    bool invert() const;
    void setInvert(bool v);
    bool initialState() const;
    void setInitialState(bool v);

    // ── 算法 ──────────────────────────────────────────────────
    void executeAlgorithm(const QString &name) override;

    // ── 序列化 ────────────────────────────────────────────────
    QJsonObject toJson() const override;
    void fromJson(const QJsonObject &json) override;

    /// @brief JSON 中标识此具体块类型的字段值
    static constexpr const char *BLOCK_TYPE = "DOBlock";

signals:
    void invertChanged();
    void initialStateOutputChanged();

private:
    bool m_written = false;            ///< 标记是否已执行过 WRITE
};

#endif // HUAYAN_IEC61499_BLOCKS_DOBLOCK_H

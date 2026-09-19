#ifndef HUAYAN_IEC61499_BLOCKS_DIBLOCK_H
#define HUAYAN_IEC61499_BLOCKS_DIBLOCK_H

#include "huayan_iec61499_model_export.h"

#include "../FunctionBlock.h"

/// @brief 数字量输入功能块（DIBlock）
///
/// IEC 61499 BasicFunctionBlock，实现数字量输入通道。
/// 支持消抖（DEBOUNCE_MS）和信号反相（INVERT）。
///
/// 端口定义：
/// - 事件输入: UPDATE
/// - 事件输出: UPDATED, ERROR
/// - 数据输入: DEBOUNCE_MS(INT), INVERT(BOOL)
/// - 数据输出: VALUE(BOOL), RAW_VALUE(BOOL), QUALITY(BOOL)
///
/// executeAlgorithm "UPDATE":
///   读取 RAW_VALUE，应用反相（INVERT=true 时取反），
///   消抖逻辑通过 DEBOUNCE_MS 控制（连续稳定 timeMs 以上才切换输出）。
class HUAYAN_IEC61499_MODEL_EXPORT DIBlock : public BasicFunctionBlock
{
    Q_OBJECT
    Q_PROPERTY(int debounceMs READ debounceMs WRITE setDebounceMs NOTIFY debounceMsChanged)
    Q_PROPERTY(bool invert READ invert WRITE setInvert NOTIFY invertChanged)

public:
    explicit DIBlock(QObject *parent = nullptr);

    // ── Q_PROPERTY 访问器 ────────────────────────────────────
    int debounceMs() const;
    void setDebounceMs(int v);
    bool invert() const;
    void setInvert(bool v);

    // ── 算法 ──────────────────────────────────────────────────
    void executeAlgorithm(const QString &name) override;

    // ── 序列化 ────────────────────────────────────────────────
    QJsonObject toJson() const override;
    void fromJson(const QJsonObject &json) override;

    /// @brief JSON 中标识此具体块类型的字段值
    static constexpr const char *BLOCK_TYPE = "DIBlock";

signals:
    void debounceMsChanged();
    void invertChanged();

private:
    bool m_prevRawValue = false;       ///< 上一次采集的原始值
    int m_stableCountMs = 0;           ///< 当前值连续稳定毫秒数
};

#endif // HUAYAN_IEC61499_BLOCKS_DIBLOCK_H

#ifndef HUAYAN_IEC61499_VALIDATOR_UNCONNECTED_INPUT_CHECK_H
#define HUAYAN_IEC61499_VALIDATOR_UNCONNECTED_INPUT_CHECK_H

#include "validation_result.h"

class FBNetwork;

/// @brief 输入未连接警告检查
///
/// 规则 2:
/// - 检查未连接的数据输入端口
/// - WARNING: 输入端口无连接（允许使用默认值，但建议连接）
///
/// 使用方式:
/// @code
///   ValidationResult r = UnconnectedInputCheck::validate(network);
/// @endcode
namespace UnconnectedInputCheck {
    ValidationResult validate(const FBNetwork &network);
}

#endif // HUAYAN_IEC61499_VALIDATOR_UNCONNECTED_INPUT_CHECK_H

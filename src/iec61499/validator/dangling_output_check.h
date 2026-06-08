#ifndef HUAYAN_IEC61499_VALIDATOR_DANGLING_OUTPUT_CHECK_H
#define HUAYAN_IEC61499_VALIDATOR_DANGLING_OUTPUT_CHECK_H

#include "validation_result.h"

class FBNetwork;

/// @brief 输出悬空检查
///
/// 规则 3:
/// - 检查未连接的数据输出端口和事件输出端口
/// - WARNING: 输出端口无连接（数据/事件不会被使用）
///
/// 使用方式:
/// @code
///   ValidationResult r = DanglingOutputCheck::validate(network);
/// @endcode
namespace DanglingOutputCheck {
    ValidationResult validate(const FBNetwork &network);
}

#endif // HUAYAN_IEC61499_VALIDATOR_DANGLING_OUTPUT_CHECK_H

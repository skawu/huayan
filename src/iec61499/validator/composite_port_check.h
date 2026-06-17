#ifndef HUAYAN_IEC61499_VALIDATOR_COMPOSITE_PORT_CHECK_H
#define HUAYAN_IEC61499_VALIDATOR_COMPOSITE_PORT_CHECK_H

#include "validation_result.h"

class FBNetwork;

/// @brief CompositeFB 端口暴露检查
///
/// 规则 5:
/// - 检查子 FB 的输入/输出端口是否在 CompositeFB 内部有连接
/// - ERROR: CompositeFB 子 FB 的端口未通过内部连接映射
///
/// 使用方式:
/// @code
///   ValidationResult r = CompositePortCheck::validate(network);
/// @endcode
namespace CompositePortCheck {
    ValidationResult validate(const FBNetwork &network);
}

#endif // HUAYAN_IEC61499_VALIDATOR_COMPOSITE_PORT_CHECK_H

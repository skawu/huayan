#ifndef HUAYAN_IEC61499_VALIDATOR_CONNECTION_TYPE_CHECK_H
#define HUAYAN_IEC61499_VALIDATOR_CONNECTION_TYPE_CHECK_H

#include "validation_result.h"

class FBNetwork;

/// @brief 连接类型匹配检查
///
/// 规则 1:
/// - EventConnection 两端必须是事件端口
/// - DataConnection 两端数据端口类型一致
///
/// 使用方式:
/// @code
///   ValidationResult r = ConnectionTypeCheck::validate(network);
/// @endcode
namespace ConnectionTypeCheck {
    ValidationResult validate(const FBNetwork &network);
}

#endif // HUAYAN_IEC61499_VALIDATOR_CONNECTION_TYPE_CHECK_H

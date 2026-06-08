#ifndef HUAYAN_IEC61499_VALIDATOR_NAME_UNIQUENESS_CHECK_H
#define HUAYAN_IEC61499_VALIDATOR_NAME_UNIQUENESS_CHECK_H

#include "validation_result.h"

class FBNetwork;

/// @brief 名称唯一性检查
///
/// 规则 7:
/// - FB 网络中 FB 名称必须唯一
/// - ERROR: 重复名称
///
/// 使用方式:
/// @code
///   ValidationResult r = NameUniquenessCheck::validate(network);
/// @endcode
namespace NameUniquenessCheck {
    ValidationResult validate(const FBNetwork &network);
}

#endif // HUAYAN_IEC61499_VALIDATOR_NAME_UNIQUENESS_CHECK_H

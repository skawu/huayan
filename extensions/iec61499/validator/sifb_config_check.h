#ifndef HUAYAN_IEC61499_VALIDATOR_SIFB_CONFIG_CHECK_H
#define HUAYAN_IEC61499_VALIDATOR_SIFB_CONFIG_CHECK_H

#include "validation_result.h"

class FBNetwork;

/// @brief SIFB 配置检查
///
/// 规则 6:
/// - 检查 SIFB 的 adapterType 是否在 SIFBRegistry 中注册
/// - WARNING: SIFB 适配器类型未注册
///
/// 使用方式:
/// @code
///   ValidationResult r = SIFBConfigCheck::validate(network);
/// @endcode
namespace SIFBConfigCheck {
    ValidationResult validate(const FBNetwork &network);
}

#endif // HUAYAN_IEC61499_VALIDATOR_SIFB_CONFIG_CHECK_H

#ifndef HUAYAN_IEC61499_VALIDATOR_VALIDATOR_H
#define HUAYAN_IEC61499_VALIDATOR_VALIDATOR_H

#include "validation_result.h"

class DeviceModel;
class FBNetwork;

/// @brief FB 网络静态验证器入口
///
/// 对 DeviceModel 或 FBNetwork 运行全部 7 类验证规则。
///
/// 使用方式:
/// @code
///   // 验证整个 DeviceModel
///   ValidationResult r = Validator::validate(deviceModel);
///
///   // 验证单个 FBNetwork
///   FBNetwork *net = resource->fbNetwork();
///   ValidationResult r2 = Validator::validate(*net);
/// @endcode
namespace Validator {
    /// @brief 对整个 DeviceModel 运行全部验证规则
    ValidationResult validate(const DeviceModel &model);

    /// @brief 对单个 FBNetwork 运行全部验证规则
    ValidationResult validate(const FBNetwork &network);
}

#endif // HUAYAN_IEC61499_VALIDATOR_VALIDATOR_H

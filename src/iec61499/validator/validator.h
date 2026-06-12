#ifndef HUAYAN_IEC61499_VALIDATOR_VALIDATOR_H
#define HUAYAN_IEC61499_VALIDATOR_VALIDATOR_H

#include "IModelValidator.h"
#include "DefaultModelValidator.h"

class DeviceModel;
class FBNetwork;

/// @brief FB 网络静态验证器入口（便捷包装）
///
/// 对 DeviceModel 或 FBNetwork 运行全部 7 类验证规则。
/// 内部委托给 DefaultModelValidator 实现。
///
/// 新代码建议直接使用 IModelValidator 接口以支持多态插拔:
/// @code
///   std::unique_ptr<IModelValidator> validator =
///       std::make_unique<DefaultModelValidator>();
///   ValidationResult r = validator->validate(deviceModel);
/// @endcode
///
/// 原有静态函数保持兼容:
/// @code
///   ValidationResult r = Validator::validate(deviceModel);
/// @endcode
namespace Validator {
    /// @brief 对整个 DeviceModel 运行全部验证规则
    ValidationResult validate(const DeviceModel &model);

    /// @brief 对单个 FBNetwork 运行全部验证规则
    ValidationResult validate(const FBNetwork &network);
}

#endif // HUAYAN_IEC61499_VALIDATOR_VALIDATOR_H

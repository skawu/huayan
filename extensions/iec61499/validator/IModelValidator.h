#ifndef HUAYAN_IEC61499_VALIDATOR_IMODELVALIDATOR_H
#define HUAYAN_IEC61499_VALIDATOR_IMODELVALIDATOR_H

#include "validation_result.h"

class DeviceModel;
class FBNetwork;

/// @brief 模型验证器抽象接口
///
/// 定义 FB 网络静态验证的统一契约。
/// 所有具体验证器（DefaultModelValidator 及未来插拔式验证器）
/// 必须实现此接口。
///
/// 使用方式:
/// @code
///   std::unique_ptr<IModelValidator> validator =
///       std::make_unique<DefaultModelValidator>();
///   ValidationResult r = validator->validate(deviceModel);
/// @endcode
class IModelValidator
{
public:
    virtual ~IModelValidator() = default;

    /// @brief 对整个 DeviceModel 运行全部验证规则
    virtual ValidationResult validate(const DeviceModel &model) const = 0;

    /// @brief 对单个 FBNetwork 运行全部验证规则
    virtual ValidationResult validate(const FBNetwork &network) const = 0;
};

#endif // HUAYAN_IEC61499_VALIDATOR_IMODELVALIDATOR_H

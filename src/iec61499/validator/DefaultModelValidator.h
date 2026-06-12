#ifndef HUAYAN_IEC61499_VALIDATOR_DEFAULTMODELVALIDATOR_H
#define HUAYAN_IEC61499_VALIDATOR_DEFAULTMODELVALIDATOR_H

#include "IModelValidator.h"

/// @brief 默认模型验证器
///
/// 继承自 IModelValidator，封装原有的 7 类验证规则：
///   - 连接类型匹配
///   - 输入未连接警告
///   - 输出悬空检查
///   - 循环依赖检测
///   - CompositeFB 端口暴露检查
///   - SIFB 配置检查
///   - 名称唯一性检查
///
/// 行为与原有 Validator::validate() 静态函数完全一致。
class DefaultModelValidator : public IModelValidator
{
public:
    ValidationResult validate(const DeviceModel &model) const override;
    ValidationResult validate(const FBNetwork &network) const override;
};

#endif // HUAYAN_IEC61499_VALIDATOR_DEFAULTMODELVALIDATOR_H

#include "DefaultModelValidator.h"

#include "../DeviceModel.h"
#include "../FunctionBlock.h"

#include "connection_type_check.h"
#include "unconnected_input_check.h"
#include "dangling_output_check.h"
#include "cycle_detection.h"
#include "composite_port_check.h"
#include "sifb_config_check.h"
#include "name_uniqueness_check.h"

ValidationResult DefaultModelValidator::validate(const DeviceModel &model) const
{
    ValidationResult result;

    for (const auto *resource : model.resources) {
        if (!resource) continue;
        // fbNetwork() 是惰性创建方法不能为 const，此处只读访问故安全 cast
        FBNetwork *net = const_cast<Resource *>(resource)->fbNetwork();
        if (net)
            result.merge(validate(*net));
    }

    return result;
}

ValidationResult DefaultModelValidator::validate(const FBNetwork &network) const
{
    ValidationResult result;

    // 规则 1: 连接类型匹配
    result.merge(ConnectionTypeCheck::validate(network));

    // 规则 2: 输入未连接警告
    result.merge(UnconnectedInputCheck::validate(network));

    // 规则 3: 输出悬空检查
    result.merge(DanglingOutputCheck::validate(network));

    // 规则 4: 循环依赖检测
    result.merge(CycleDetection::validate(network));

    // 规则 5: CompositeFB 端口暴露检查
    result.merge(CompositePortCheck::validate(network));

    // 规则 6: SIFB 配置检查
    result.merge(SIFBConfigCheck::validate(network));

    // 规则 7: 名称唯一性检查
    result.merge(NameUniquenessCheck::validate(network));

    return result;
}

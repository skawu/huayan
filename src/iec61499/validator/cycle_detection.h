#ifndef HUAYAN_IEC61499_VALIDATOR_CYCLE_DETECTION_H
#define HUAYAN_IEC61499_VALIDATOR_CYCLE_DETECTION_H

#include "validation_result.h"

class FBNetwork;

/// @brief 循环依赖检测
///
/// 规则 4:
/// - FB 间 EventConnection 形成有向环时告警
/// - 使用 DFS 拓扑排序检测有向环
/// - WARNING: 检测到事件循环依赖（可能导致无限循环）
///
/// 使用方式:
/// @code
///   ValidationResult r = CycleDetection::validate(network);
/// @endcode
namespace CycleDetection {
    ValidationResult validate(const FBNetwork &network);
}

#endif // HUAYAN_IEC61499_VALIDATOR_CYCLE_DETECTION_H

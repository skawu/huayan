#pragma once

// #2665 Phase D 最小 seam 声明（minimum repository seam）。
//
// 仅供 tests/unit/test_ProjectRepositoryCompat.cpp 使用：把 canonical opaque
// content 的兼容推导路径暴露给「有界回归」测试，使非前进（non-progress）
// 实现能被有界无人值守执行机械捕获。
//
// 不参与产品语义：不改变 schema / product / ReferenceSpec / packageId /
// Runtime / .hy 的任何行为，仅为测试转发。

#include <huayan/domain/engineering/EngineeringContent.h>
#include <huayan/domain/engineering/ProjectModel.h>

::huayan::domain::engineering::ProjectModel
huayan_compat_probe_decode_canonical_slots_bounded(
    const ::huayan::domain::engineering::EngineeringContent& content);

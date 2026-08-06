#pragma once

// 薄转发：唯一正式 SHA-256 实现在 src/infrastructure/assets/Sha256.h。
//
// 历史（AT-03 唯一化）：#1166 的 SHA-256 实现已提炼为生产唯一模块。
// 本文件不再保留任何摘要逻辑，只将旧测试命名空间 huayan::tests::assets
// 转发到正式实现。

#include <huayan/infrastructure/assets/Sha256.h>

namespace huayan::tests::assets {
using ::huayan::infrastructure::assets::Sha256;
}  // namespace huayan::tests::assets

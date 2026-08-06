#pragma once

// 薄转发：唯一正式 JSON 实现在 src/infrastructure/assets/JsonReader.h。
//
// 历史（AT-03 唯一化）：#1166 的严格 JSON 实现已提炼为生产唯一模块。
// 本文件不再保留任何解析逻辑，只将旧测试命名空间 huayan::tests::assets
// 转发到正式实现，保证既有测试代码无需改动命名空间即可消费唯一实现。

#include <huayan/infrastructure/assets/JsonReader.h>

// 将旧测试命名空间映射到正式实现（huayan::tests::assets → json 命名空间）。
namespace huayan::tests::assets {
using ::huayan::infrastructure::assets::json::JsonArray;
using ::huayan::infrastructure::assets::json::JsonError;
using ::huayan::infrastructure::assets::json::JsonObject;
using ::huayan::infrastructure::assets::json::JsonValue;
using ::huayan::infrastructure::assets::json::parseJson;
using ::huayan::infrastructure::assets::json::stringify;
}  // namespace huayan::tests::assets

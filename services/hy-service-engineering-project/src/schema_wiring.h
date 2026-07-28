#pragma once

#include <string>
#include <utility>
#include <vector>

namespace huayan::service::engineeringproject {

// 本服务归属的 schema 接线用例：<schema 相对路径, 合法参考文档>。
// 真实业务数据校验作为后续对齐序列化格式的跟进项，此处用合法参考文档
// 验证 schema 可被 rapidjson 加载并端到端校验通过。
std::vector<std::pair<std::string, std::string>> schemaWiringCases();

// 启动期 schema 接线自检：加载并校验各归属 schema 的合法参考文档，
// 证明 schema 已通过 rapidjson 接入且端到端可用。非致命：仅打印结果，
// 不影响服务继续启动。HUAYAN_SCHEMA_DIR 未设置时自动跳过。
void runSchemaWiringSelfCheck();

}  // namespace huayan::service::engineeringproject

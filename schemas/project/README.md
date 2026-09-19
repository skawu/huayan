# Project 工程契约

用途：定义工程文档、工程元数据、部署配置和工程生命周期消息的版本化契约。

边界：工程服务与应用通过本契约交换数据；业务规则归属 `src/domain/project`，用例映射归属 `src/application/project`。

版本策略：兼容性新增保持当前主版本；重命名、删除或语义变化必须升级主版本并提供明确迁移路径。

## 文件

- `project.schema.json`：工程文档最小交换契约。
- `examples/basic-project.json`：最小工程示例。

## 架构链路

```text
schemas/project
  -> src/domain/project
  -> src/application/project
  -> src/runtime/project
  -> services/hy-service-engineering-project
```

本契约只描述工程文档和交换边界，不承载运行时行为。

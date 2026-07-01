# Huayan 接口与契约文档

> Status: review-draft

## 1. 文档定位

接口与契约文档定义服务之间、应用与服务之间的字段级通信契约。

服务设计文档回答“有哪些方法和数据对象”，接口与契约文档回答“字段是什么、错误怎么返回、事件如何发布、版本如何演进”。

## 2. 统一原则

1. API 必须定义请求、响应、错误返回和权限点。
2. 事件必须包含事件 ID、事件类型、版本、来源、时间戳和关联 ID。
3. 配置必须有 Schema、默认值、是否必填和热更新策略。
4. 契约必须有版本。
5. 不兼容变更必须显式提升主版本。

## 3. 目录结构

```text
docs/huayan/接口与契约/
├── README.md
├── engineering/
│   └── project/
│       ├── openapi.yaml
│       └── project-events.yaml
└── config/
    └── engineering/
        └── project-config-schema.yaml
```

## 4. 已归档契约

| 契约 | 路径 | 说明 |
|---|---|---|
| 工程模型服务 API | `engineering/project/openapi.yaml` | `hy-service-engineering-project` API 初版契约 |
| 工程模型服务事件 | `engineering/project/project-events.yaml` | 工程事件初版契约 |
| 工程模型服务配置 | `config/engineering/project-config-schema.yaml` | 工程模型服务配置 Schema |

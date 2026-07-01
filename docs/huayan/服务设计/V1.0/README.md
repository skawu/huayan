# Huayan 后台微服务设计说明书 V1.0

> 文档编码：HY-SD-INDEX-001
> 文档名称：Huayan 后台微服务设计说明书索引
> 版本号：V1.0
> 修订内容：初次编写
> 状态：正式发布
> 适用范围：Huayan 后台微服务设计
> 更新日期：2026-07-01

## 1. 文档定位

本目录为 Huayan 后台微服务设计说明书正式版目录。V1.0 以 `hy-service-engineering-project` 服务设计说明书为样例，对全部后台微服务进行统一口径整改。

## 2. 正式版要求

1. 所有服务设计均采用正式发布口吻；
2. 所有服务设计均定义文档编码、版本号和修订内容；
3. 所有服务设计均明确职责、边界、交互接口、数据对象、权限、审计、诊断、部署和测试要求；
4. 所有服务设计均遵守既有微服务架构，不把应用进程、基础设施、SDK、工具程序写成后台微服务；
5. 所有未进入 V1.0 的能力均写入“V1.0 不支持范围”，不作为待补充事项保留。

## 3. 文档清单

| 文档编码 | 文档 | 覆盖范围 |
|---|---|---|
| HY-SD-ENG-001 | `HY-SD-ENG-001-工程域服务设计说明书.md` | engineering 域 4 个服务 |
| HY-SD-RT-001 | `HY-SD-RT-001-运行域服务设计说明书.md` | runtime 域 7 个服务 |
| HY-SD-AD-001 | `HY-SD-AD-001-接入域服务设计说明书.md` | adapter 域 7 个服务 |
| HY-SD-SUP-001 | `HY-SD-SUP-001-支撑域服务设计说明书.md` | storage、security、diagnostics、governance、intelligence 域 9 个服务 |

## 4. 服务设计子文档编码

每个服务在对应域文档中均具有独立服务设计编码，编码规则为：

```text
HY-SD-{DOMAIN}-{SERVICE}-{序号}
```

示例：`hy-service-engineering-project` 的服务设计编码为 `HY-SD-ENG-PROJECT-001`。

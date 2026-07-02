---
Status: canonical
Language: CN
Maintainer: Huayan Project Team
Last updated: 2026-07-02
---

# Huayan 微服务开发输入

本目录归档 Huayan 后台微服务进入代码开发前需要使用的正式开发输入。

## 文档清单

| 文档编码 | 文档 | 覆盖范围 |
|---|---|---|
| HY-MSDI-001 | `HY-MSDI-001-Huayan微服务开发输入规范.md` | 所有后台微服务通用开发输入要求。 |
| HY-MSDI-ENG-ASSET-001 | `HY-MSDI-ENG-ASSET-001-工程资产服务开发输入规格.md` | `hy-service-engineering-asset`。 |
| HY-MSDI-ENG-PACKAGE-001 | `HY-MSDI-ENG-PACKAGE-001-发布包服务开发输入规格.md` | `hy-service-engineering-package`。 |
| HY-MSDI-ENG-DEPLOYMENT-001 | `HY-MSDI-ENG-DEPLOYMENT-001-部署服务开发输入规格.md` | `hy-service-engineering-deployment`。 |
| HY-MSDI-RT-001 | `HY-MSDI-RT-001-运行域微服务开发输入规格.md` | runtime 域 7 个后台微服务。 |
| HY-MSDI-AD-001 | `HY-MSDI-AD-001-接入域微服务开发输入规格.md` | adapter 域 7 个后台微服务。 |
| HY-MSDI-SUP-001 | `HY-MSDI-SUP-001-支撑域微服务开发输入规格.md` | storage、security、diagnostics、governance、intelligence 域 9 个后台微服务。 |

## 使用约束

1. 微服务进入代码开发前，必须先读取该服务对应的开发输入规格；
2. 开发输入规格是正式设计输入，不是过程记录；
3. 不得将开发过程、任务拆解、整改记录或执行日志写入本目录；
4. 服务实现不得突破开发输入规格中的服务边界和数据归属。

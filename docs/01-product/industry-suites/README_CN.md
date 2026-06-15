# Huayan 行业套件目录

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-06-15
> Pair: N/A
> Issue: #679、#699

本目录承载 Huayan 行业套件、场景包、设备包、接入包、演示包和交付包规格。

行业套件基于统一 ProjectDocument、PageModel、ComponentModel、TagModel、DataSourceModel、BindingModel、ActionModel、AlarmModel、TrendModel 构建，不形成孤立产品线。

## 1. 目录入口

| 文档 | 用途 |
|---|---|
| `architecture-mapping_CN.md` | 套件资产与 Huayan 技术架构映射。 |
| `_template/scenario-pack.md` | 场景包模板。 |
| `_template/device-pack.md` | 设备包模板。 |
| `_template/integration-pack.md` | 接入包模板。 |
| `_template/demo-package.md` | 演示包模板。 |
| `_template/validation-checklist.md` | 交付验证清单模板。 |
| `coal-mining/suite.md` | 煤矿行业套件规格。 |

## 2. 套件层级

| 层级 | 定义 |
|---|---|
| Industry Suite | 行业对象模型、页面体系、点位规范和交付模板。 |
| Scenario Pack | 面向具体现场场景的页面、标签、报警、趋势和动作组合。 |
| Device Pack | 面向设备类型的组件、点位、状态、报警和动作模板。 |
| Integration Pack | 面向协议、系统或数据源的接入模板。 |
| Demo Package | 面向演示、验收和培训的样板工程与样板数据。 |

## 3. 套件建设顺序

煤矿行业套件作为首个评审样板。该套件通过评审后，再将结构推广到水务、电力、化工、离散制造和其它行业套件。

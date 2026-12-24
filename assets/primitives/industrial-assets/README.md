---
Status: Draft
Language: zh-CN
Maintainer: Huayan Project
Last updated: 2026-06-24
---

# Huayan industrial assets

该目录存放可被 Designer / Runtime 消费的内置工业资产样例。

- `templates/`：工程模板或页面模板。
- `kits/`：业务套件，声明组件、变量模板、告警规则和趋势配置。
- `components/`：工业组件定义，声明设计态入口、运行态入口、属性、绑定点和动作。

资产契约以 `schemas/assets/*.schema.json` 为准。核心模型和校验逻辑位于 `src/domain/.../assets` 与 `src/application/.../assets`。
静态资产浏览缩略图位于相邻的 `../industrial-thumbnails/`，与需完整登记的工业定义包分离。

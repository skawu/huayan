# Huayan 项目规则

本规则细化根 `AGENTS.md` 的项目身份、架构分层与产品事实读取边界。项目所有 AI 资产规则以 `AGENTS.md` + `.agents/registry.json` + `.agents/rules/` 为事实源。

## 项目定义

Huayan 是**模型驱动工业应用平台**。产品定位、用户、场景、能力与边界以当前已生效产品定义为准。

## 架构目录边界

- 新 Qt 应用入口进入 `apps/*`；Qt 类型只停留在应用/UI 层或明确命名的 Qt adapter。
- `src/foundation`、`src/domain`、`src/application` 不得依赖 Qt。
- 服务入口进入 `services/hy-*`，只负责启动、配置、API 暴露和生命周期装配。
- 可复用业务逻辑进入 `src/domain`、`src/application`、`src/runtime`、`src/gateways`、`src/storage` 等明确层级。
- 跨模块、跨服务契约进入 `schemas/*`；服务不得直接访问其他服务私有存储。
- 后台业务与领域运行时以标准 C++20 为主线，不得降格为 QML 胶水或临时脚本。

## 产品事实读取边界

涉及产品、架构、子系统或跨域设计时，按最小但完整的上位链读取：

```text
产品定义与边界
→ 正式需求
→ 统一模型体系（涉及模型、工程、数据、页面、行为、发布、Runtime 或资产时）
→ 对应系统架构、ADR 与体验设计
→ 软件设计、开发指南和测试验收
→ 代码、Schema、CMake、部署清单与测试证据
```

不得在未建立上位产品和需求上下文时，仅根据局部架构、代码、memory 或历史讨论改变产品语义。

## 局部任务边界

局部任务可以从当前 Atomic Task、相关代码和测试开始。只要涉及以下任一事项，就必须回到完整上位链：产品定位/用户流程/角色职责；模型、工程、资产、发布或运行事实；Designer、Runtime 或服务边界；ProjectDocument、跨模块或跨进程契约；数据、Action、Command、告警、授权或安全语义；对现有文档、Schema、代码或 memory 摘要存在不同解释。

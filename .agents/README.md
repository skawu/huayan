# Huayan `.agents/` — 项目画像（Thin Project Profile）

本目录**只承载 Huayan 项目级治理资产**。通用 ADS 治理体系已迁移至 `skawu/HyAgent` 并由其拥有，本目录不再包含、也不再维护通用实现。

## 目录

```text
AGENTS.md（仓库根）          项目入口：身份 + 红线 + 事实指针 + 通道回退
.agents/project-profile.json 项目事实的机器可读唯一入口（产品/构建/运行/约束/保留资产/构建图依赖）
.agents/registry.json        项目级注册表：rules（2）· skills（6）· memory_layers（1）
.agents/rules/               项目规则：huayan-project-rules.md · qt-cmake-qml-rules.md
.agents/skills/              项目技能：huayan-ui-ux · industry-suite · qt-cmake-qml-debug ·
                             ui-ux-pro-max · screen-recording · screenshot-capture
.agents/memory/              Huayan 项目共享记忆（架构/环境/已知缺陷/工具陷阱/用户偏好）
tools/project-gates/         项目闸门（CTest/CI 调用；构建链不得执行）
```

## 归属边界

- **留在 Huayan**：产品定位与项目事实；Qt / CMake / build / runtime 约束；Huayan 仓库、分支、发布规则；服务 Huayan 开发的项目级 skill / knowledge；仍被构建图或 CI 真实依赖的项目闸门。
- **不再由 Huayan 维护**：Role / Authority 通用框架；Execution Contract / Result-Evidence；Atomic Task / Owner Gate / Work Closure 通用机制；lifecycle / claim / acceptance 通用机制；executor / bootstrap / broker 通用机制；通用 checker / conformance；通用 adapters / rules / templates / examples。

原则：`HyAgent owns generic ADS; Huayan consumes it as a project.`

迁移授权：`skawu/HyAgent#116` · 退役授权：`skawu/huayan#2960`。

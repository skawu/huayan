# Huayan 跨 Agent 共享记忆

> 状态：规范  
> 语言：中文主体  
> 维护人：Project Owner  
> 最后更新：2026-08-04

`.agents/memory/` 是 Huayan **跨 Agent 共享、纳入版本治理**的受控长期上下文层。它相对任意 Coding Agent 的私有瞬态记忆提供稳定共享副本，但不是产品、架构、实现或动态任务的独立权威事实源。

本目录中的内容必须能够追溯到 Project Owner 裁决、已生效正式文档、机器事实或已完成 GitHub Issue/PR。发生冲突时，按根 `AGENTS.md` 的 Authority 与事实源优先级处理，并修正本目录；不得用 memory 反向覆盖上位事实。

## 设计目标

1. **跨 Agent 共享**：使用 Git 跟踪的 Markdown 保存经过治理的稳定摘要，避免依赖某个 Agent 的私有记忆。
2. **防无限制扩展**：会话日志和一次性验证不进入本目录；持久摘要必须去重、压缩并可追溯。
3. **防二义性**：每条 memory 摘要在本目录内只有一个归属文件；`MEMORY.md` 只作指针和最热摘要。
4. **不建立第二事实源**：产品、需求、模型、架构、字段、实现、任务和验证仍由各自正式所有者承担。

## 权威边界

memory 的优先级只适用于：

```text
受控共享 memory
> 任意 Agent 的私有瞬态记忆
```

memory 明确低于：

```text
当前 Project Owner 裁决
> AGENTS.md
> 已生效产品 / 需求 / 模型 / 架构 / 体验 / 工程文档
> Schema / 代码 / CMake / 部署 / 测试等机器事实
> 当前 GitHub Issue / Pull Request 的动态任务事实
> .agents/memory 派生摘要
```

`index.md` 的 Single Source of Truth 只表示**memory 层内部去重**，不表示 topics 文件取代项目正式事实所有者。

## 目录职责

```text
.agents/memory/
├── README.md       本规范
├── MEMORY.md       精炼摘要（≤150 行，只保留指针和最热事实）
├── index.md        memory 内部主题索引和唯一归属登记
├── topics/         按主题拆分的稳定派生摘要
│   ├── user-preferences.md
│   ├── env-build.md
│   ├── architecture.md
│   ├── known-defects.md
│   └── tooling-traps.md
└── archive/        已整合的历史输入；只在批准任务明确要求时使用
```

## 允许写入

只有满足以下条件的稳定摘要可以进入 `topics/*.md`：

- 已有明确上位来源；
- 预计跨多个任务和多个 Agent 仍然有效；
- 不属于当前状态、任务进度或一次性验证；
- 不复制正式文档、Schema、代码或测试正文；
- 能在 `index.md` 中登记唯一 memory 归属和来源指针。

典型允许内容：

- 已确认且长期稳定的协作偏好；
- 当前正式构建入口的简短导航和来源指针；
- 已经由 Issue/PR 确认的既存缺陷摘要；
- 可复用工具陷阱及其正式来源；
- 架构事实的导航摘要，而不是第二份架构规范。

## 禁止写入

- 当前分支、进行中任务、待合并 PR、临时计划或最新 CI 状态；
- 单次构建/测试输出和会话探索日志；
- 未经 Owner 或正式事实源确认的推断；
- 产品、需求、模型、架构、接口或 Schema 的第二份规范正文；
- 凭据、客户数据、现场拓扑和敏感路径；
- 仅存在于某个 Agent 私有记忆、无法追溯来源的陈述。

上述动态内容以 GitHub Issue/PR、机器事实或私有瞬态记忆管理。

## 写入与整合流程

只有当前 Atomic Task 明确允许修改 memory 时才可执行：

1. 读取根 `AGENTS.md`、Registry 的 `governance.agent-assets` route 和当前 Issue/PR；
2. 从私有瞬态记忆或已完成任务中筛选候选摘要；
3. 对每条候选找到 Project Owner 裁决、正式文档、机器事实或已完成 Issue/PR 来源；
4. 检查 `index.md`，在 memory 层内合并去重；
5. 写入唯一 `topics/*.md`，只保留摘要和来源指针；
6. 刷新 `MEMORY.md`，确保 ≤150 行；
7. 运行 Agent 治理检查并通过独立分支和 PR 交付。

用户显式指示“整合记忆”可以触发该流程，但不能绕过 Atomic Task、Owner Gate、敏感信息和 GitHub 回写规则。

## 防膨胀约束

- `MEMORY.md` 硬上限 150 行；超限必须下沉或删除重复摘要。
- `topics/*.md` 建议 ≤200 行；超限按子主题拆分。
- 每日日志和原始会话记录不得直接堆积进本目录。
- archive 不是第二活动事实根，不进入默认阅读链。

## 防二义性约束

- 每条摘要在 memory 层内只登记一个归属文件。
- `MEMORY.md` 不复制 topics 的完整正文。
- 修改摘要时同步更新来源指针和 `index.md`。
- 与上位事实冲突时，先停止使用该摘要，再由独立治理任务修正；不得根据更新时间自行裁决。

## 与私有 Agent 记忆的关系

- 私有瞬态记忆不版本化、不在仓库，不得作为项目正式事实源。
- 本目录不依赖任何具体私有目录结构，也不允许把某个 Agent 的工具配置写成通用规则。
- 本目录可以取代私有记忆中的同一稳定摘要，但不能取代正式文档、机器事实和 GitHub 动态事实。

## 版本治理

- 本目录纳入 Git 跟踪，变更必须关联 Atomic Task、独立分支和 PR；不得直推 `main`。
- 新增、删除或重命名主题文件时同步更新 `index.md`、`MEMORY.md`、`.agents/README.md` 和 Registry（如生命周期发生变化）。
- 普通业务 PR 不得顺手整合或清理 memory。

# Tool Adapter Operation Playbook

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
<<<<<<< HEAD
> Issue: #634, #636
=======
> Issue: #634
>>>>>>> origin/docs/tool-adapter-playbook-codegraph

本文把 `tool-adapter-registry.md` 落到实际执行入口。它回答 Agent 在 Huayan 任务中何时使用 OpenSpec、OpenCode、Oh-My-OpenAgent，以及何时只允许人工或普通 PR 流程。

本文不启用任何工具，不安装任何 MCP 服务，不修改任何运行配置。

---

## 1. 总原则

1. 先看 GitHub Issue，再选择适配器。
2. 先判断任务类型，再判断 token-budget，再判断风险 Gate。
3. 工具输出必须回写 GitHub Issue / PR，或通过 PR 写入 canonical / canonical-draft 文档。
4. 工具不能扩大 Issue 范围。
5. 工具不能替代 Owner Gate、源码事实、测试证据或人工最终验收。
<<<<<<< HEAD
6. 标准 C++ 后台业务 / 领域运行时是一等主线，工具选择必须服务该主线，而不是把业务逻辑推向 UI 胶水层或脚本化临时实现。
=======
>>>>>>> origin/docs/tool-adapter-playbook-codegraph

---

## 2. 任务类型到适配器选择

| 任务类型 | 首选适配器 | 可选适配器 | 禁止或限制 |
|---|---|---|---|
| 小型文档修正 | 普通 PR | OpenCode | 不需要 OpenSpec |
| 中大型规范变更 | OpenSpec / Markdown Spec | Oh-My-OpenAgent Prometheus | 不得绕过 Issue |
<<<<<<< HEAD
| 标准 C++ 后台业务开发 | OpenCode / Codex / 人工 patch | CodeGraph 候选影响分析 | 业务逻辑不得下沉为 QML 胶水层 |
| 代码修复 | OpenCode / Codex / 人工 patch | Oh-My-OpenAgent 受控执行 | 不得直接推 main |
| 架构影响变更 | Markdown Spec / OpenSpec | CodeGraph 候选评估 | 必须 Owner Gate |
| C++ / CMake 影响分析 | 人工检索 + 本地构建 | CodeGraph 候选适配器 | 未授权不得启用 MCP |
| QML / UI 变更 | 人工阅读 + QML smoke | OpenCode | 不假设 CodeGraph 能理解 QML 语义；不得把后台业务写成 UI 层临时逻辑 |
=======
| 代码修复 | OpenCode / Codex / 人工 patch | Oh-My-OpenAgent 受控执行 | 不得直接推 main |
| 架构影响变更 | Markdown Spec / OpenSpec | CodeGraph 候选评估 | 必须 Owner Gate |
| C++ / CMake 影响分析 | 人工检索 + 本地构建 | CodeGraph 候选适配器 | 未授权不得启用 MCP |
| QML / UI 变更 | 人工阅读 + QML smoke | OpenCode | 不假设 CodeGraph 能理解 QML 语义 |
>>>>>>> origin/docs/tool-adapter-playbook-codegraph
| PR 自审 | Checklist / Oh-My-OpenAgent Review | 人工 Review | 不得自动合并 |
| 安全 / 许可证 / 发布 | 人工审查 | AI 辅助摘要 | 必须 Owner Gate |

---

## 3. OpenSpec 使用口径

OpenSpec 适合：

- 新功能闭环。
- 多模块变更。
- 架构影响明确的调整。
<<<<<<< HEAD
- 标准 C++ 后台业务、领域模型或运行时核心变更前的规格化。
=======
>>>>>>> origin/docs/tool-adapter-playbook-codegraph
- 需要 Spec / Design / Tasks 分离的工作。

不适合：

- 小错别字。
- 单文件说明修正。
- 纯记录回写。
- 已有 Issue 范围足够明确的小补丁。

执行路径：

```text
GitHub Issue
  -> 判断是否需要 Spec
  -> OpenSpec change 或 Markdown Spec
  -> Plan
  -> Branch / PR
  -> Validation
  -> Review
  -> Issue / PR Record
```

约束：

1. OpenSpec 不替代 GitHub Issue。
2. OpenSpec tasks 不替代 Atomic Task Gate。
3. OpenSpec apply 不得直接推 main。
4. OpenSpec 输出必须被 Issue / PR 指向。

---

## 4. OpenCode 使用口径

OpenCode 适合：

- 已有明确 Issue 的代码或文档执行。
<<<<<<< HEAD
- 标准 C++ 后台业务、领域模型、Runtime 核心、协议链路或数据链路的受控实现。
=======
>>>>>>> origin/docs/tool-adapter-playbook-codegraph
- 可通过分支 + PR 交付的任务。
- 本地命令、编译、测试、搜索、补丁执行。

不适合：

- 未拆分的大范围战略任务。
- 需要 Owner 裁决但尚未裁决的架构方向。
- 默认开启外部服务、MCP、hooks、自动修复循环。

执行路径：

```text
GitHub Issue
  -> Atomic Task Gate
  -> OpenCode / agent execution
  -> Branch
  -> PR
  -> Validation evidence
  -> Review
```

约束：

1. 不直接推 main。
2. 不把 `.opencode/` 当成规范源。
3. 不绕过 GitHub Issue / PR。
4. 输出和验证证据写入 PR。
<<<<<<< HEAD
5. 后台业务逻辑应优先进入标准 C++ 可测试模块，不应为了快速交互而写成 QML 层临时逻辑。
=======
>>>>>>> origin/docs/tool-adapter-playbook-codegraph

---

## 5. Oh-My-OpenAgent 使用口径

Oh-My-OpenAgent 适合：

- 长任务拆分。
- 多角色协作规划。
- 文档治理。
- PR 自审。
<<<<<<< HEAD
- 安全、架构、标准 C++ 后台业务、Qt/QML 专项 review。
=======
- 安全、架构、Qt/QML 专项 review。
>>>>>>> origin/docs/tool-adapter-playbook-codegraph

默认限制：

1. `.omo/plans/` 是过程输出，不是规范源。
2. Prometheus 计划必须回写 Issue / PR 才能成为可执行记录。
3. Oracle / reviewer 结论必须进入 PR review 或评论记录。
4. Team Mode、Ultrawork、受控 Hephaestus、高自治执行必须触发 Owner Gate。
5. 不得自动合并 PR。
6. 不得自动关闭 Issue。

执行路径：

```text
GitHub Issue
  -> Prometheus Plan
  -> Owner Gate 判断
  -> controlled execution
  -> PR
  -> Oracle / reviewer
  -> GitHub Record
```

---

## 6. CodeGraph 候选适配判断

### 6.1 适配结论

CodeGraph 适合进入 Huayan 的候选适配器池，但不适合默认启用。

建议定位：

```text
Code Intelligence / Impact Analysis Candidate Adapter
```

<<<<<<< HEAD
它可作为标准 C++ 后台业务、领域运行时、CMake 工程组织、跨文件引用、影响面分析的候选工具；但不能替代源码阅读、编译、测试、Issue / PR 事实源或 Owner Gate。

### 6.2 对 Huayan 的潜在价值

Huayan 是 Qt/QML 工程界面与运行壳 + 标准 C++ 后台业务 / 领域运行时 + CMake 工程体系。CodeGraph 的潜在价值主要在：

1. 标准 C++ 后台业务模块、领域模型、服务类、调度逻辑的关系探索。
2. Runtime 核心、数据链路、协议适配和工业逻辑的跨文件影响分析。
3. C++ 类、函数、调用关系探索。
4. CMake / 构建相关文件定位。
5. 大范围重构前的影响面初筛。
6. Runtime / Designer 跨目录引用关系辅助理解。
7. 长上下文对话中减少重复代码探索成本。
=======
它可作为 C++ / C / CMake 代码理解、跨文件引用、影响面分析的候选工具；但不能替代源码阅读、编译、测试、Issue / PR 事实源或 Owner Gate。

### 6.2 对 Huayan 的潜在价值

Huayan 是 Qt 6 / QML / C++ / CMake 项目。CodeGraph 的潜在价值主要在：

1. C++ 类、函数、调用关系探索。
2. CMake / 构建相关文件定位。
3. 大范围重构前的影响面初筛。
4. Runtime / Designer 跨目录引用关系辅助理解。
5. 长上下文对话中减少重复代码探索成本。
>>>>>>> origin/docs/tool-adapter-playbook-codegraph

### 6.3 当前不确定性

1. QML 语义支持未确认，不能假设其能完整理解 QML import、binding、signal handler 或资源路径。
2. MCP 接入属于外部能力接入，必须走 Owner Gate。
3. 本地索引数据库不得提交到仓库。
4. CodeGraph 输出是辅助证据，不是验证证据。
5. 对 Qt 元对象、moc、qrc、QML runtime import 的理解能力需要单独试点验证。

### 6.4 允许的试点边界

如后续 Owner Gate 允许试点，建议只做离线、本地、只读验证：

- 不提交 `.codegraph/`。
- 不写入生产配置。
- 不连接外部代码托管或客户数据。
- 只对 Huayan 仓库本地工作副本建立索引。
<<<<<<< HEAD
- 优先用于标准 C++ 后台业务、Runtime 核心、CMake / docs 影响分析。
=======
- 只用于 C++ / CMake / docs 影响分析。
>>>>>>> origin/docs/tool-adapter-playbook-codegraph
- QML 只作为普通文本/路径引用辅助，不作为语义事实。

### 6.5 试点验收

试点必须回答：

1. 是否能准确定位 C++ symbol 定义和引用。
<<<<<<< HEAD
2. 是否能辅助标准 C++ 后台业务模块的调用链和影响面分析。
3. 是否能辅助 Runtime / Designer 跨目录影响分析。
4. 是否对 CMake 文件有稳定定位能力。
5. 对 QML 是否只能文本级搜索，还是具备可用结构理解。
6. 索引生成、更新、清理是否可控。
7. 是否存在许可证、供应链、二进制分发或本地权限风险。
=======
2. 是否能辅助 Runtime / Designer 跨目录影响分析。
3. 是否对 CMake 文件有稳定定位能力。
4. 对 QML 是否只能文本级搜索，还是具备可用结构理解。
5. 索引生成、更新、清理是否可控。
6. 是否存在许可证、供应链、二进制分发或本地权限风险。
>>>>>>> origin/docs/tool-adapter-playbook-codegraph

---

## 7. 禁止清单

未经过 Owner Gate，不得执行：

1. 启用 MCP 服务。
2. 写入 hooks / webhook。
3. 自动运行修复循环。
4. 导入外部 Skill Pack。
5. 让任何工具自动合并 PR。
6. 让任何工具自动关闭 Issue。
7. 提交工具索引、缓存、临时状态或本地路径。

---

## 8. 输出回写要求

每次使用适配器后，必须在 PR 或 Issue 中记录：

1. 使用了哪个适配器。
2. 适配到哪个 Core 节点。
3. 产出了什么。
4. 输出是否进入 canonical 文档。
5. 是否触发 Owner Gate。
6. 验证证据是什么。
7. 降级方案是否可用。

没有回写，就视为过程辅助，不得成为项目事实。

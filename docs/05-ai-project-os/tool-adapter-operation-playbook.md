# Tool Adapter Operation Playbook

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Issue: #634, #636, #638, #646

本文把 `tool-adapter-registry.md` 落到实际执行入口。它回答 Agent 在 Huayan 任务中何时使用 OpenSpec、OpenCode、Oh-My-OpenAgent、CodeGraph，以及何时只允许人工或普通 PR 流程。

本文不安装任何工具，不启用任何 MCP 服务，不修改任何运行配置。CodeGraph 默认本地启用仅指开发者本地 CLI 与 `.codegraph/` 只读索引，不包含 MCP、hooks、webhook 或自动修复循环。

---

## 1. 总原则

1. 先看 GitHub Issue，再选择适配器。
2. 先判断任务类型，再判断 token-budget，再判断风险 Gate。
3. 工具输出必须回写 GitHub Issue / PR，或通过 PR 写入 canonical / canonical-draft 文档。
4. 工具不能扩大 Issue 范围。
5. 工具不能替代 Owner Gate、源码事实、测试证据或人工最终验收。
6. 标准 C++ 后台业务 / 领域运行时是一等主线，工具选择必须服务该主线，而不是把业务逻辑推向 UI 胶水层或脚本化临时实现。
7. 涉及后台业务、领域模型、Runtime 核心、数据链路或协议适配时，必须同时读取 `standard-cpp-backend-architecture.md`。
8. 涉及源码影响面、调用关系、跨目录引用或重构风险时，默认先使用 CodeGraph 做本地只读辅助分析，再回到源码、构建、测试和 PR review 核实。

---

## 2. 任务类型到适配器选择

| 任务类型 | 首选适配器 | 可选适配器 | 必读补充 | 禁止或限制 |
|---|---|---|---|---|
| 小型文档修正 | 普通 PR | OpenCode | 当前目标文件 | 不需要 OpenSpec；不需要 CodeGraph |
| 中大型规范变更 | OpenSpec / Markdown Spec | Oh-My-OpenAgent Prometheus | Core / Profile / Adapter | 不得绕过 Issue |
| 标准 C++ 后台业务开发 | OpenCode / Codex / 人工 patch + CodeGraph 影响分析 | Oh-My-OpenAgent 受控执行 | `standard-cpp-backend-architecture.md` | 业务逻辑不得下沉为 QML 胶水层 |
| 代码修复 | OpenCode / Codex / 人工 patch + CodeGraph 定位 | Oh-My-OpenAgent 受控执行 | 相关源码 / 测试 | 不得直接推 main |
| 架构影响变更 | Markdown Spec / OpenSpec + CodeGraph 影响面辅助 | 人工架构 review | `standard-cpp-backend-architecture.md` | 必须 Owner Gate |
| C++ / CMake 影响分析 | CodeGraph + 人工检索 + 本地构建 | clangd / IDE / Qt Creator | `standard-cpp-backend-architecture.md` | CodeGraph 结果不得单独作为事实源 |
| QML / UI 变更 | 人工阅读 + QML smoke | OpenCode / CodeGraph 文本级路径辅助 | UI 目标文件；必要时读后台分层规范 | 不假设 CodeGraph 能理解 QML 语义；不得把后台业务写成 UI 层临时逻辑 |
| PR 自审 | Checklist / Oh-My-OpenAgent Review | CodeGraph 影响面复核 | PR diff / 验证证据 | 不得自动合并 |
| 安全 / 许可证 / 发布 | 人工审查 | AI 辅助摘要 | 安全 / 许可证文档 | 必须 Owner Gate |

---

## 3. OpenSpec 使用口径

OpenSpec 适合：

- 新功能闭环。
- 多模块变更。
- 架构影响明确的调整。
- 标准 C++ 后台业务、领域模型或运行时核心变更前的规格化。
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
5. 涉及标准 C++ 后台业务分层时，Spec / Design 应引用 `standard-cpp-backend-architecture.md`。

---

## 4. OpenCode 使用口径

OpenCode 适合：

- 已有明确 Issue 的代码或文档执行。
- 标准 C++ 后台业务、领域模型、Runtime 核心、协议链路或数据链路的受控实现。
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
  -> CodeGraph 影响面辅助分析（涉及源码影响面时）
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
5. 后台业务逻辑应优先进入标准 C++ 可测试模块，不应为了快速交互而写成 QML 层临时逻辑。
6. 当修改触及后台业务、Runtime 核心、协议、数据源或 ProjectDocument 深层模型时，必须说明其符合 `standard-cpp-backend-architecture.md` 的哪一层。
7. 使用 CodeGraph 时必须把结论回写为“辅助分析”，不得替代源码阅读、构建、测试或 Review。

---

## 5. Oh-My-OpenAgent 使用口径

Oh-My-OpenAgent 适合：

- 长任务拆分。
- 多角色协作规划。
- 文档治理。
- PR 自审。
- 安全、架构、标准 C++ 后台业务、Qt/QML 专项 review。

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
  -> CodeGraph 影响面辅助分析（涉及源码影响面时）
  -> Owner Gate 判断
  -> controlled execution
  -> PR
  -> Oracle / reviewer
  -> GitHub Record
```

---

## 6. CodeGraph 默认本地使用口径

### 6.1 适配结论

CodeGraph 默认作为 Huayan 本地 Code Intelligence / Impact Analysis Adapter 启用。

建议定位：

```text
Code Intelligence / Impact Analysis Default Local Adapter
```

它可作为标准 C++ 后台业务、领域运行时、CMake 工程组织、跨文件引用、影响面分析的默认本地工具；但不能替代源码阅读、编译、测试、Issue / PR 事实源或 Owner Gate。

### 6.2 默认使用场景

Huayan 是 Qt/QML 工程界面与运行壳 + 标准 C++ 后台业务 / 领域运行时 + CMake 工程体系。CodeGraph 默认用于：

1. 标准 C++ 后台业务模块、领域模型、服务类、调度逻辑的关系探索。
2. Runtime 核心、数据链路、协议适配和工业逻辑的跨文件影响分析。
3. C++ 类、函数、调用关系探索。
4. CMake / 构建相关文件定位。
5. 大范围重构前的影响面初筛。
6. Runtime / Designer 跨目录引用关系辅助理解。
7. 长上下文对话中减少重复代码探索成本。

### 6.3 默认初始化路径

开发者 clone 后，在仓库根目录执行：

```bash
python tools/ai-governance/check_local_ai_tooling.py
codegraph init -i
python tools/ai-governance/check_local_ai_tooling.py --strict-codegraph
```

`.codegraph/` 只允许存在于本地工作区，不得提交。

### 6.4 当前不确定性

1. QML 语义支持未确认，不能假设其能完整理解 QML import、binding、signal handler 或资源路径。
2. MCP 接入属于外部能力接入，必须走 Owner Gate。
3. 本地索引数据库不得提交到仓库。
4. CodeGraph 输出是辅助线索，不是验证证据。
5. 对 Qt 元对象、moc、qrc、QML runtime import 的理解能力需要后续实际验证。

### 6.5 使用回写要求

每次在 PR 中使用 CodeGraph 辅助分析，至少回写：

1. 使用场景。
2. 查询或分析目标。
3. 发现的影响范围。
4. 哪些结论已由源码阅读、构建、测试或人工 Review 复核。
5. QML / Qt runtime 相关结论是否只是文本级线索。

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
8. 将 CodeGraph 输出作为发布、安全、许可证、架构最终裁决依据。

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
8. 涉及标准 C++ 后台业务时，是否遵守 `standard-cpp-backend-architecture.md`。
9. 使用 CodeGraph 时，哪些结果只是辅助分析，哪些已被源码/构建/测试/Review 复核。

没有回写，就视为过程辅助，不得成为项目事实。

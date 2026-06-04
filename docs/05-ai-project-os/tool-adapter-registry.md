# Tool Adapter Registry

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Issue: #632, #634, #646

本文是 Huayan AI Project OS 的工具适配器注册表。

它回答一个问题：具体工具挂到哪个 AI Project OS Core 节点，以及在 Huayan 中允许做什么、不能做什么。

注册表不安装工具、不授权外部服务、不放开权限。它只登记适配关系、权限边界、事实源关系、Owner Gate 要求和降级方案。

---

## 1. 注册表原则

1. 制度节点先于工具。
2. 工具只能实现节点，不能拥有节点。
3. GitHub Issue / PR 仍是 Huayan 当前任务与变更事实源。
4. OpenSpec / OpenCode / Oh-My-OpenAgent 都是适配器，不是 AI Project OS 本体。
5. CodeGraph 是默认本地 Code Intelligence / Impact Analysis 适配器，但只限本地只读索引和辅助分析。
6. MCP、hooks、webhook、外部 Skill、自动化服务默认需要 Owner Gate。
7. 工具输出未经复核、回写、PR 合并前，不得成为 canonical 规范。
8. 候选适配器只能先登记评估口径，不得因登记而默认启用。

---

## 2. Core 节点到工具适配总表

| Core 节点 | Huayan 当前主实现 | 可选适配器 | 默认可用 | 是否改变事实源 | Owner Gate |
|---|---|---|---|---|---|
| Constitution | `AGENTS.md` / `.agents/README.md` / AI Project OS canonical docs | 无 | 是 | 否 | 修改根入口或制度边界时需要 |
| Work Item | GitHub Issue | OpenSpec 指针、Batch Task Package | 是 | 否 | 扩大范围时需要 |
| Spec | Issue 模板 / Markdown Spec | OpenSpec change | 条件可用 | 否 | 架构、产品、安全、发布影响时需要 |
| Plan | Issue / PR 回写计划 | Oh-My-OpenAgent Prometheus、OpenCode plan、Codex plan | 条件可用 | 否 | 高自治或高风险任务需要 |
| Gate | Owner Gate | Checklist、PO Agent 协助判断 | 是 | 否 | 人工 Owner 保留最终裁决 |
| Execution | 分支 + PR | OpenCode、Codex、DeepSeek TUI、Trae | 条件可用 | 否 | 高风险变更需要 |
| Change | GitHub PR | Patch、MR | 是 | 否 | 直接主线写入禁止 |
| Validation | 本地构建 / CTest / smoke / encoding check | GitHub Actions、Jenkins、人工 checklist | 是 | 否 | 跳过验证需要说明 |
| Review | PR Review / self-review | Oh-My-OpenAgent Oracle、专项 reviewer | 条件可用 | 否 | 安全/架构/许可/发布裁决需要 |
| Code Intelligence | 人工源码阅读 / grep / IDE / CodeGraph | clangd、Qt Creator | 是 | 否 | MCP、外部服务、写配置或扩大权限时必须触发 |
| Record | Issue / PR / audit / record docs | 自动摘要、工具日志 | 是 | 否 | 工具日志入 canonical 需要 PR |

---

## 3. 已挂载主适配器

### 3.1 OpenSpec Adapter

| 字段 | 规定 |
|---|---|
| 适配节点 | Spec |
| 允许用途 | 中大型变更的规格化；Spec / Design / Tasks 分离；需求边界和验收标准沉淀 |
| 默认状态 | 条件可用；不得自动安装或初始化 |
| 事实源关系 | 不替代 GitHub Issue；OpenSpec change 必须被 Issue 或 PR 引用 |
| 输出位置 | `openspec/` 或指定 Spec 文档；最终裁决写回 GitHub Issue / PR |
| 禁止事项 | 不得替代 Issue 模板、Owner Gate、PR 验证；不得直接 apply 到 main |
| Owner Gate | 涉及产品定位、架构主线、安全、许可证、发布、外部依赖时必须触发 |
| 降级方案 | Markdown Spec、Issue 模板字段、设计文档 |

执行口径：

```text
GitHub Issue -> 判断是否需要 Spec -> OpenSpec change 或 Markdown Spec -> Plan -> PR -> Validation -> Review -> Record
```

OpenSpec 是 Spec 节点适配器，不是任务入口，也不是项目治理源头。

---

### 3.2 OpenCode Adapter

| 字段 | 规定 |
|---|---|
| 适配节点 | Execution / Plan |
| 允许用途 | 在已授权 Issue 范围内执行代码或文档修改；生成执行计划；辅助本地验证 |
| 默认状态 | 条件可用；作为执行 Runtime 使用 |
| 事实源关系 | 不替代 GitHub Issue / PR；`.opencode/` 不作为 canonical 规范源 |
| 输出位置 | 分支、PR、Issue / PR 回写、验证记录 |
| 禁止事项 | 不得直接推 main；不得绕过 Atomic Task Gate；不得将 `.opencode/` 变成第二入口 |
| Owner Gate | 修改工具默认配置、启用高权限命令、网络/凭据/MCP/hooks 时必须触发 |
| 降级方案 | Codex、DeepSeek TUI、Trae、人工 patch |

执行口径：

```text
GitHub Issue -> Atomic Task Gate -> OpenCode execution -> branch -> PR -> validation evidence -> review
```

OpenCode 是 Execution Runtime，不拥有特殊项目权限。

---

### 3.3 Oh-My-OpenAgent Adapter

| 字段 | 规定 |
|---|---|
| 适配节点 | Planning Agent / Execution Agent / Review Agent / Cost Gate |
| 允许用途 | Prometheus 规划、Atlas/Sisyphus 受控执行、Oracle/专项 reviewer 自审、长任务拆分 |
| 默认状态 | 条件可用；只能在 GitHub Issue / PR 范围内运行 |
| 事实源关系 | `.omo/plans/` 与 `.omo/boulder.json` 是工具输出，不是事实源 |
| 输出位置 | Issue / PR 回写、PR 描述、审查记录；`.omo/` 仅为过程输出 |
| 禁止事项 | 不得自动合并 PR；不得自动关闭 Issue；不得扩大 Issue 范围；不得把工具计划当 canonical 规范 |
| Owner Gate | Team Mode、Ultrawork、受控 Hephaestus、高自治、多 Agent 高成本执行必须触发 |
| 降级方案 | 单 Agent 执行 + Review Checklist + 人工复核 |

执行口径：

```text
GitHub Issue -> Prometheus Plan -> Owner Gate 判断 -> controlled execution -> PR -> Oracle / reviewer -> GitHub record
```

Oh-My-OpenAgent 是协作增强层，不是 Huayan AI Project OS 本体。

---

### 3.4 CodeGraph Adapter

| 字段 | 规定 |
|---|---|
| 适配节点 | Code Intelligence / Impact Analysis |
| 允许用途 | 本地代码知识图谱、C++ / C / CMake symbol 和引用探索、重构影响面初筛、跨目录源码理解、长上下文任务前的影响面分析 |
| 默认状态 | 默认本地启用；开发者应安装 CLI 并在仓库根目录建立本地索引 |
| 事实源关系 | 不替代源码、GitHub Issue、PR、构建、测试或人工 Review |
| 输出位置 | Issue / PR 评估记录、PR 描述、Review 辅助说明；`.codegraph/` 只保留本地 |
| 禁止事项 | 不得提交 `.codegraph/` 索引或缓存；不得把 CodeGraph 输出当验证证据；不得假设完整 QML 语义支持；不得自动修改代码 |
| Owner Gate | 启用 MCP、写工具配置、接外部服务、联网、客户数据、生产环境、扩大默认权限时必须触发 |
| 降级方案 | 人工源码阅读、grep、IDE、clangd、CMake trace、Qt Creator、普通 PR review |

执行口径：

```text
GitHub Issue
  -> 判断是否涉及源码影响面
  -> CodeGraph 本地只读分析
  -> 回到源码 / grep / IDE / 构建 / 测试核实
  -> PR / Issue 回写结论
```

适配判断：

1. Huayan 是 Qt 6 / QML / C++ / CMake 项目，CodeGraph 默认用于 C++ / CMake / Runtime / Designer 影响面辅助分析。
2. QML import、binding、signal handler、qrc 路径和 Qt runtime 解析能力未确认，不能作为语义事实源。
3. CodeGraph 的 MCP 接入形式属于受限能力，不能因默认本地启用而自动放开。
4. `.codegraph/` 是本地索引和缓存，必须留在本机并被 `.gitignore` 忽略。

---

## 4. 后置、受限或候选适配器

| 工具 / 能力 | 可能适配节点 | 当前状态 | 默认策略 | Owner Gate | 说明 |
|---|---|---|---|---|---|
| MCP server | Read / Command / External Context | 未启用 | 默认禁止 | 必须 | 涉及网络、凭据、数据边界和工具权限；CodeGraph MCP 也属于此类 |
| hooks | Command / Automation | 未启用 | 默认禁止 | 必须 | 可能改变执行链路或自动触发命令 |
| webhook | Record / Automation | 未启用 | 默认禁止 | 必须 | 涉及外部系统写入或通知 |
| external Skill / Plugin | Plan / Execution / Review | 评估后可用 | 默认不进入主链 | 必须 | 需许可证、供应链、质量和适配审查 |
| Superpowers-like Skill Pack | Skills / Execution | 可参考 | 不默认启用 | 必须 | 只能拆解为可审查 Skill，不可整体导入 |
| OpenGraph | Publishing / Branding | 非核心 | 不进入研发主链 | 需要时触发 | 仅官网、发布页、链接预览、品牌传播需要时评估 |
| automated repair loop | Execution / Validation | 未启用 | 默认禁止 | 必须 | 包含 endless loop、ralph-loop、自动修复类能力 |

---

## 5. 工具输出入库规则

工具输出想成为项目事实或规范，必须满足：

1. 能被人读懂，使用 UTF-8，无明显乱码。
2. 明确来源、时间、关联 Issue / PR。
3. 不含密钥、令牌、客户数据、生产配置。
4. 经 PO 代理或 Owner 复核。
5. 写入 GitHub Issue / PR 或 canonical / canonical-draft 文档。
6. 通过 PR 合并。

未经上述流程，工具输出只能是过程记录或参考材料。

---

## 6. 适配器变更流程

新增、升级、删除适配器时，必须开 GitHub Issue 并说明：

1. 适配到哪个 Core 节点。
2. 是否影响事实源。
3. 是否影响权限边界。
4. 是否影响成本或 token-budget。
5. 是否涉及安全、许可证、供应链或外部服务。
6. 是否需要 Owner Gate。
7. 降级方案。
8. 验证方式。

最小流程：

```text
GitHub Issue -> Registry update -> Policy consistency check -> PR -> Review -> merged-main -> Issue write-back
```

---

## 7. 与其他文件的关系

| 文件 | 关系 |
|---|---|
| `ai-project-os-core.md` | 定义抽象节点和制度对象 |
| `huayan-implementation-profile.md` | 定义 Huayan 项目事实源、技术边界和标准流程 |
| `tool-adapter-policy.md` | 定义工具适配原则和准入规则 |
| `tool-adapter-registry.md` | 登记当前工具如何挂载到 Core 节点 |
| `tool-adapter-operation-playbook.md` | 说明实际任务中如何选择和使用适配器 |
| `AGENTS.md` | 唯一根入口 |
| `.agents/README.md` | AI 资产目录入口，不是制度本体 |

当 Registry 与 Policy 冲突时，以 Policy 为准，并通过 PR 修正 Registry。

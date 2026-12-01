---
name: codebuddy-resource-authority
description: CodeBuddy 资源权威顺序、过时记忆处理、Human 意图理解与工具使用原则
alwaysApply: true
---

# CodeBuddy 资源权威与意图理解

## 工作优先级

默认优先级是：效率 > 资源/Token 成本 > 工作质量 > 开发质量 > 开发规范/规则 > 执行约束 > 展示性说明。

- 用最小正确动作完成任务；不重复读取、不重复构建、不重复解释同一事实。
- 大范围探索使用 `code-explorer` 等子代理，把原始文件内容和长日志挡在主上下文之外。
- 只跑与改动直接相关的构建、测试和证据；不默认全量。
- 产物优先是可运行代码、清晰 diff、必要证据，不是长篇复盘。
- 质量靠根因修复、单一事实源、真机状态对照和保护性门禁，不靠反复口头反思。
- 任何自我检查若不能改变下一步动作，就不要写进正文。
- 禁止输出“耗时分析”段；旧的 `response-timing-checklist` 规则与 Hook 检查已删除。
- 总耗时只能来自 IDE 可见的会话计时显示；Agent 的工具日志、自造 `Get-Date` 起止、推理时间都不是 IDE 计时，不得换算、估算或冒充。IDE 未显示可读总耗时时，不在回复中输出耗时数字或“耗时分析”段。

## 资源定位

CodeBuddy 的 memory / rules / skills 首先给 Agent 读，不是给 Human 日常阅读。不要为了“Human 可读性”写长篇说明、双语对照或展示性文档。

语言只按三条判断：

1. 文件名、Skill 名、frontmatter `name`、工具标识用英文/ASCII，保证路径和调用稳定；
2. 正文用中文，因为 Agent 能稳定理解中文，且本项目与 Human 的沟通语言是中文；
3. 代码符号、API、objectName、命令、固定文件路径保持原英文，不翻译。

够用即可：规则必须可执行，记忆必须可检索，Skill 必须能指导流程；不做额外的“人类阅读材料”。

## 权威顺序

发生冲突时，按以下顺序裁决：

1. **当前用户明确指令 + 本轮显式上下文**：包括当前问题、附件截图、`@` 引用、当前对话中确认过的决策。
2. **当前仓库真实状态**：`HEAD` / 工作区 / 当前 Issue、PR / canonical docs / `AGENTS.md` / 实际运行的 Designer 证据。
3. **项目规则**：`CODEBUDDY.md` 与 `.codebuddy/rules/`。
4. **项目记忆**：`.codebuddy/memory/MEMORY.md` 与其指向的专题文件。
5. **全局记忆**：只作跨项目偏好，不覆盖项目事实。
6. **Skills、MCP、Hooks**：是能力与流程扩展，不是事实源。

低优先级资源不能覆盖高优先级资源。发现冲突时，必须按高优先级执行，并把低优先级资源标记为 `SUPERSEDED` 或就地更新。

## 如何理解 Human 的意见

- Human 的描述是**意图信号与问题定义**，不是逐像素规格。
- 不要把建议机械执行；先抽象出问题、产品语义、用户动作、真实事实源和设计规范，再给出合理实现。
- 也不要因为“意见不是规范”而忽略明确决策：Human 在当前对话中明确确认的选项，属于第 1 优先级。
- 能明确理解意图时，不停下来反复询问；直接按最高优先级事实执行并说明依据。

## 过时信息处理

- 带日期的历史记忆是证据，不是当前契约。
- 若旧记忆与当前仓库、真机证据或当前指令冲突，不得继续按旧记忆工作；应在文件头加 `SUPERSEDED` 说明，并更新 `MEMORY.md` 索引。
- 不静默删除历史记忆；保留其上下文，但明确其失效范围。
- 用户目录中的 `C:\Users\maoxu\.codebuddy\skills`、项目 memory 与 `memery` 只是兼容 Junction；实体文件与权威版本都在项目 `.codebuddy` 下。
- WorkBuddy 用户目录不再保存本项目 Skills 副本。

## 工具使用

- 直接使用当前环境提供的工具，不受旧规则中“禁止某类内置工具”的限制。
- 精确文本搜索优先 `search_content`；大范围代码结构探索优先 `code-explorer` / LSP / 语义工具；`git grep` 可作为补充。
- 简单操作优先内联命令或标准工具；持久自动化脚本放 `.codebuddy/scripts/`，运行产物放 `.codebuddy/runtime/`。
- CodeBuddy 资源整理不得顺手改写产品源码；产品改动与 IDE 资源改动必须分开说明。
- 每轮收尾必须检查：`git status --short --untracked-files=all` 必须 clean；`.codebuddy/` 与 `tmp/` 下本轮新增的临时文件必须清理或明确声明为持久资源。
- 同时检查 IDE 文件树可见的根目录生成物：根目录 `*.obj`、旧 `install/`、临时 `.pyc` 等不得残留；`build/`、`tmp/` 作为明确忽略区可保留，但不得把生成物散落到项目根。
- 构建、测试、静态审计只能证明技术回归，不能替代真机 UX 证据。

## Designer 专项补充

任何 Designer UI 任务必须同时遵守：

- `designer-design-system-gate` 的 Desktop IDE language gate；
- `designer-design-system-gate` 的 State-pair invariant gate；
- `designer-ux-audit` 的真机状态对照要求；
- `DesignerWorkbench.js` 中的 `workbench.shell` 单元契约。

Web dashboard 式大卡片、大留白、右上 CTA 按钮组、弱层级侧栏，不得作为 Designer 桌面 IDE 的目标形态。

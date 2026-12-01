# Designer 开发任务自动加载 Skills

约束本 Agent 在 Huayan Designer 的 UI / 交互 / 架构开发任务中，必须主动加载对应 Skill，不依赖用户在指令中写 `@skill://...`，也不得只在心里"记得原则"而不加载。

## 强制触发（任务命中任一场景，先 use_skill 再动手）

| 场景 | 必须加载的 Skill | 触发例 |
|---|---|---|
| Huayan 产品理念、组态设计器功能、工程流程、Designer/Runtime QML+C++ 开发、构建测试与治理 | `huayan-designer` | 任何 Huayan 产品/组态设计器实现任务；默认先加载 |
| 当前 Ready/Owner 最新指令、停止门槛、结果交付终门 | `huayan-ready-execution` | "执行当前 Ready 工作""停下前自审""Human 要收到工作结果" |
| 设计、评审、修复任何 Designer 界面/交互/视觉/可访问性/反馈/导航/布局 | `ui-ux-pro-max`（Huayan 定制版） | "这个交互不好""错误反馈不清楚""检查器太挤""画布要能看出组态" |
| 审查或重构 god component / god ViewModel、QML 状态散落、Shell/CanvasPanel 过大、View 直接写领域逻辑 | `mvvm` + `improve-codebase-architecture` | "4084 行的 Shell""CanvasPanel 怎么拆""状态该放哪" |
| 停下前自审、代码评审、QML/C++/JS 交付前检查 | `code-review` + `cpp-code-review-master`（C++ 时） | "自审查通过再停""审查这个 diff""提交前看看" |
| 只为识别缺陷而补测试、反例驱动、相称测试 | `tdd`（仅用于反例/失败用例设计，不得恢复全量测试惯性） | "给这个缺陷一个反例""这个改动需要什么直接测试" |
| 需要 WCAG / 可访问性审计或视觉验证 | `wcag-audit-patterns`、`ui-visual-validator`（本机已装外部插件） | "键盘能不能用""对比度""设计系统一致性" |
| 二次开发契约、扩展指南、SDK 文档 | `afrexai-technical-docs` | "写扩展契约""SDK 文档""开发者指南" |

## 执行要求

- `use_skill` 必须在**实际分析与修改之前**调用；加载后按 Skill 的工作流执行（例如 `ui-ux-pro-max` 用 `scripts/search.py` 做语义检索，`mvvm` 从 state 归属开始审）。
- 一次任务同时命中多个 Skill 时全部加载，按影响优先级使用。
- 不得因"任务指令没写 skill"跳过；不得因"我已经知道原则"跳过——加载是为了用其检索数据与检查清单，不是形式。
- Skill 只是建议源，不覆盖 `AGENTS.md`、canonical 设计文档、项目规则或用户当前明确指令；冲突时按项目事实源执行，并在结论中说明分歧。

## 安装形态（项目内权威）

- 本项目 CodeBuddy 相关 Skills 的实体目录统一放在 `F:\workspace\scada\workbuddy\huayan\.codebuddy\skills\`。
- 用户目录 `C:\Users\maoxu\.codebuddy\skills\` 只保留指向项目目录的 Junction，不再存放实体 Skill。
- 用户目录 `C:\Users\maoxu\.codebuddy\projects\f-workspace-scada-workbuddy-huayan\memory\` 与 `C:\Users\maoxu\.codebuddy\memery\` 同样只保留指向项目 `.codebuddy` 的 Junction。
- 不得再把 Skill 同步回 `C:\Users\maoxu\.workbuddy\skills\`；验证脚本只校验项目内 Skill。
- 不要因为磁盘上有 `SKILL.md` 就认为可调用；任务前若不确定，用 `use_skill <name>` 实测一次。

## 验证

- 若最终答复涉及 Designer UI/交互质量或架构拆分，应能指出使用了哪个 Skill 的哪条规则/检索结论；未加载则视为违反本规则。

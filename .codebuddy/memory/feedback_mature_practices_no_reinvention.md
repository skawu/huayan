---
name: 优先采用成熟方案，不自创体系（编码/注释/构建）
description: Huayan 工程实践纠偏：Linux 内核学原则不学排版、Qt 遵循 Qt 生态、撤回长文件头模板、注释 WHAT/WHY、构建只用 build.cmd+CMakePresets 正式树、不新建第二套规范或 Kit 管理
type: feedback
---

Human 2026-11-04 明确要求「优先采用成熟方案，不自行发明替代体系」，并撤回此前 06:58 曾提出的「给所有实质修改代码套短/长文件头模板」做法。

**规则**
1. C/C++ 学 Linux 内核的**组织与审查原则**（coding style §8 注释说 WHAT/WHY 不复述 HOW、反对 over-commenting；kernel-doc 只给导出/复杂接口结构化说明且避免复述签名；license rules 用精确短 SPDX 替代冗长版权 boilerplate），**不套用**内核的 8-char tab、K&R 函数括号、C 式 snake_case、GPL-2.0 头。Qt-facing 代码遵循 Qt Coding Style / Qt 生态（4 空格、lowerCamelCase、PascalCase 类型、`m_`、`Q_OBJECT`/`Q_PROPERTY`）。Qt-facing 与 Qt-free core 的双 Profile 判定按 HY-DEV-STYLE-001（按技术职责，不按目录）。
2. **撤回**「不加区分给全部文件套长文件头模板」。只在必要时写少量实话：文件职责/模块边界、公共接口、复杂行为、失败与恢复语义。不批量改写历史代码，不重排 includes 制造无关 diff，不凭空新增版权主体/年份/SPDX/GPL 头（根许可证是 Apache-2.0；是否要求逐文件 SPDX 由现行合规基线决定）。
3. HY-DEV-STYLE-001 仍 `in-review`；相关完善**进入该文档的正常评审流程**，不另建第二套规范、不宣称注释门禁已生效、不把 advisory 伪装成 blocking。审查判据是「说明是否准确且有信息量」，不是「第 1 行有没有 `@file`」。
4. 构建保持 `build.cmd` → CMake Script Mode → `CMakePresets.json` 为正式基础（已有 36 个 preset = 3 platform × 2 config × 6 scope，`binaryDir=build/<presetName>`，Ninja）。**优先复用现有正式树，禁止因普通编译错误新建 `build/2719`、`build/full` 等目录**；本地个性化只走 `CMakeUserPresets.json`（已由 `.gitignore:234` 排除，不提交 Git）。不开发 Kit 管理系统/构建编排器/通用工作空间治理框架。
5. 盘点 `build/`、`tmp/` 时保护正式 preset 树、失败用例日志和 `build/reports/`。确认无用途、可再生的生成物应清理；根目录不得残留生成物。

**Why:** 用户明确纠偏了「给所有文件套文件头模板」的做法，并要求用成熟开源方案替代自创体系；历史遗留的 `build/2719`/`build/full` 等是「普通调试期自行拼命令」产物，正是要整治的对象。反复出现「为整理工作中断产品 P0 研发」的风险，故强调有界整改。

**How to apply:** 任何代码/注释改动先问是否属于本 PR 实质修改范围且确有职责边界不清；是才写少量 WHAT/WHY，不扫全仓。构建只用 `build.cmd dev/verify/release --preset <正式 preset>` 或 `--scope`；遇到编译错误先查代码，不新建构建树。规范类建议写入现有 #2762/#1177 作为评审输入，不改 in-review 文档正文使其「突然生效」。真实 GUI 必须按真机窗口 + 后台捕获 + UIA 操作取证；构建和 CTest 不能替代 UX 证据。

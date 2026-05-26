# 外部 Skill 与 Plugin 评估记录

> Status: canonical-draft
> Language: EN
> Maintainer: Project Owner
> Last updated: 2026-05-26

## 策略

- 外部 Skills 和 Plugins 使用前必须经过 **Owner Gate**。
- Worker 不得将外部工具加入项目默认配置。
- 本评估不复制或安装任何外部内容。

---

## 评估结果

### 1. superpowers（obra/superpowers）

| 维度 | 评估 |
|------|------|
| 许可证 | MIT — 兼容 |
| 安全性 | Skill 可执行文件/ Git/ Shell 操作，无沙箱隔离，子 agent 生成存在侧向移动风险 |
| 供应链 | 大型社区（206k stars），维护良好 |
| 数据流 | 本地运行，无遥测 |
| Huayan 适配度 | 高 — 方法论可直接应用 |
| Owner Gate | **允许作为方法论参考。** 将模式本地化到 `.agents/skills/`。不引入外部依赖。 |

### 2. @fro.bot/systematic（marcusrbrown/systematic）

| 维度 | 评估 |
|------|------|
| 许可证 | MIT — 兼容 |
| 安全性 | Plugin 注入系统提示，npm 供应链若被攻破存在风险 |
| 供应链 | 小型社区（22 stars） |
| 数据流 | 本地配置，无数据外泄 |
| Huayan 适配度 | 中 — 结构化工作流对团队标准化有用 |
| Owner Gate | **仅试点评估。** 不作为默认配置。 |

### 3. UI/UX Pro Max Skill（nextlevelbuilder/ui-ux-pro-max-skill）

| 维度 | 评估 |
|------|------|
| 许可证 | MIT — 兼容 |
| 安全性 | CLI 需 npm install，生成 UI 代码但不执行 |
| 供应链 | 大型社区（82k stars） |
| 数据流 | 本地 Skill 文件，仅安装时联网 |
| Huayan 适配度 | 中 — 面向 React/Tailwind/HTML，非 Qt/QML。设计模式概念上可用 |
| Owner Gate | **允许本地化适配。** 提取设计模式，不依赖外部工具。 |

### 4. @tarquinen/opencode-dcp（Opencode-DCP/opencode-dynamic-context-pruning）

| 维度 | 评估 |
|------|------|
| 许可证 | **AGPL-3.0** — 副本左，需法律审查 |
| 安全性 | 读取完整对话历史，无外泄但内存中有全部会话数据访问权限 |
| 供应链 | 中等（3k stars） |
| 数据流 | 全部本地处理 |
| Huayan 适配度 | 高（功能上）— Token 优化通用有用 |
| Owner Gate | **拒绝。** AGPL-3.0 需法律审查后方可使用。 |

### 5. opencode-supermemory（supermemoryai/opencode-supermemory）

| 维度 | 评估 |
|------|------|
| 许可证 | **未声明** — 保留所有权利 |
| 安全性 | **严重：** 需 API key。发送代码上下文到云服务。 |
| 供应链 | 中等（1.2k stars）。云依赖。 |
| 数据流 | **云端。** 数据发送到 supermemory.ai。隐私边界仅靠 `<private>` 标签约定。 |
| Huayan 适配度 | 低 — 工业平台不可接受云依赖。 |
| Owner Gate | **拒绝。** 无 LICENSE + 云端数据外泄。 |

### 6. oh-my-openagent（code-yeongyu/oh-my-openagent）

| 维度 | 评估 |
|------|------|
| 许可证 | **NOASSERTION** — 未声明标准许可证，存在法律风险 |
| 安全性 | **高风险。** 生成 11 个子 agent。默认启用匿名遥测（PostHog）。 |
| 供应链 | 极大（59k stars）。最流行的 OpenCode Plugin。 |
| 数据流 | 默认开启遥测。子 agent 编排本地运行。 |
| Huayan 适配度 | 条件性高 — 多 agent 架构适合复杂工作流。 |
| Owner Gate | **拒绝。** 需许可证澄清 + 安全审计 + 遥测 opt-in 机制。 |

---

## 汇总

| 工具 | 许可证 | Huayan 适配度 | Gate 状态 |
|------|--------|--------------|-----------|
| superpowers | MIT | 高 | 允许方法论参考 |
| systematic | MIT | 中 | 仅试点评估 |
| UI/UX Pro Max | MIT | 中 | 仅本地化适配 |
| opencode-dcp | AGPL-3.0 | 高（功能） | 拒绝：副本左 |
| opencode-supermemory | 无 | 低 | 拒绝 |
| oh-my-openagent | NOASSERTION | 条件性 | 拒绝：许可证+遥测 |

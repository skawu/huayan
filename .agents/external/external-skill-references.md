# 外部 Skill 与 Plugin 评估记录

> 状态：规范草案
> 语言：中文（评估维度名称、许可证标识、工具名称保留英文）
> 维护人：Project Owner
> 最后更新：2026-05-27

## 策略

- 外部 Skill 与 Plugin 必须经过 **Owner Gate** 授权后才能使用。
- Worker 不得将外部工具加入项目默认配置。
- 本次评估不复制、安装或 vendor 任何外部内容。

---

## 评估

### 1. superpowers（`obra/superpowers`）

| 维度 | 评估 |
|------|------|
| 许可证 | MIT — 兼容 |
| 安全 | Skill 可执行文件读写、git、shell 操作。无沙箱隔离。存在子代理生成风险。 |
| 供应链 | 良好维护（206k stars）。 |
| 数据流 | 仅本地。无遥测。 |
| Huayan 适配度 | 高 — 方法论适用。 |
| Owner Gate | **允许作为方法论参考。** 将模式本地化到 `.agents/skills/`，不产生外部依赖。 |

### 2. @fro.bot/systematic（`marcusrbrown/systematic`）

| 维度 | 评估 |
|------|------|
| 许可证 | MIT — 兼容 |
| 安全 | Plugin 注入系统提示。存在 npm 供应链风险。 |
| 供应链 | 小社区（22 stars）。 |
| 数据流 | 本地配置。无数据外泄。 |
| Huayan 适配度 | 中 — 结构化工作流可用于团队标准化。 |
| Owner Gate | **仅试点评估。** 不加入默认配置。 |

### 3. UI/UX Pro Max Skill（`nextlevelbuilder/ui-ux-pro-max-skill`）

| 维度 | 评估 |
|------|------|
| 许可证 | MIT — 兼容 |
| 安全 | CLI 需 npm install。生成 UI 代码，不执行。 |
| 供应链 | 大社区（82k stars）。 |
| 数据流 | 本地。仅安装时联网。 |
| Huayan 适配度 | 中 — 目标为 React/Tailwind/HTML，非 Qt/QML。设计模式概念上有用。 |
| Owner Gate | **直接引用原始项目完成。** 见 `.opencode/skills/ui-ux-pro-max/SKILL.md`。SKILL.md 来自原项目的 `.claude/skills/ui-ux-pro-max/SKILL.md`，完整引用未改写。 |

### 4. @tarquinen/opencode-dcp（`Opencode-DCP/opencode-dynamic-context-pruning`）

| 维度 | 评估 |
|------|------|
| 许可证 | **AGPL-3.0** — copyleft，需法务审查。 |
| 安全 | 读取完整对话历史。无外泄，但内存中存在会话数据访问。 |
| 供应链 | 中等（3k stars）。 |
| 数据流 | 全部本地处理。 |
| Huayan 适配度 | 功能上高 — token 优化普遍有用。 |
| Owner Gate | **阻断。** AGPL-3.0 需法务审查。 |

### 5. opencode-supermemory（`supermemoryai/opencode-supermemory`）

| 维度 | 评估 |
|------|------|
| 许可证 | **未声明** — 保留所有权利。 |
| 安全 | **严重：** 需要 API key。将代码上下文发送到云服务。 |
| 供应链 | 中等（1.2k stars）。云依赖。 |
| 数据流 | **云端。** 数据发送至 supermemory.ai。隐私边界仅为 `<private>` 标签约定。 |
| Huayan 适配度 | 低 — 工业平台不能接受云依赖。 |
| Owner Gate | **拒绝。** 无许可证 + 云端数据外泄。 |

### 6. oh-my-openagent（`code-yeongyu/oh-my-openagent`）

| 维度 | 评估 |
|------|------|
| 许可证 | **未声明** — 无标准许可证。法律风险。 |
| 安全 | **高风险。** 生成 11 个子代理。默认启用匿名遥测（PostHog）。 |
| 供应链 | 极大（59k stars）。最流行的 OpenCode Plugin。 |
| 数据流 | 默认遥测。子代理协调在本地。 |
| Huayan 适配度 | 有条件的高 — 多代理架构适用于复杂工作流。 |
| Owner Gate | **阻断。** 需许可证澄清 + 安全审计 + 遥测选择加入流程。 |

---

## 汇总

| 工具 | 许可证 | Huayan 适配度 | Gate 状态 |
|------|--------|---------------|-----------|
| superpowers | MIT | 高 | 允许方法论参考 |
| systematic | MIT | 中 | 仅试点评估 |
| UI/UX Pro Max | MIT | 中 | 直接引用完成 → `.opencode/skills/ui-ux-pro-max/`（未改写） |
| opencode-dcp | AGPL-3.0 | 功能上高 | 阻断：copyleft |
| opencode-supermemory | 未声明 | 低 | 拒绝 |
| oh-my-openagent | 未声明 | 有条件高 | 阻断：许可证 + 遥测 |

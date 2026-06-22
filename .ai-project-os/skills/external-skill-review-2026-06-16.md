# Huayan 外部 Skill / Skill Pack 专项审查（2026-06-16）

> Status: draft
> Language: CN
> Maintainer: Project Owner
> Issue: #688
> Depends on: #681, #683

本文对 Huayan 当前已记录的外部 Skill / Plugin / Skill Pack 引用进行专项审查。

本轮结论：外部 Skill Pack 默认不得启用；除非经过单独 Atomic Task、许可证审查、安全审查、供应链审查和 Owner Gate，否则只能作为 reference。

---

## 1. 审查对象

本轮覆盖以下事实源：

- `.agents/external/external-skill-references.md`
- `docs/05-ai-project-os/skills/agent-development-skills-evaluation.md`
- `.agents/skills/ui-ux-pro-max/SKILL.md` 的外部来源状态
- 当前文档中仍被引用的外部技能 / 插件 / Skill Pack

---

## 2. 总体结论

| 结论 | 内容 |
|---|---|
| 默认策略 | reference-only |
| 是否允许默认启用外部 Skill Pack | 否 |
| 是否允许默认启用 MCP / hooks / webhook | 否 |
| 是否允许复制外部 Skill 到 `.agents/skills/` | 否，除非专用 PR + Owner Gate |
| 是否允许使用外部方法论 | 可以参考，但必须本地化为 Huayan 窄范围 Skill |
| 是否发现需整改项 | 是，`ui-ux-pro-max` 当前登记为外部完整引用，需二次审查或本地化改写 |

---

## 3. 外部引用审查表

| 外部项 | 当前状态 | 风险等级 | 审查结论 | 整改建议 |
|---|---|---|---|---|
| superpowers / obra-superpowers | reference | medium | 可作为方法论参考 | 不得整体导入；只允许拆解为 Huayan 窄范围 Skill。 |
| @fro.bot/systematic | reference / pilot-only | medium | 仅试点评估 | 不加入默认配置；如采用需 npm 供应链审查。 |
| UI/UX Pro Max Skill | copied-reference / restricted | high | 需重点整改 | 当前存在直接引用外部 Skill 的情况，应二次审查许可证、供应链、素材权属，并优先本地化改写。 |
| @tarquinen/opencode-dcp | blocked | high | 阻断 | AGPL-3.0 copyleft 风险，未完成法务审查前不得使用。 |
| opencode-supermemory | rejected | high | 拒绝 | 未声明许可证 + 云端数据依赖，不适合 Huayan。 |
| oh-my-openagent / OMO | blocked-as-plugin / controlled-as-workflow-reference | owner-gate | 不能默认启用插件 | 可参考工作流思想；不得默认启用高自治、多代理、遥测或插件注入。 |
| Anthropic Skills | reference-only | medium | 只作组织模式参考 | 不复制第三方技能内容；Huayan 只能按自身格式重写。 |
| MCP Builder / MCP 相关技能 | conditional / owner-gate | owner-gate | 默认禁用 | 实现或启用前必须单独 Issue + Owner Gate。 |
| Ralph Loop / 自动修复循环 | conditional | high | 默认禁用 | 不允许无边界循环；必须绑定明确验证命令和 Issue 范围。 |
| Webapp Testing / PPTX / Code Simplifier | conditional | medium | 有条件参考 | 只能在任务范围允许时使用，不替代 Qt/QML/C++ 验证。 |

---

## 4. 重点风险

### 4.1 外部 Skill 直接复制风险

当前 `ui-ux-pro-max` 已出现在 `.agents/skills/` 中，并且历史记录显示其来自外部项目。

该项必须进入二次审查：

1. 固定上游来源、提交或版本。
2. 记录许可证证据。
3. 审查是否复制第三方内容。
4. 审查 CLI / npm / 脚本 / 网络行为。
5. 判断是否应改写为 Huayan 自有 Skill，而不是保留完整外部 Skill。

建议结论：维持 restricted，不默认作为通用设计执行 Skill。

### 4.2 云端记忆 / 上下文服务风险

任何需要 API key、云端存储、上下文上传、私有代码上传的 Skill / Plugin 均不适合进入默认链路。

默认结论：blocked / rejected。

### 4.3 Copyleft 许可证风险

AGPL-3.0、GPL-only、Commercial-only 或许可证不明的外部执行依赖，不得进入核心项目默认链路。

默认结论：blocked，除非法务和 Owner Gate 明确批准。

### 4.4 高自治 Agent / 自动循环风险

多代理、高自治、自动修复循环、自动执行 hooks、webhook、MCP server 均可能改变项目执行边界。

默认结论：必须 Owner Gate，且不得自动合并、自动关闭 Issue、自动发布。

---

## 5. 准入门槛

任何外部 Skill 从 reference 进入 Huayan 本地 Skill 前，必须满足：

1. 有单独 GitHub Issue。
2. 有独立 PR。
3. 记录上游 URL、版本、提交或发布号。
4. 记录许可证证据。
5. 记录供应链依赖。
6. 记录是否执行 shell、npm、pip、网络请求、MCP、hook、webhook。
7. 记录是否访问代码、凭据、客户数据、生产配置。
8. 通过 Owner Gate。
9. 按 Huayan 本地模板改写为窄范围 Skill。
10. 更新 Skills Registry。

---

## 6. 建议后续 Issue

1. `ui-ux-pro-max` 二次审查与本地化改写。
2. 外部 Skill Pack reference-only 清单同步到 Registry 备注。
3. 增加外部引用检查脚本，禁止未登记外部来源进入 `.agents/skills/`。
4. 对 `.opencode/skills/`、`.claude/skills/` 等兼容目录进行漂移检查。

---

## 7. 本轮完成定义

本轮完成后：

- 外部引用已形成 reference / conditional / blocked / rejected 结论。
- 默认不启用策略被确认。
- `ui-ux-pro-max` 被标记为需二次审查。
- 后续可以开小 PR 做本地化改写和脚本检查。

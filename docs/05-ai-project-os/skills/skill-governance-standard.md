# Huayan Skills 治理规范

> Status: active
> Language: CN
> Maintainer: Project Owner
> Issue: #681
> Last updated: 2026-06-15

本文定义 Huayan 项目中 AI Skills 的准入、审查、使用、降级、归档和外部引用治理规则。

---

## 1. 定位

Skill 是 AI Agent 的执行辅助资产，只能承载受控流程、检查清单、操作步骤和项目约束。

Skill 不能替代：

- `AGENTS.md` 根入口。
- AI Project OS 制度主链。
- GitHub Issue / PR 事实源。
- Owner Gate。
- 人工验收和合并裁决。

Huayan 中所有可执行 Skill 必须位于 `.agents/skills/<skill-name>/SKILL.md`，并登记到 `docs/05-ai-project-os/skills/skills-registry.md`。

---

## 2. 生命周期

| 状态 | 含义 | 可执行性 |
|---|---|---|
| proposal | 候选 Skill，尚未通过审查 | 不可执行 |
| active | 已审查并可在边界内使用 | 可按 Registry 使用 |
| restricted | 可用但触发更严格边界 | 仅限明确 Issue / PR 范围 |
| deprecated | 不推荐继续使用，等待替代或归档 | 默认不可用于新任务 |
| archived | 只保留历史追溯 | 不可执行 |
| blocked | 存在安全、许可证、越权或事实源风险 | 禁止使用 |

状态变更必须通过 PR 完成，并在 PR 中说明原因、影响范围和回滚方式。

---

## 3. 风险等级

| 风险等级 | 说明 | Owner Gate |
|---|---|---|
| low | 文档、格式、局部检查清单，不改变工具行为 | 通常不需要 |
| medium | 影响 PR、Issue、验证或执行流程 | 按影响判断 |
| high | 影响代码修改、分支、CI、发布、安全或外部访问 | 通常需要 |
| owner-gate | 涉及外部 Skill Pack、MCP、hooks、webhook、凭据、自动合并、自动关闭、自动 release | 必须需要 |

风险等级由 Registry 登记；执行者不得在任务过程中自行降低风险等级。

---

## 4. 准入条件

active Skill 必须满足：

1. 位于 `.agents/skills/<skill-name>/SKILL.md`。
2. 在 `skills-registry.md` 中登记。
3. 文件开头包含 `name` 和 `description` 元数据。
4. 至少包含以下章节：Purpose、When to use、Inputs、Steps、Outputs、Validation、Forbidden、Blocked conditions。
5. 明确是否允许自动执行。
6. 明确是否触发 Owner Gate。
7. 不包含凭据、令牌、私有服务地址、客户数据或生产配置。
8. 不默认启用 MCP、hooks、webhook、外部 Skill Pack 或自动修复循环。
9. 不允许自动合并 PR、自动关闭 Issue 或自动 release。
10. 不把聊天内容、`.omo/` 输出或外部工具输出作为 canonical 事实源。

---

## 5. 禁用条件

出现任一情况时，Skill 必须标记为 deprecated、archived 或 blocked：

- 直接要求推送 main。
- 绕过 Issue / PR / Owner Gate。
- 默认启用外部执行链路。
- 引导写入或读取凭据、令牌、客户数据、生产数据。
- 使用 GPL-only、Commercial-only 或许可证不明的外部资产作为项目执行依赖。
- 要求自动合并、自动关闭 Issue、自动发布。
- 与 `AGENTS.md`、AI Project OS 或 Tool Adapter Policy 冲突。
- 范围过宽，无法绑定到明确 Issue / PR。

---

## 6. 外部 Skill Pack 规则

外部 Skill Pack 默认不得启用。

允许的使用方式：

1. 作为调研资料记录到 `.agents/external/` 或 `docs/05-ai-project-os/skills/`。
2. 完成许可证、安全、供应链、执行权限和数据访问审查。
3. 通过 Owner Gate。
4. 按 Huayan 本地 Skill 格式重写为 `.agents/skills/<skill-name>/SKILL.md`。
5. 在 Registry 中标记来源、风险等级和使用边界。

禁止的使用方式：

- 直接复制外部 Skill Pack 并默认启用。
- 引入外部自动执行 hook。
- 引入未审查 MCP server、webhook 或后台任务。
- 让外部 Skill Pack 改变 Huayan 的事实源、分支策略、合并策略或发布策略。

---

## 7. Registry 规则

`docs/05-ai-project-os/skills/skills-registry.md` 是 Skills 治理清单。

Registry 至少记录：Skill 名称、Category、Status、Risk、Source、Maintainer、Auto execution、Owner Gate、Validation、Governance note。

`.agents/README.md` 的 Skills 索引必须与 Registry 保持一致。若两者冲突，以 Registry 作为审查入口，但不能绕过 `.agents/README.md` 的唯一 AI 资产目录定位。

---

## 8. 变更流程

新增、修改、降级或归档 Skill 时必须：

1. 创建或关联 GitHub Issue。
2. 通过 Atomic Task Gate。
3. 检查 Owner Gate。
4. 在独立分支修改。
5. 更新 Skill 文件、Registry 和相关索引。
6. 运行本地检查。
7. 创建 PR 并写入验证证据。
8. 由人工或受控 reviewer 复核。

---

## 9. 验证要求

Skills 治理类 PR 至少记录以下验证状态：

```bash
python tools/ai-governance/check_text_encoding.py
python tools/ai-governance/check_agent_assets.py
python tools/ai-governance/check_pr_writeback.py
```

如本地环境无法运行，必须在 PR 中标记为 `NOT-RUN` 并说明原因，不能伪造 PASS。

---

## 10. 完成定义

Skills 治理任务完成必须同时满足：

```text
Issue scoped
+ Registry updated
+ Skill / index updated
+ validation evidence written back
+ PR reviewed
+ PR merged-main
+ source branch cleaned up
```

缺少任一项，不得标记 completed。

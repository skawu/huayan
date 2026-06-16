# Huayan Skills Registry

> Status: active
> Language: CN
> Maintainer: Project Owner
> Owner Issue: #681
> Applies to: `.agents/skills/*/SKILL.md`
> Last updated: 2026-06-16

本文是 Huayan / OpenHuayan AI Project OS 的 Skills 注册表与治理基线，用于统一登记、审查、约束和演进项目内 AI Agent 能力资产。

它不是简单目录清单，而是回答以下问题：

1. 当前项目允许哪些 Skill 被 Agent 识别和调用。
2. 每个 Skill 适配哪个 AI Project OS 节点。
3. 每个 Skill 是否允许自动执行、是否必须绑定 Issue / PR、是否触发 Owner Gate。
4. Skill 与 OpenSpec、OpenCode、Oh-My-OpenAgent 的关系是什么。
5. 哪些 Skill 仍需整改、降权、本地化或拆分。
6. 后续如何审查、变更和阻断不合格 Skill。

`.agents/README.md` 负责提供快速入口；本文件负责提供结构化治理事实源。二者不一致时，以本文件为准，并通过 PR 修正 `.agents/README.md`。

---

## 1. 治理目标

Huayan Skills 的目标不是堆积提示词，而是把常见工程动作沉淀为可审查、可回滚、可验证、可追责的执行能力。

| 目标 | 要求 |
|---|---|
| 可追溯 | 每个 Skill 必须能追溯到 GitHub Issue / PR / 规范文件。 |
| 可验证 | 每个执行类 Skill 必须说明最小验证要求和证据回写位置。 |
| 可控权 | Skill 不得拥有项目裁决权；Owner Gate 和人工验收仍保留最终裁决。 |
| 可降级 | 外部工具、自动化、3O 链路不可用时，必须能降级到人工流程或普通 GitHub 流程。 |
| 可演进 | Skill 的新增、升级、降级、删除必须通过 PR 记录原因、影响和回滚方式。 |

---

## 2. 事实源优先级

Skill 执行时必须遵守以下事实源顺序：

1. GitHub Issue / PR。
2. `AGENTS.md`。
3. `docs/05-ai-project-os/` 下的 canonical / canonical-draft 文档。
4. `.agents/README.md` 与本 Registry。
5. 具体 `.agents/skills/<skill>/SKILL.md`。
6. 工具输出、`.omo/`、`.opencode/`、聊天内容。

工具输出、`.omo/`、`.opencode/` 和聊天内容只能作为过程材料或线索，未经回写和 PR 合并，不得成为项目事实源。

---

## 3. Skill 生命周期

| 状态 | 含义 | 可用性 | 进入条件 | 退出条件 |
|---|---|---|---|---|
| proposal | 候选 Skill | 不可默认执行 | 有明确需求和 Issue | 审查通过后转 active / restricted，或拒绝 |
| active | 已审查，边界清晰 | 可按 Registry 使用 | 章节完整，风险可控，验证明确 | 发现越权、失效或重复时降级 |
| restricted | 可用但边界严格 | 仅限明确 Issue / PR 范围 | 涉及执行、分支、PR、发布、素材或外部工具 | 风险收敛后可转 active，风险扩大则 blocked |
| deprecated | 不推荐继续使用 | 默认不用于新任务 | 有替代 Skill 或规则过时 | 归档或删除 |
| archived | 历史保留 | 不可执行 | 仅需追溯历史 | 删除或继续归档 |
| blocked | 明确禁止 | 不可执行 | 存在安全、许可证、越权、事实源或合规风险 | 修复并重新审查后才可恢复 |

状态变更必须通过 PR 完成，并说明变更原因、影响范围、验证方式和回滚方式。

---

## 4. 风险等级

| 风险 | 典型场景 | 默认 Owner Gate | 说明 |
|---|---|---|---|
| low | 文档整理、摘要、上下文压缩、非执行建议 | 通常不需要 | 不直接修改项目状态或代码。 |
| medium | Issue / PR / 验证 / 文档迁移 / 素材处理 | 按影响判断 | 可能影响交付证据或项目记录。 |
| high | 代码修改、分支、CI、执行 Runtime、外部工具协作 | 通常需要 | 必须绑定明确 Issue / PR 范围和验证证据。 |
| owner-gate | 发布、安全、许可证、凭据、外部执行链路、高自治、多 Agent、自动化服务 | 必须需要 | 只有 Owner 或被授权 PO 代理可以裁决。 |

执行者不得在任务过程中自行降低风险等级。

---

## 5. 3O 工具体系适配原则

Huayan 当前的 3O 工具体系指：

- OpenSpec：规格化与设计任务拆解工具。
- OpenCode：执行 Runtime。
- Oh-My-OpenAgent：规划、协作、复核增强层。

3O 不是项目制度本体，只是工具适配器。Skill 与 3O 的关系如下：

```text
GitHub Issue
  -> atomic-task-gate
  -> OpenSpec / Markdown Spec（需要规格化时）
  -> OpenCode / 等价执行工具（执行）
  -> OMO / 人工 Review（规划、拆分、复核）
  -> Branch / PR / Validation / Review / Record
```

统一原则：

1. `atomic-task-gate` 是 3O 前置门禁，不得被 OpenSpec、OpenCode 或 OMO 绕过。
2. OpenSpec 不替代 Issue 模板、不替代 Owner Gate、不直接 apply 到 main。
3. OpenCode 不拥有特殊权限，不得直接推 main，不得扩大 Issue 范围。
4. OMO 不得自动合并 PR、自动关闭 Issue、扩大 Issue 范围或把 `.omo/` 输出作为事实源。
5. 外部 Skill Pack、MCP、hooks、webhook、自动修复循环默认不进入主链。

---

## 6. 执行权限模型

| Auto execution | 含义 | 要求 |
|---|---|---|
| no | 不允许自动执行，只能输出建议、审查、说明或记录 | 不得修改代码、Issue、PR、分支、发布状态。 |
| yes-scoped | 允许在明确 Issue / PR 范围内执行 | 必须有范围、验证、回写和回滚说明。 |
| manual-only | 只能由人工执行，Agent 可辅助检查清单 | 发布、安全、许可证和高风险裁决优先使用。 |
| blocked | 禁止执行 | 仅可保留历史说明或风险记录。 |

---

## 7. Owner Gate 触发条件

出现以下任一情况，必须触发 Owner Gate：

1. 涉及发布、版本号、tag、release note、发布资产。
2. 涉及安全边界、凭据、证书、API token、生产配置、客户数据。
3. 涉及许可证判断，尤其是 GPL-only、AGPL、Commercial-only、许可证不明组件。
4. 引入或启用外部 Skill Pack、MCP、hooks、webhook、自动化服务。
5. 启用高自治、多 Agent 高成本执行、自动修复循环。
6. 修改 AI Project OS 制度边界、工具适配策略、事实源规则。
7. 扩大 Issue 范围或将 Parent / Epic 直接推进执行。

Owner Gate 只能记录和执行人工裁决，不得由 Agent 自批。

---

## 8. Registry 字段定义

| 字段 | 说明 |
|---|---|
| Skill | `.agents/skills/<skill>/SKILL.md` 的目录名。 |
| OS Node | 对应 AI Project OS 抽象节点。 |
| Category | Core / Workflow / Planning / Review / Governance / Debug / Utility / Design / Migration。 |
| Status | proposal / active / restricted / deprecated / archived / blocked。 |
| Risk | low / medium / high / owner-gate。 |
| Source | local / local-adapted / external-reference。 |
| 3O relation | 与 OpenSpec / OpenCode / OMO 的关系。 |
| Auto execution | no / yes-scoped / manual-only / blocked。 |
| Owner Gate | not-required / conditional / required。 |
| Evidence | 最低证据要求。 |
| Boundary | 最关键的禁止或边界说明。 |
| Review note | 当前治理备注或整改方向。 |

---

## 9. Skills Registry

| Skill | OS Node | Category | Status | Risk | Source | 3O relation | Auto execution | Owner Gate | Evidence | Boundary | Review note |
|---|---|---|---|---|---|---|---|---|---|---|---|
| atomic-task-gate | Gate | Planning | active | medium | local | 3O 前置门禁 | no | conditional | Issue gate comment | 不直接改文件，不替代 Owner Gate | 内容合理，作为 OpenSpec / OpenCode / OMO 前置判断。 |
| audit | Review / Record | Governance | restricted | high | local | 3O 后置审计 | no | conditional | Audit report / review evidence | 只输出证据和风险，不替代裁决 | 与 code-review 有重叠，应定位为合并后或治理审计。 |
| branch-cleanup | Change / Record | Governance | restricted | high | local | PR 后置清理 | yes-scoped | conditional | Branch deletion evidence | 只处理已合并 PR 源分支 | 边界清晰，可保留。 |
| branch-lifecycle | Change | Workflow | restricted | high | local | 支撑 OpenCode 分支流程 | yes-scoped | conditional | Branch status evidence | 不直接推 main，不使用无授权 force push | 需补充冲突、rebase 失败、push 风险边界。 |
| code-review | Review | Review | active | medium | local | OMO / 人工 review 适配 | no | conditional | Review comment | 只复核 PR 范围，不合并 | 与 audit 拆清：PR 合并前复核。 |
| coding | Execution | Core | restricted | high | local | OpenCode 执行约束 | yes-scoped | conditional | Build / test / task validation | 仅限已通过 Atomic Task Gate 的 Issue | 内容基本合理。 |
| context-pruning | Plan / Record | Utility | active | low | local | 3O 上下文治理 | no | not-required | Summary check | 不能改变事实源 | 内容偏长但不越权。 |
| debug-radar | Execution / Validation | Debug | active | medium | local | OpenCode 调试辅助 | yes-scoped | conditional | Repro / logs / fix evidence | 不删除错误处理来掩盖失败 | 需补齐 GitHub write-back、Forbidden 和 Stop conditions。 |
| docs-migration | Change / Record | Migration | active | medium | local | 文档执行辅助 | yes-scoped | conditional | Link / encoding checks | 仅限窄范围迁移 | 边界清晰。 |
| docs-whisperer | Review | Review | active | low | local | 文档 review 辅助 | no | not-required | Documentation review evidence | 不改变文档含义 | 需补齐 Validation 和 Stop conditions。 |
| git-commit | Change | Core | restricted | medium | local | OpenCode 提交辅助 | no | conditional | Commit diff review | 不绕过 PR | 建议定位为提交建议；实际提交需在授权分支内。 |
| issue-gardener | Work Item | Workflow | restricted | medium | local | Issue 元数据治理 | no | conditional | Issue state evidence | 默认只建议，授权后才修改元数据 | 当前需降权整改。 |
| issue-splitter | Work Item / Plan | Planning | active | low | local | OpenSpec / OMO 拆分前置 | no | not-required | Split proposal | 不直接执行子任务 | 与 atomic-task-gate、planning 互补。 |
| issue-triage | Work Item | Planning | active | low | local | 接手前分流 | no | not-required | Intake comment | 不从聊天补全验收标准 | 内容合理。 |
| light-omo-workflow | Plan / Execution / Review | Workflow | restricted | high | local | 3O 主流程组织 | yes-scoped | required | Runbook checklist | 不启用高自治，不自动合并 | 正确把 Atomic Task Gate 放在 3O 之前。 |
| local-validation | Validation | Core | active | medium | local | PR 前本地验证 | yes-scoped | conditional | Validation log | 不用 CI 替代本地验证 | 与 validation 拆清：本地执行版。 |
| omo-review | Review | Review | restricted | high | local | OMO 受控 review | no | required | Review evidence | 不合并、不关闭、不替代 Owner Gate | 内容合理。 |
| opencode-execution | Execution | Core | restricted | high | local | OpenCode 执行约束 | yes-scoped | required | Diff + validation evidence | 不直接推 main，不启用外部链路 | 3O Execution 核心 Skill。 |
| owner-gate | Gate | Governance | active | owner-gate | local | 3O 上位人工门禁 | manual-only | required | Owner Gate record | 只能记录和执行裁决，不得自批 | 必须保留。 |
| planning | Plan | Planning | active | low | local | OpenSpec / OMO 规划前置 | no | not-required | Plan comment | 正式证据必须回写 GitHub | 需修正 `.omo/evidence/` 作为正式证据的表述。 |
| pr | Change / Record | Workflow | restricted | high | local | OpenCode 交付出口 | no | conditional | PR body + validation | 不自行合并 | 内容合理。 |
| pr-narrator | Record | Workflow | active | low | local | PR 记录增强 | no | not-required | PR body check | 只生成或更新 PR body，不改变状态 | 与 pr 拆清边界。 |
| qt-cmake-qml-debug | Execution / Validation | Debug | active | medium | local | Qt 专项调试 | yes-scoped | conditional | Build / log evidence | 不绕过 QML / CMake 验证 | 需补齐 Forbidden 和 Stop conditions。 |
| release-executor | Release / Gate | Workflow | restricted | owner-gate | local | 发布人工门禁流程 | manual-only | required | Release checklist | 不自动 tag，不自动 release，不跳过人工验收 | 高风险，需补充禁止项。 |
| repo-cartographer | Record | Utility | active | low | local | 仓库理解辅助 | no | not-required | Map output | 不作为架构事实源直接覆盖规范 | 应明确只输出结构地图。 |
| retrospective-bot | Record / Improve | Workflow | active | low | local | 复盘辅助 | no | not-required | Retrospective notes | 治理修改必须另开 PR | 需补齐 Forbidden 和 Stop conditions。 |
| screen-recording | Validation / Record | Utility | restricted | medium | local | 发布 / UI 证据辅助 | no | conditional | Asset provenance | 不提交含隐私、路径、终端、客户数据的素材 | 需补齐隐私和提交路径规则。 |
| screenshot-capture | Validation / Record | Utility | restricted | medium | local | 发布 / UI 证据辅助 | no | conditional | Asset provenance | 不提交含隐私、路径、终端、客户数据的素材 | 需补齐隐私和提交路径规则。 |
| spec-aligner | Spec / Review | Review | active | medium | local | OpenSpec / Markdown Spec 对齐 | no | conditional | Spec alignment evidence | 不直接改 canonical 规范事实源 | 内容较强，需强调只输出对齐建议。 |
| ui-ux-pro-max | Design / Review | Design | restricted | medium | local-adapted | UI/UX 设计辅助 | yes-scoped | conditional | Design artifact + review | 必须绑定 Issue、素材授权和 Huayan 技术栈 | 当前过宽，需本地化为 Qt/QML 工业 UI Skill。 |
| validation | Validation | Core | active | medium | local | 通用验证规则 | yes-scoped | conditional | Validation log | 不伪造、不跳过、不混淆失败分类 | 与 local-validation 拆清：规则层。 |

---

## 10. 当前治理判断

| 判断项 | 结论 |
|---|---|
| 是否建议删除 Skill | 暂不删除。 |
| 是否全部可自由使用 | 否。必须按 Status、Risk、Auto execution 和 Owner Gate 控制。 |
| 是否与 3O 冲突 | 总体不冲突；3O 必须服从 Atomic Task Gate 和 Owner Gate。 |
| 当前最大问题 | 部分 Skill 边界不够企业级，尤其是 `ui-ux-pro-max`、`issue-gardener`、`planning`、`release-executor`。 |
| 当前执行策略 | 保留 Registry，按整改队列逐项修正。 |

---

## 11. P1 整改队列

| 优先级 | Skill | 整改目标 | 接收标准 |
|---|---|---|---|
| P1 | ui-ux-pro-max | 本地化裁剪为 Huayan Qt/QML 工业 UI Skill | 移除 Web/Mobile 多栈默认口径，聚焦 Qt/QML、SCADA/HMI、工业设计、Designer/Runtime。 |
| P1 | issue-gardener | 降低 Issue 元数据修改权限 | 默认只输出建议；只有明确授权或 Owner Gate 后才修改 label/milestone/assignee。 |
| P1 | planning | 修正 `.omo/` 证据源表述 | `.omo/` 仅为过程输出；正式证据回写 GitHub Issue / PR。 |
| P1 | release-executor | 强化发布禁止项 | 明确不得自动 tag、自动 release、跳过人工验收或 Owner Gate。 |
| P1 | branch-lifecycle | 强化分支高风险边界 | rebase 冲突、push 风险、非快进、复杂冲突必须停止并回写。 |

---

## 12. P2 整改队列

| 优先级 | Skill | 整改目标 |
|---|---|---|
| P2 | audit / code-review | 拆清职责：PR 前 review vs 合并后治理审计。 |
| P2 | validation / local-validation | 拆清职责：规则层 vs 本地执行层。 |
| P2 | pr / pr-narrator | 拆清职责：PR 生命周期 vs PR 正文生成。 |
| P2 | screen-recording / screenshot-capture | 补齐素材隐私、路径、提交前审查和禁止项。 |
| P2 | debug-radar / qt-cmake-qml-debug | 补齐 Forbidden、Stop conditions、GitHub 回写。 |
| P2 | repo-cartographer / retrospective-bot | 补齐不替代事实源、治理修改另开 PR 的禁止项。 |

---

## 13. 准入检查清单

新建或升级 Skill 前，必须满足：

- [ ] 有关联 GitHub Issue。
- [ ] 有清晰 Purpose。
- [ ] 有 When to use。
- [ ] 有 Inputs / Outputs。
- [ ] 有 Steps。
- [ ] 有 Validation。
- [ ] 有 Forbidden。
- [ ] 有 Blocked / Stop conditions。
- [ ] 已登记 Status、Risk、Source、Auto execution、Owner Gate。
- [ ] 不包含凭据、生产配置、客户数据。
- [ ] 不默认启用外部 Skill Pack、MCP、hooks、webhook、自动修复循环。
- [ ] 不允许自动合并 PR、自动关闭 Issue、自动发布。
- [ ] 与 OpenSpec、OpenCode、OMO 的关系已说明。
- [ ] 已说明回滚或降级方案。

---

## 14. 审查节奏

| 场景 | 审查动作 |
|---|---|
| 新增 Skill | 必须更新本 Registry，并通过 PR 审查。 |
| 修改 Skill 执行权限 | 必须说明风险变化和 Owner Gate 影响。 |
| 引入外部 Skill Pack | 必须先进入 external-reference，不得直接进入 active。 |
| 修改 3O 适配策略 | 必须同步检查 Tool Adapter Policy / Registry。 |
| 发布前 | 至少检查 restricted / owner-gate Skill 是否有未收口风险。 |
| 每个里程碑结束 | 执行一次 Skills Registry 漂移检查。 |

---

## 15. 与检查脚本的关系

`tools/ai-governance/check_agent_assets.py` 应逐步覆盖以下检查：

1. `.agents/README.md` 与本 Registry 的 Skill 名称一致。
2. Registry 中的 Skill 在 `.agents/skills/` 下存在对应目录。
3. 每个 `SKILL.md` 包含必要章节。
4. restricted / owner-gate Skill 不允许缺失 Forbidden 和 Stop conditions。
5. 外部引用不得未经登记进入 `.agents/skills/`。

检查脚本可先 advisory，再逐步进入 strict。

---

## 16. 完成定义

Skills Registry 达到可接受状态必须满足：

1. 31 个 Skill 均登记完整。
2. Status、Risk、Auto execution、Owner Gate 无缺项。
3. P1 队列完成整改。
4. `.agents/README.md`、实际目录和本 Registry 三方一致。
5. CI smoke 至少能检查 Registry 漂移。
6. 外部 Skill Pack 仍保持默认不启用。
7. 所有高风险 Skill 有清晰停止条件和回写要求。

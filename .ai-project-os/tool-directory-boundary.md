# Huayan AI 与工具适配目录边界

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-06-15
> Issue: #697, #681, #687

## 1. 目标

本文明确 Huayan 仓库中 AI 资产、AI Project OS 制度、OpenSpec、OMO 和其他工具适配目录的事实源边界，避免出现多事实源、工具输出覆盖制度、外部工具链绕过 Owner Gate 等问题。

## 2. 核心结论

```text
AGENTS.md 是 AI Agent 唯一根入口。
.agents/ 是唯一 AI 资产主目录。
docs/05-ai-project-os/ 是 AI Project OS 制度事实源。
openspec/ 是工具适配工作区，不是 GitHub Issue / PR 的替代物。
.omo/ 是工具适配或过程材料，不是 canonical 文档事实源。
```

任何工具输出只有通过以下路径之一才可以成为项目事实源：

1. 进入 GitHub Issue / PR，并被项目流程接受。
2. 通过 PR 写入 canonical 或 canonical-draft 文档。
3. 通过 Owner Gate 明确批准为可执行规范。

## 3. 目录职责

| 目录 / 文件 | 职责 | 是否事实源 | 规则 |
|---|---|---|---|
| `AGENTS.md` | AI Agent 唯一根入口与紧凑规则索引 | 是 | 所有 Agent 必须先读 |
| `.agents/` | AI 资产主目录，包含 rules、skills、templates 等 | 是，但只能作为 AI 资产事实源 | 不替代 docs 制度正文 |
| `docs/05-ai-project-os/` | AI Project OS 制度、执行协议、工具适配政策 | 是 | 工具无关制度主链 |
| `openspec/` | OpenSpec 相关工具工作区或草案 | 否，除非经 PR 纳入 docs 或 Issue | 不得绕过 GitHub Issue / PR |
| `.omo/` | OMO 过程材料、适配记录或历史输出 | 否 | 不得覆盖 canonical 文档 |
| 外部 Skill Pack | 外部参考资料 | 否 | 默认不得启用，需 Owner Gate |

## 4. OpenSpec 边界

OpenSpec 可用于需求结构化、spec 草案和评审辅助，但必须遵守：

1. Spec 不自动成为开发任务。
2. 开发任务仍以 GitHub Issue 为事实源。
3. 代码实现仍以 PR 为事实源。
4. Spec 与 Issue 冲突时，以当前 GitHub Issue / PR 和 canonical 文档为准。
5. 需要长期保留的规范内容必须通过 PR 进入 `docs/`。

## 5. OMO 边界

`.omo/` 可作为轻量过程记录、工具输出或历史材料，但必须遵守：

1. `.omo/` 不作为 AI Agent 初始化入口。
2. `.omo/` 不作为 Worker 直接领取任务入口。
3. `.omo/` 输出不能覆盖 `AGENTS.md`、`.agents/` 或 `docs/05-ai-project-os/`。
4. 有价值的结论必须转写到 Issue / PR 或 docs 后才生效。
5. 过期内容应作为 archive / traceability，而不是当前执行规则。

## 6. 外部工具和外部 Skill 边界

以下能力默认不得启用：

- MCP server；
- hooks；
- webhook；
- 外部 Skill Pack 自动执行；
- 自动修复循环；
- 自动合并；
- 自动关闭 Issue；
- 未审查的 CodeGraph / 外部索引；
- 未审查的凭据、令牌、网络权限。

如确有需要，必须满足：

1. 独立 Issue 说明目的、范围、风险和回滚方式。
2. Owner Gate 明确批准。
3. 许可证和安全边界已审查。
4. 工具默认关闭，按任务显式启用。
5. 执行结果回写 Issue / PR。

## 7. 与 Skills 专项治理的关系

#681 负责 Skills 的准入、索引、外部引用、格式和验证门禁。

本文只定义仓库目录层面的事实源边界，不重复审查每个 Skill 的内容。

## 8. Worker 执行规则

AI Worker 接手任务时必须按以下顺序确认事实源：

1. `AGENTS.md`。
2. `.agents/README.md` 和 `.agents/rules/`。
3. `docs/05-ai-project-os/`。
4. 当前 GitHub Issue。
5. 当前 PR。
6. 相关 canonical / canonical-draft 文档。

不得直接从 `.omo/`、`openspec/`、archive 文档或聊天摘要领取实现任务。

## 9. 本轮不做范围

- 不移动 `.agents/`、`openspec/`、`.omo/` 目录。
- 不启用外部 Skill Pack。
- 不新增 MCP、hooks、webhook。
- 不改变 GitHub Issue / PR 事实源规则。
- 不替代 #681 Skills 专项治理。

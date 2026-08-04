# Huayan Skill 模板

> 用途：创建或重构 `.agents/skills/<id>/SKILL.md`。质量由职责清晰、路由正确、可验证输出和停止条件衡量，不使用字节数、固定步骤数或形式化 QA 数量作为门槛。

## 适用资产

### Active / Restricted / Manual-only Skill

Front matter 必须包含：

```yaml
---
name: <registry skill id>
description: <one-line responsibility and boundary>
---
```

正文必须具备：

1. `Purpose`
2. `When to use`
3. `Inputs`
4. `Outputs`
5. `Steps`
6. `Validation`
7. `GitHub write-back`
8. `Forbidden`
9. `Stop conditions`

Steps 数量由真实职责决定，不为凑数。QA Scenario 只在能够提供有效正/负向场景时添加；优先进入机器 fixture 或明确人工验收，不要求所有 Skill 固定包含 QA 章节。

### Redirected Skill

Redirect 使用专用简版，Front matter 必须包含旧 ID 和目标：

```yaml
---
name: <legacy-id>
description: Compatibility redirect to <target-id>.
replaced_by: <target-id>
---
```

正文只需要：

1. `Purpose`
2. `Redirect`
3. `Forbidden`

Redirect 不得保留独立 Steps、命令、分类、QA、完成定义或继续扩展；Registry 必须声明 `status=redirected` 和相同 `replaced_by`。

## 质量门禁

- [ ] `name` 与 Registry ID 一致；
- [ ] `description` 清楚说明唯一职责和不负责内容；
- [ ] 使用场景与 Registry route/conditional trigger 一致；
- [ ] Inputs 说明正式事实源、机器事实和必要 Gate；
- [ ] Outputs 可验证，不使用“完成”“正常”等空泛结果；
- [ ] Steps 没有复制其他 Owner 的职责；
- [ ] Validation 能验证本 Skill 的交付，不建立平行项目门禁；
- [ ] GitHub write-back 明确正式记录位置；
- [ ] Forbidden 与 Stop conditions 能阻止范围、权限和事实漂移；
- [ ] 工具命令不冒充产品事实、任务事实或默认技术路线；
- [ ] 不绑定非 canonical Adapter、私有目录或特定 Agent，除非 Registry 条件明确要求；
- [ ] Redirect 目标存在、可执行、无环且正文为简版；
- [ ] 不使用文件大小、固定步骤数量或固定 QA 数量衡量质量。

## Active Skill 模板

```markdown
---
name: <skill-id>
description: <one-line responsibility and boundary>
---

# <skill-id>

## Purpose

说明唯一职责、为什么存在、明确不负责什么。

## When to use

列出 Registry route 或 conditional trigger 对应的使用条件；说明不应加载的场景。

## Inputs

列出 GitHub Issue/PR、Route、Gate、语义事实、机器事实、环境和其他必需输入。

## Outputs

列出可验证交付、状态枚举、证据和限制。

## Steps

1. 按真实职责编写步骤；
2. 不复制其他 Skill Owner 的判定、验证或权限；
3. 步骤数量以完成职责所需为准。

## Validation

说明如何确认本 Skill 的输出、范围和状态一致。

## GitHub write-back

说明必须回写当前 Issue/PR 的字段、格式和附件指针。

## Forbidden

列出不能执行的动作、越权和错误事实来源。

## Stop conditions

列出事实冲突、Owner Gate、权限、范围、依赖和环境阻断。
```

## Redirect Skill 模板

```markdown
---
name: <legacy-id>
description: Compatibility redirect to <target-id>.
replaced_by: <target-id>
---

# <legacy-id>

## Purpose

说明保留旧调用名称的兼容原因。

## Redirect

所有调用转交 `.agents/skills/<target-id>/SKILL.md`。

## Forbidden

不得保留或新增独立执行逻辑、命令、QA 或完成定义。
```

## QA 与 Fixture 指南

- 规则分支、解析器、状态机和失败关闭逻辑应优先使用机器负向 fixture；
- 权限、交互、视觉或人工审查流程可以提供明确人工场景；
- 场景必须验证真实风险，不能只为满足模板而添加；
- 示例和 fixture 是验证资产，不是第二套规范。

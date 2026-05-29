# Skill 模板

> 所有 Skill 必须遵循此模板，通过质量门禁方可被索引。

## 质量标准（门禁）

- [ ] Purpose 章节存在且说明为什么需要此 Skill
- [ ] When to use 章节存在且说明触发条件
- [ ] Inputs 章节存在且列出所需参数
- [ ] Outputs 章节存在且说明可验证产出
- [ ] Steps 章节存在且 ≥ 3 个步骤
- [ ] QA Scenarios 章节存在且 ≥ 1 个场景
- [ ] 文件大小 ≥ 1KB

---

## 模板结构

```markdown
---
name: <skill-name>
description: <one-line description>
---

## Purpose

为什么需要这个 Skill

## When to use

什么情况下应该加载此 Skill（触发条件）

## Inputs

需要的输入参数/上下文

## Outputs

执行后的产出物 + 证据路径

## Steps

1. 第一步
2. 第二步
3. 第三步

## QA Scenarios

### Scenario: [场景名称]
- **Tool**: 使用的工具
- **Preconditions**: 前置条件
- **Steps**: 验证步骤
- **Expected Result**: 预期结果
- **Evidence**: 证据保存路径
```

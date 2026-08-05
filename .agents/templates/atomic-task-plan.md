# Atomic Task Plan 回写模板

> 用途：Atomic Task Gate 通过后，在当前 GitHub Issue/PR 回写可执行计划。Route 与验证 Profile 必须从 `.agents/registry.json` 原样读取，不在模板中固定通用命令。

## 任务结论

- Issue：#<编号>
- Registry source：`.agents/registry.json@<commit-or-branch>`
- Route ID：<精确复制 task_routes[].id；不可自造>
- Validation profile：<精确复制该 route.validation_profile>
- Atomic Task Gate：PASS / BLOCKED
- Owner Gate：not-required / required / pending / blocked
- 当前分支：<branch>
- Base / Head：<base> / <head 或 planned>
- Machine precheck：PASS / <check_atomic_issue.py 稳定错误码>

## 执行范围

| 项 | 内容 |
|---|---|
| 目标 | <一句话目标> |
| 涉及模块 | <模块或目录> |
| 允许修改范围 | <文件或目录清单> |
| 禁止修改范围 | <明确排除项> |
| 验收标准 | <Issue 中可验证标准摘要> |

## 事实源与路由资产

- 语义事实源：<route + Issue 要求的最小已生效事实>
- 机器事实源：<代码 / Schema / CMake / 测试 / manifest 等>
- 必需 Rule / Skill：<registry route.rules / route.skills>
- 命中的条件 Rule / Skill：<id + when；无则写无>
- Cross-cutting Rule：<按触发条件列出>
- Memory：<仅在明确需要时列出主题与来源；否则无>

## 依赖与冲突

- 前置 Issue / PR：<none 或编号与 merged-main 状态>
- 开放 PR 冲突：<none 或编号和范围>
- 文件/章节所有权：<多人或并发任务时填写>
- 不可并行项：<无或具体原因>

## 执行步骤

1. <步骤一>
2. <步骤二>
3. <步骤三>

## Validation Plan

- Profile：<必须与上方 Validation profile 完全一致>
- Canonical source：<profile canonical_source>
- Required checks：
  - <从 profile 复制的 Check ID / 精确方法>
- Task-specific checks：
  - <Issue 补充的启动、视觉、Schema、安装、手工等检查>
- Environment / Scope：<OS、工具、Scope、target>
- NOT-RUN policy：缺失环境时记录原因、影响、分类和风险；不得伪造 PASS 或 Ready
- Evidence location：当前 GitHub Issue/PR；日志、截图和 artifact 只作附件指针

## Stop conditions

- <route stop condition>
- <Issue 特有阻断>
- <需要 Owner Gate 或事实裁决的情形>

## 风险与降级

- 风险：<无或具体风险>
- 降级/回退：<不改变语义的安全方案；无则写无>
- 失败分类预期：regression / pre-existing-defect / environment / infrastructure / n/a

## 首次回写前机器预检

1. 将包含 Issue 目标、范围、非范围、验收标准、依赖、停止条件和 Gate 字段的完整草稿保存为 UTF-8 文件；
2. 执行：

```bash
python tools/ai-governance/check_atomic_issue.py --file <preflight-file> --open-pr-check <clear|none|no-overlap>
```

3. 自造 Route、未知 Profile、Route/Profile 错配、claimable unresolved 或其他错误必须修正后再回写；
4. checker 非零退出时不得创建实现分支或声明 claimable。

## 回写要求

- 实现、范围变化、阻断和结果写回当前 Issue/PR；
- PR 必须引用本 Issue，并包含范围、非范围、变更文件、验证证据、限制和 Owner Gate；
- `validation` 按 Profile 执行并使用统一 Evidence Rule；
- required check 为 FAIL、NOT-RUN 或 BLOCKED 时不得声明 Ready，除非有当前 Owner 对该具体门禁的书面豁免；
- Chat 仅返回简短摘要和 GitHub 指针。

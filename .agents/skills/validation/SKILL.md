---
name: validation
description: Canonical Huayan validation owner that executes the Registry profile, classifies failures, and writes auditable evidence to the current GitHub Issue or PR.
---

# validation

## Purpose

为所有 Huayan 任务提供唯一、工具中立、可审计的最终验证流程。

本 Skill 是项目唯一 active Validation Owner。它从 `.agents/registry.json` 读取当前 route 的 validation profile，并结合 Issue 验收标准和 task-specific checks 决定验证范围；Coding、Debug、Review 和 Adapter 不得维护平行完成定义。

## When to use

- 实现完成、创建或更新 PR 前；
- Review 要求补充或重跑验证；
- 治理、正式文档、C++、QML、CMake、发布或其他 route 需要形成正式证据；
- 环境或基础设施失败需要准确分类，而不是笼统解释。

## Inputs

| 输入 | 来源 | 要求 |
|---|---|---|
| Issue / PR | GitHub | 目标、范围、非范围、验收标准和 Owner Gate |
| Route ID | Registry | 唯一任务路由 |
| Validation profile | Registry | `required_checks` 与 canonical source |
| Evidence rule | `.agents/rules/evidence-format.md` | Active、工具中立的统一记录契约 |
| Base / Head | GitHub / Git | 可复核提交或分支基线 |
| Changed files | Diff | 与允许范围逐项对应 |
| 平台与工具 | 当前环境 | OS、工具版本、可用性和限制 |
| Scope / target | Issue / 构建指南 | 与任务产品或构建范围一致 |
| Task-specific checks | Issue | 启动、视觉、手工、Schema、安装或其他验收 |
| 调试结果 | Coding / Debug | 仅作为输入，不替代最终验证 |

## Outputs

- 每个 required check 与 task-specific check 的统一证据条目；
- 总体结果：`PASS` / `FAIL` / `NOT-RUN` / `BLOCKED`；
- 失败分类：`regression` / `pre-existing-defect` / `environment` / `infrastructure` / `n/a`；
- Ready 判断、Draft 保持原因或 Owner 豁免指针；
- 当前 Issue/PR 中可复核的正式证据；
- 日志、报告、截图或 artifact 的受控指针和已知限制。

## Steps

1. **读取任务、Profile 与 Evidence Rule**
   - 读取根契约、当前 Issue/PR、Route ID 和 Registry validation profile；
   - 读取 active `.agents/rules/evidence-format.md` 作为统一记录字段和正式证据位置契约；
   - 从 profile 获取 required checks，不自行发明默认构建、测试或编码命令；
   - 补充 Issue 明确要求的 task-specific checks。

2. **核对基线与范围**
   - 记录 base、head、changed files、平台、Scope 和工具版本；
   - 将每个 changed file 映射到允许范围；
   - 范围漂移、依赖未合并或事实冲突时标记 `BLOCKED`，不继续宣称完成。

3. **建立执行顺序**
   - 按 profile 和任务依赖确定检查顺序；
   - 构建失败时只跳过依赖该构建产物的测试、启动或打包；
   - diff、编码、Registry、静态范围、安全等独立检查在安全可行时继续执行；
   - 任何跳过项必须记录 `NOT-RUN` 或 `BLOCKED` 及原因。

4. **执行 Required Checks**
   - 使用 profile 规定的精确命令或检查方法；
   - C++、QML、CMake 和 release 默认使用统一构建入口与任务 Scope；
   - raw CMake/CTest 只有在 profile、统一构建指南或明确诊断任务允许时才可使用；
   - 人工或连接器检查必须说明方法和可复核对象。

5. **执行 Task-specific Checks**
   - 按 Issue 验收启动、UI 状态、视觉、Schema、安装树、文档结构、发布制品或手工检查；
   - 无运行环境时记录 NOT-RUN，不使用截图、旧日志或 CI 状态冒充本次执行。

6. **记录证据**
   - 每项记录 Check ID、Method、Environment、Expected、Actual、Result、Classification、Evidence 和 Limitation；
   - 精确保留命令/方法、退出码、关键计数和制品位置；
   - 长日志只给摘要与 artifact/日志指针，不泄露凭据或敏感数据。

7. **分类失败**
   - `regression`：由本次变更引入或直接暴露；
   - `pre-existing-defect`：在可比较基线中已存在，并有当前 Issue/机器证据；
   - `environment`：本地工具、Kit、依赖、权限或运行环境缺失；
   - `infrastructure`：Runner、Actions、网络服务、配额或平台执行链未实际运行；
   - `quota-limited`、`runner-no-steps` 等只作为 infrastructure 原因，不建立平行一级枚举。

8. **形成总体结论**
   - 全部 required checks 与验收检查 PASS，且无未裁决 Gate：总体 PASS；
   - 任一 required check FAIL：总体 FAIL；
   - required check 无法执行：总体 NOT-RUN 或 BLOCKED；
   - required check 为 FAIL、NOT-RUN 或 BLOCKED 时不得声明 ready-for-merge，除非当前 Owner 对该具体门禁有书面豁免。

9. **GitHub 回写**
   - 将证据表、总体结论、限制和 Ready 判断写回当前 Issue/PR；
   - 修复后只重跑受影响检查和必要依赖链，同时保留前次失败审计记录；
   - Chat 只输出摘要和 GitHub 指针。

## Validation

验证本 Skill 自身执行完整性：

- Route ID 与 validation profile 可追溯；
- Evidence Rule 已读取且字段未被工具专属格式覆盖；
- required checks 来自 Registry，而不是本 Skill 的固定命令；
- changed files 与范围已核对；
- 每个 required/task-specific check 均有结果；
- 失败使用统一分类并有证据；
- NOT-RUN/BLOCKED 说明缺失能力、影响和风险；
- Ready 判断与检查结果一致；
- 正式证据已写入当前 GitHub Issue/PR。

## GitHub write-back

推荐统一格式：

```markdown
## Validation Evidence

- Task / Route: #<issue> / <route-id>
- Profile: <profile-id>
- Base / Head: <base> / <head>
- Environment: <OS, tools, Scope>

| Check ID | Method | Expected | Actual | Result | Classification | Evidence / Limitation |
|---|---|---|---|---|---|---|
| <id> | <command or method> | <expected> | <exit code / summary> | PASS/FAIL/NOT-RUN/BLOCKED | <class> | <pointer / limit> |

- Overall: PASS / FAIL / NOT-RUN / BLOCKED
- Ready: yes / no
- Owner waiver: none / <link>
```

本地日志、`build/reports/**`、截图和 Adapter 临时目录只能作为附件；GitHub 回写才是正式任务证据。

## Forbidden

- 自行发明与 Registry profile 无关的通用默认命令；
- 将裸 CMake/CTest、固定构建目录、特定 LSP 或特定产品 smoke 设为所有任务强制流程；
- 因 CI 存在而跳过 required local/task checks；
- 构建失败后跳过所有独立安全、diff、编码或静态检查；
- 把红色 Actions 状态自动归类为 regression，或把 0-step Runner 失败解释为内容 PASS；
- 伪造退出码、日志、截图、测试计数或环境；
- 修改测试、断言、检查器或被测代码来掩盖失败；
- 在证据中输出凭据、客户数据、生产配置或完整敏感日志；
- required check 未通过且无 Owner 豁免时声明 Ready。

## Stop conditions

- Registry、route、profile 或 Issue 验收标准缺失/互斥；
- base/head 或 changed files 无法确定；
- 需要未批准凭据、网络、生产环境、自托管 Runner 或外部工具；
- 失败来源无法在当前证据下可靠分类；
- 验证要求会改变产品、架构、构建实现或测试语义；
- 存在未裁决 Owner Gate、开放 review 阻断或依赖冲突。

## 3O alignment

- Coding 和 Debug 只提供变更与诊断输入；
- Validation 执行唯一最终 profile 并形成正式证据；
- Code Review 审查证据充分性，不重新成为验证 Owner；
- GitHub Issue/PR 是正式事实源，工具目录和 Adapter 只承载附件。

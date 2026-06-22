# CI/CD 策略

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Issue: #622, #634

本文定义 Huayan CI/CD 管线架构、分支策略映射、触发规则、workflow 命名规范和工作流所有权矩阵。

---

## 1. 管线架构

CI/CD 管线分为三个阶段：Build Stage、Test Stage、Gate/Release Stage。每个阶段有明确的职责和门禁条件，硬性阻断（hard gate）确保失败的检查必须修复后方可通过。

### 1.1 架构总览

```
[Feature Branch]          [main Branch]           [Release Branch]
      │                       │                        │
      ▼                       ▼                        ▼
┌──────────────┐      ┌──────────────┐          ┌──────────────┐
│ Build Stage  │      │ Build Stage  │          │ Build Stage  │
│              │      │              │          │              │
│ cmake conf   │      │ cmake conf   │          │ cmake conf   │
│ cmake build  │      │ cmake build  │          │ cmake build  │
│ encoding chk │      │ encoding chk │          │ encoding chk │
└──────┬───────┘      └──────┬───────┘          └──────┬───────┘
       │                     │                         │
       ▼                     ▼                         ▼
┌──────────────┐      ┌──────────────┐          ┌──────────────┐
│ Test Stage   │      │ Test Stage   │          │ Test Stage   │
│              │      │              │          │              │
│ ctest        │      │ ctest        │          │ ctest        │
└──────────────┘      └──────┬───────┘          └──────┬───────┘
                            │                         │
                            ▼                         ▼
                     ┌──────────────┐          ┌──────────────┐
                     │Gate/Release  │          │Gate/Release  │
                     │              │          │              │
                     │PR merge gate │          │tag & release │
                     │review apprvl │          │publish       │
                     └──────────────┘          └──────────────┘
```

### 1.2 各阶段职责

| 阶段 | 职责 | 执行内容 | 硬性门禁条件 |
|------|------|----------|-------------|
| Build | 验证代码可编译、编码合规 | cmake configure + cmake build + text encoding check | 所有步骤必须通过，不得有编译错误 |
| Test | 验证功能正确性 | ctest --output-on-failure | 所有测试必须通过，不得删除测试 |
| Gate/Release | 门禁检查与发布 | 状态检查汇总 + review approval + 发布（release 分支） | 所有 required check 通过 + review 批准 |

### 1.3 构建加速策略

- **ccache**：Linux 构建使用 ccache 加速，PR 构建复用 main 分支缓存
- **sccache**：Windows 构建使用 sccache 加速
- **路径分类**（`ci.yml`）：按变更路径选择验证级别，避免不必要的完整构建
  - `docs-assets-only`：仅文档/SVG/XML检查
  - `qml-only`：轻量构建（仅 Ubuntu）
  - `shared-core` / `runtime`：标准双平台构建 + CTest
  - `default`：标准双平台构建 + CTest
  - `release-deploy`：全流水线

### 1.4 测试执行策略

单元测试和集成测试在 Test Stage 中顺序执行，不分离。当前测试量小（9 tests），分离增加复杂度无收益。当测试数量显著增长时，可重新评估分离策略。

---

## 2. 分支策略映射

| 分支类型 | 触发事件 | 执行阶段 | 必需检查 |
|----------|----------|----------|----------|
| feature/* | PR opened/synchronized/reopened | Build → Test | build passes, encoding check, ctest passes |
| feature/* | PR merge to main | Gate | required status checks + review approval + source branch auto-delete |
| main | push（补充触发） | Build + Test（全量组合） | build passes, encoding check, ctest passes |
| main | PR merge | Gate | required status checks + review approval |
| release/* | tag push | Build → Test → Gate/Release（全量） | 全阶段通过后发布 |

### 2.1 特性分支（feature/*）

特性分支通过 PR 触发的 workflow 执行 Build + Test 阶段。PR 合并到 main 时触发 Gate 阶段。

```
PR opened → Build Stage → (通过) → Test Stage → (通过) → 所有检查 green
  → review approval → merged → source branch auto-delete
```

### 2.2 主分支（main）

直接 push 到 main 触发 Build + Test 组合执行（不分离阶段），作为 PR 触发的补充覆盖。PR 到 main 的合并走完整 Gate 流程。

### 2.3 发布分支（release/*）

tag push 触发全量管线：Build → Test → Gate/Release。所有阶段通过后执行发布动作。

---

## 3. 触发策略

### 3.1 PR 触发为主

PR-triggered 执行是主要 CI 触发方式。PR opened/synchronized/reopened 时触发 Build 和 Test 阶段的对应 workflow。此策略减少 CI 配额消耗，仅在代码审查前触发验证。

### 3.2 main push 为补充

直接 push 到 main 时触发 Build + Test 组合管线（走 `ci.yml` 路径分类逻辑），不经过独立分阶段执行，确保关键分支的覆盖率。

### 3.3 调度触发

部分 AI 治理相关 workflow 使用 cron 调度触发（如 `ai-baseline-snapshot.yml` 每日执行、`ai-branch-lifecycle.yml` 每周执行）。调度触发 workflow 应使用 `workflow_dispatch` 作为手动触发的补充入口。

### 3.4 CI 配额效率原则

CI 配额有限，优先策略：

1. PR 触发优先于 push 触发
2. 路径分类避免不必要的完整构建
3. ccache/sccache 加速减少总执行时间
4. cron 调度 workflow 设置在低峰时段（UTC 凌晨）

---

## 4. Workflow 命名规范

### 4.1 命名规则

所有 `.github/workflows/*.yml` 文件必须遵循 `<scope>-<action>.yml` 格式：

- **scope**：工作流所属领域（如 `build`、`test`、`release`、`ai`、`governance`）
- **action**：工作流执行的动作（如 `check`、`review`、`sync`、`notify`）

### 4.2 命名示例

| 预期用途 | 推荐名称 |
|----------|----------|
| 构建检查 | `build-check.yml` |
| 单元测试 | `test-unit.yml` |
| 发布推送 | `release-publish.yml` |
| 安全扫描 | `security-codeql.yml` |
| 编码检查 | `text-encoding-check.yml` |
| 同步机制 | `project-state-sync.yml` |

### 4.3 禁止模式

- 禁止无 action 的裸 scope（如 `ci.yml`、`build.yml`）
- 禁止使用非 ASCII 字符
- 禁止使用空格或大写字母

---

## 5. Workflow 所有权矩阵

### 5.1 矩阵定义

| Workflow 文件 | 阶段 | 触发条件 | 负责人（维护者） |
|---------------|------|----------|-----------------|
| `ci.yml` | Build + Test（组合） | push main, PR to main | CI 维护者 |
| `text-encoding-check.yml` | Build（子步骤） | PR to main, push main | AI Worker / 开发者 |
| `ai-governance-check.yml` | Gate（治理检查） | PR opened/edited/sync/reopened | AI Worker |
| `ai-pr-batch-review.yml` | Review（辅助） | workflow_dispatch | AI Worker |
| `ai-branch-lifecycle.yml` | 治理（辅助） | workflow_dispatch, cron 周一 03:00 | AI Worker |
| `ai-post-merge-sync.yml` | 治理（辅助） | PR closed (merged) | AI Worker |
| `ai-baseline-snapshot.yml` | 治理（辅助） | workflow_dispatch, cron 每日 02:00 | AI Worker |
| `project-state-sync.yml` | 治理（辅助） | workflow_dispatch, cron 每日 00:30 | AI Worker |
| `owner-gate-wecom-notify.yml` | Gate（通知） | Issue labeled, PR labeled, workflow_dispatch | PO Agent |

### 5.2 阶段分类

| 阶段 | Workflow 文件数 | 包含 |
|------|----------------|------|
| Build | 2 | `ci.yml`（包含构建步骤）、`text-encoding-check.yml` |
| Test | 0（独立） | 测试当前被 `ci.yml` 组合管线覆盖，无独立 test workflow |
| Gate | 2 | `ai-governance-check.yml`、`owner-gate-wecom-notify.yml` |
| 治理/辅助 | 5 | `ai-pr-batch-review.yml`、`ai-branch-lifecycle.yml`、`ai-post-merge-sync.yml`、`ai-baseline-snapshot.yml`、`project-state-sync.yml` |

### 5.3 负责人角色定义

| 角色 | 职责 |
|------|------|
| CI 维护者 | 维护组合管线（`ci.yml`），确保路径分类逻辑正确、缓存策略有效 |
| AI Worker | 执行日常开发任务时维护对应 workflow 的正确性 |
| PO Agent | 管理 Owner Gate 通知流程和审批通路 |
| 安全维护者 | CodeQL 等安全扫描的维护（当前无独立 codeql workflow） |

---

## 6. Workflow 命名合规审计

### 6.1 审计方法

对照 `<scope>-<action>.yml` 命名规范，逐一检查 `.github/workflows/` 下所有文件。

### 6.2 审计结果

| # | 文件名 | 匹配规范 | 分析 | 建议 |
|---|--------|---------|------|------|
| 1 | `ci.yml` | ❌ 不匹配 | 仅有 scope（`ci`），缺少 action 部分。且名称过于通用，无法反映其"路径感知组合管线"的实际职责 | 建议更名为 `build-ci.yml` 或 `ci-pipeline.yml` |
| 2 | `text-encoding-check.yml` | ✅ 匹配 | scope=`text-encoding`，action=`check`，清晰描述用途 | 保留 |
| 3 | `ai-governance-check.yml` | ✅ 匹配 | scope=`ai-governance`，action=`check`，语义准确 | 保留 |
| 4 | `ai-pr-batch-review.yml` | ✅ 匹配 | scope=`ai-pr-batch`，action=`review`，语义准确 | 保留 |
| 5 | `ai-branch-lifecycle.yml` | ✅ 匹配 | scope=`ai-branch`，action=`lifecycle`，语义可理解 | 保留 |
| 6 | `ai-post-merge-sync.yml` | ✅ 匹配 | scope=`ai-post-merge`，action=`sync`，语义准确 | 保留 |
| 7 | `ai-baseline-snapshot.yml` | ✅ 匹配 | scope=`ai-baseline`，action=`snapshot`，语义准确 | 保留 |
| 8 | `project-state-sync.yml` | ✅ 匹配 | scope=`project-state`，action=`sync`，语义准确 | 保留 |
| 9 | `owner-gate-wecom-notify.yml` | ✅ 匹配 | scope=`owner-gate-wecom`，action=`notify`，语义准确 | 保留 |

### 6.3 合规率

- 合规：8/9（88.9%）
- 不合规：1/9（11.1%），即 `ci.yml`

### 6.4 不合规文件详情

**`ci.yml`**

- 当前名称不含 action，违反 `<scope>-<action>.yml` 命名规范
- 此 workflow 是当前最复杂的管线文件（652 行），承担完整的 Build + Test + Install 职责
- 建议名称：`build-ci.yml` 或 `ci-pipeline.yml`
- 注意事项：重命名时需更新所有依赖此 workflow name 的 GitHub branch protection rules 和 status check 配置

---

## 7. 回滚流程

### 7.1 发布失败回滚

当 release 分支上的发布流程失败时：

1. **立即阻断**：发布 workflow 失败时，GitHub Actions 自动标记为失败状态，阻止后续步骤
2. **问题定位**：CI 维护者检查 workflow 日志，确定失败阶段（Build / Test / Gate）
3. **修复策略**：
   - Build 失败：修复编译错误或依赖问题，重新触发 tag push
   - Test 失败：修复测试失败或回归问题，重新触发 tag push
   - Gate 失败：补充缺少的检查或审批，重新触发
4. **tag 回退**：如果 tag 已创建但发布未完成，删除失败的 tag 并修复后重新打 tag

### 7.2 已合并 main 的回滚

当 PR 合并到 main 后发现引入问题：

1. **创建修复 PR**：从 feature 分支创建修复 PR，走完整 Build → Test → Gate 流程
2. **revert PR**：如修复复杂，可创建 revert PR 回退到上一个稳定提交
3. **revert 验证**：revert PR 同样需要经过完整管线验证

### 7.3 回滚通知

回滚操作触发 `owner-gate-wecom-notify.yml` 通知 PO Agent。

---

## 8. CI 配额考量

### 8.1 当前状态

- GitHub Actions 配额有限
- 维护者本地验证为主要验证方式
- CI 用于关键 PR 和 main 分支保护

### 8.2 配额优化策略

| 策略 | 效果 | 实施方式 |
|------|------|----------|
| PR 触发为主 | 减少非必要运行 | `on: pull_request: branches: [main]` |
| 路径分类 | 避免 docs-only 变更加载 Qt 构建 | `ci.yml` classify job |
| ccache/sccache | 加速编译 | ccache 缓存命中的文件直接跳过编译 |
| 不分离测试阶段 | 减少 workflow 总运行次数 | 单元测试和集成测试在同一 workflow 运行 |
| cron 错峰 | 避免高峰时段冲突 | 所有调度 workflow 设置在 00:00-04:00 UTC |
| workflow_dispatch | 按需触发代替自动触发 | 非关键 workflow 使用手动触发 |

### 8.3 配额上限建议

| 类型 | 每月建议上限 | 说明 |
|------|-------------|------|
| PR 触发 | 无硬限制 | PR 触发是主要验证手段 |
| cron 调度 | 5 个以下 | 每日/每周固定开销 |
| workflow_dispatch | 按需 | 手动触发不消耗配额配额？看你怎么算 |

（注：具体配额上限需根据 GitHub Actions 实际套餐调整。）

---

## 9. 与本地验证的关系

### 9.1 本地验证优先

私有仓库阶段，本地验证优先于 CI：

```
本地验证（开发者） → 本地通过 → push → CI 触发
```

### 9.2 本地验证覆盖

| 验证项 | 本地 | CI | 说明 |
|--------|------|----|------|
| cmake build | ✅ 必须 | ✅ | 本地通过后 CI 大概率通过 |
| ctest | ✅ 必须 | ✅ | 本地通过后 CI 大概率通过 |
| text encoding | ✅ 建议 | ✅ | CI 作为安全网 |
| LSP diagnostics | ✅ 必须 | ❌ | AI Worker 工具检查 |
| QRC registration | ✅ 必须 | ❌ | 代码审查检查 |

### 9.3 CI 不覆盖项

以下验证项仅在本地/AI Worker 执行，CI 不覆盖：

- LSP diagnostics clean
- QRC 注册检查（新增 QML 时）
- 源分支删除（合并后）
- 治理规范字段检查（通过 `ai-governance-check.yml` 做 PR body 检查）

---

## 10. Open Questions

1. **`ci.yml` 重命名时机**：是否在本次策略推进阶段立即重命名，还是等待其他 workflow 重构时一并处理？
2. **独立 test workflow**：是否在未来测试量增长时创建独立的 `test-unit.yml` workflow？
3. **security/codeql workflow**：当前无独立 CodeQL workflow，是否需要在下一周期添加？
4. **release workflow**：当前无独立 release workflow，发布的自动化流程需在 V0.1.1.0+ 中设计。

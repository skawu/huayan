# V1.0.0.0 Phase 收口

## TL;DR

> **核心目标**: 合入待合并 PR + 清理治理积压 + 补齐明显缺失的产物。不推进发布、不打标签、不做 Phase 3 工作。
>
> **完成后**: 停下来和 Owner 重新确认路线图和功能期望。
>
> **并行执行**: YES - 3 个独立任务可并行
> **关键路径**: PR #621 冲突解决 → 合入 → (最终确认)

---

## 收口任务

- [x] 1. **合入 PR #650 — Phase 2.5 前端 UI**

  **说明**: PR #650 包含 Phase 2.5 工业界面可信度的前端工作：HyTrend/HyGauge/HyPIDCanvas 组件、水处理和煤矿 demo、交互操作流、TagDataSimulator。此 PR 当前状态为 MERGEABLE（19 文件, 1197 行新增）。

  **操作步骤**:
  1. 审查 PR diff，确认无回归风险
  2. 确认 CI 通过
  3. 执行 `gh pr merge 650 --squash`（或 --merge）
  4. 确认合入后源分支删除

  **推荐 Agent**: `unspecified-high`
  **并行**: YES（Wave 1，与任务 2-4 并行）

  **验收标准**:
  - [ ] `gh pr view 650 --json state,mergedBy` → state=MERGED
  - [ ] 源分支已删除

- [x] 2. **合入 PR #621 — AI OS Core Profile**

  **说明**: PR #621（722 行新增）将 AI Project OS Core 制度写入 docs/05-ai-project-os/，当前有冲突需要解决。

  **操作步骤**:
  1. `gh pr checkout 621` — 检出 PR 分支
  2. `git merge main` — 尝试合并主分支，解决冲突
  3. 解决冲突后提交
  4. `gh pr merge 621 --squash`（或 --merge）
  5. 确认合入后源分支删除

  **推荐 Agent**: `unspecified-low`
  **并行**: YES（Wave 1，与任务 1/3/4 并行）

  **验收标准**:
  - [ ] `gh pr view 621 --json state,mergedBy` → state=MERGED
  - [ ] 冲突已解决

- [x] 3. **治理 issue 清理**

  **说明**: 扫描当前各 milestone 中残留的 issue，按规则分类处理。

  **操作步骤**:
  1. `gh issue list --milestone "V0.1.0.0" --state open` — 列出 V0.1.0.0 中仍开启的 issue
  2. 逐 issue 判断：已处理的 → 关闭并注明参考；仍需保留的 → 移到正确 milestone
  3. `gh issue list --label "needs-version-remap" --state open` — 处理版本重映射 issue

  **推荐 Agent**: `quick`
  **并行**: YES（Wave 1，与任务 1/2/4 并行）

  **验收标准**:
  - [ ] V0.1.0.0 milestone 中 ≤3 个开启 issue
  - [ ] 每个关闭的 issue 有关闭评论和引用

- [x] 4. **补齐缺失产物**

  **说明**: 创建两个明确缺失的文档产物。

  **子任务**:
  1. `DEPENDENCY_REVIEW.md` — 第三方依赖清单 + 许可证兼容性矩阵
  2. `docs/user/` — 从 `archive/user/` 迁移并更新 quick-start 和 sample-projects 文档

  **推荐 Agent**: `writing`
  **并行**: YES（Wave 1，与任务 1/2/3 并行）

  **验收标准**:
  - [ ] `test -f DEPENDENCY_REVIEW.md` passes
  - [ ] `test -f docs/user/quick-start-from-package-v1.md` passes
  - [ ] `test -f docs/user/sample-projects-v1.md` passes

---

## 完成后

全部 4 个任务完成后，停下来和 Owner 确认：
1. 当前路线图（V0.2/V0.3 跳过是否合理？）
2. V1.0.0.0 功能期望是否符合预期？
3. 下一步做什么？

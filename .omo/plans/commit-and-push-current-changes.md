# Commit & Push: 项目当前改动提交

## TL;DR

> **Quick Summary**: 将 `phase/2.5-ui-credibility` 分支的当前改动按 git 规范提交并推送到 GitHub
>
> **Deliverables**:
> - `.gitignore` 更新（排除大文件/竞品图片）
> - 正确分组的 Git commit push
>
> **Estimated Effort**: Quick
> **Parallel Execution**: NO（顺序执行）
> **Critical Path**: .gitignore → stage → commit → push

---

## Context

### Original Request
用户要求：严格遵守 git 标准，项目修改后及时 push 到 GitHub。

### Current Status (branch: `phase/2.5-ui-credibility`)

**Modified files** (需提交):
- `.omo/boulder.json` — Boulder 状态跟踪
- `.opencode/opencode.json` — 插件从 oh-my-opencode 切换为 oh-my-openagent

**New files** (需提交):
- `.omo/plans/*.md` — 各项工作计划（7个文件）
- `.opencode/skills/ui-ux-pro-max/` — UI/UX skill
- `shared/qml/components/process/HyPipeFlow.qml` — 新 QML 管道组件
- `design-system/huayan-v1.0/` — 设计系统
- `src/runtime/qml/app/HyRuntimeWindow.qml` — Runtime 窗口组件

**Files to ignore** (不应提交):
- `_CPack_Packages/` — 构建产物
- `docs/01-product/competitor-intelligence/images/tianma_*.png` — 竞品参考截图
- `v1_demo_*.mp4` — 演示视频大文件
- `1.jpeg` — 临时参考图片

---

## Work Objectives

### Core Objective
将 phase/2.5-ui-credibility 分支的当前改动正确提交并推送

### Concrete Deliverables
- [ ] `.gitignore` 加入排除规则
- [ ] 两次 commit 推送
  - 第1次: `.gitignore` 更新
  - 第2次: 全部可提交文件

### Must Have
- 竞品截图(tianma_*)不得进入 git 历史
- 大视频文件不得进入 git 历史
- 构建产物(_CPack_Packages/)不得进入 git 历史
- 提交信息符合 conventional commit 格式

### Must NOT Have
- 不要修改业务代码（只做 git 操作）
- 不要 squash 历史

---

## Verification Strategy

### QA Policy
- 每次 commit 后运行 `git log --oneline -3` 验证
- push 后运行 `git status` 确认干净

---

## TODOs

- [ ] 1. 更新 `.gitignore` 排除不应跟踪的文件

  **What to do**:
  - 在 `.gitignore` 末尾追加：
    ```
    # CPack build artifacts
    _CPack_Packages/

    # Demo video artifacts
    v1_demo_*.mp4

    # Reference screenshots (competitor intelligence, not project IP)
    docs/01-product/competitor-intelligence/images/tianma_*

    # Temp reference images
    1.jpeg
    ```

  **Must NOT do**:
  - 不要修改 `.gitignore` 现有规则
  - 不要删除已存在的 gitignore 内容

  **Acceptance Criteria**:
  - [ ] `.gitignore` 包含以上 4 条新规则
  - [ ] `git check-ignore docs/01-product/competitor-intelligence/images/tianma_0.png` 返回路径（确认生效）
  - [ ] `git check-ignore v1_demo_final.mp4` 返回路径

  **Commit**: YES — `chore: add gitignore for build artifacts, videos, and reference screenshots`

- [ ] 2. 提交并推送 `phase/2.5-ui-credibility` 分支变更

  **What to do**:
  - 确保 submodule 初始化: `git submodule update --init`
  - 确保 `.gitignore` 变更生效，未被跟踪的文件不会进入 stage
  - 添加可跟踪文件到 stage：
    ```bash
    git add .omo/ .opencode/ shared/qml/components/process/HyPipeFlow.qml design-system/ src/runtime/qml/app/HyRuntimeWindow.qml
    ```
  - 提交：`git commit -m "feat(phase2.5): 提交 Phase 2.5 UI Credibility 阶段改动 — HyPipeFlow组件/设计系统/Runtime窗口"`
  - 推送：`git push origin phase/2.5-ui-credibility`

  **QA Scenarios**:
  ```
  Scenario: 验证推送成功
    Tool: interactive_bash
    Steps:
      1. git log --oneline -3 查看最近3次提交
      2. git status 确认工作区干净
      3. git branch -vv 确认远程分支已同步
    Expected Result: 工作区干净，远程分支与本地一致
  ```

  **Commit**: YES — `feat(phase2.5): 提交 Phase 2.5 UI Credibility 阶段改动`

---

## Success Criteria

### Verification Commands
```bash
git log --oneline -3  # 应看到两次新提交
git status            # 应为 nothing to commit, working tree clean
git branch -vv        # 远程分支应与本地一致 [ahead 0]
```

### Final Checklist
- [ ] `.gitignore` 更新已提交
- [ ] 全部可跟踪文件已提交
- [ ] 竞品截图和大视频未进入 git
- [ ] 推送成功
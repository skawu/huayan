# Huayan 项目操作系统

> 版本：V1.0
> 最后更新：2026-05-06

---

## 1. Epic 机制

### 1.1 什么是 Epic

Epic 是 Huayan 项目的顶层工作单元，对应一个版本中的重大功能领域。每个 Epic 包含多个任务（Task），任务对应 Git 分支和 PR。

### 1.2 Epic 生命周期

```
规划 → 开发中 → 验收 → 完成
 📋     🔄       🔍     ✅
```

| 阶段 | 说明 |
|------|------|
| 📋 规划 | Epic 范围已定义，任务已分解，待开始执行 |
| 🔄 开发中 | 至少一个任务正在开发 |
| 🔍 验收中 | 所有任务已完成，正在进行集成验收 |
| ✅ 已完成 | 所有验收标准已满足，Epic 关闭 |

### 1.3 Epic 文档

每个 Epic 有独立文档在 `docs/epics/` 目录：

```
docs/epics/
├── epic-v1.1-dataflow.md        # 数据流引擎
├── epic-v1.1-eventflow.md       # 事件流机制
├── epic-v1.1-industrial-ui.md   # 工业 UI 升级
└── epic-v1.1-ci-governance.md   # CI 治理
```

### 1.4 Epic 模板

每个 Epic 文档包含：
- **概述**：Epic 目标和范围
- **范围**：包含/不包含的内容
- **任务分解**：任务列表（关联分支和状态）
- **依赖**：前置依赖
- **验收标准**：完成条件清单

---

## 2. 执行者 Owner 制

### 2.1 Owner 职责

每个 Epic 和任务必须有明确的 Owner：

| 角色 | 职责 |
|------|------|
| **Epic Owner** | 负责 Epic 整体进度、质量、验收 |
| **Task Owner** | 负责单个任务的实现、测试、PR |

### 2.2 Owner 分配原则

- DeepSeek：主线集成、架构决策、完整验证、PR 合并
- Trae：功能分支、文档分支、低风险任务
- 复杂任务可双人协作（DeepSeek 审查 + Trae 执行）

### 2.3 交接规则

- Owner 变更必须在 Epic 文档中更新
- 新 Owner 必须阅读 `docs/developer/new-chat-handoff.md`

---

## 3. PR 批处理机制

### 3.1 批处理原则

- 每个 PR 只做一件事（单一职责）
- 相关变更可合并为一个 PR（如文档 + 代码）
- 无关变更必须分 PR

### 3.2 PR 大小控制

| PR 类型 | 建议文件数 | 建议行数 |
|---------|-----------|---------|
| 文档 | 1-5 个文件 | < 500 行 |
| 功能 | 3-10 个文件 | < 1000 行 |
| 重构 | 5-20 个文件 | < 2000 行 |
| Epic 集成 | 10-30 个文件 | < 3000 行 |

### 3.3 PR 批处理流程

```
1. 创建分支 → 2. 开发 → 3. 自测 → 4. 创建 PR → 5. CI → 6. 审查 → 7. 合并
```

---

## 4. CI / GUI 验收分工

### 4.1 CI 验收（自动化）

| 检查项 | 触发条件 | 负责 |
|--------|---------|------|
| 路径分类 | 所有 PR | GitHub Actions |
| 文档检查 | docs-only PR | GitHub Actions |
| QML 轻量构建 | qml-only PR | GitHub Actions |
| 标准构建 | shared-core / default PR | GitHub Actions |
| 全流水线 | runtime PR | GitHub Actions |

### 4.2 GUI 验收（人工）

- 仅**明确指定**的 GUI 任务需要 GUI 验收
- GUI 验收由 DeepSeek 或负责人执行
- 验收内容包括：启动 Designer/Runtime、验证界面交互、截图
- 非 GUI 任务不因本机无法启动 GUI 而阻塞

### 4.3 验收标准

| 验收类型 | 通过条件 |
|---------|---------|
| CI | 所有 check 通过（success/skipped） |
| GUI | 功能正常、界面无异常、截图合规 |
| 代码审查 | 无架构问题、无安全漏洞、风格一致 |

---

## 5. 分支生命周期

### 5.1 分支命名

```
<type>/<description>
```

| 类型 | 用途 | 示例 |
|------|------|------|
| `feature/` | 功能开发 | `feature/v1.1-binding-engine-impl` |
| `docs/` | 文档变更 | `docs/project-operating-system` |
| `fix/` | 缺陷修复 | `fix/designer-crash-on-load` |
| `refactor/` | 重构 | `refactor/binding-engine-api` |

### 5.2 分支生命周期

```
创建 → 开发 → PR → 合并 → 删除
```

| 阶段 | 操作 | 说明 |
|------|------|------|
| 创建 | `git checkout -b <branch>` | 从 main 创建 |
| 开发 | 多次 commit | 保持 commit 清晰 |
| PR | 创建 Pull Request | 通过 GitHub Web UI |
| 合并 | Squash merge | 保持 main 历史清晰 |
| 删除 | 删除远程分支 | PR 合并后清理 |

### 5.3 分支同步

```bash
git fetch origin main --prune
git rebase origin/main
# 解决冲突
git push --force-with-lease
```

---

## 6. 交付格式模板

每个任务完成报告必须使用以下格式：

```
1. PR 编号：#NN
2. PR URL：https://github.com/skawu/huayan/pull/NN
3. head commit：<完整 40 位 SHA>
4. changed files：
   - <file1>
   - <file2>
5. CI conclusion：✅ success / ❌ failure
6. git status：clean
```

---

## 7. 新聊天接手流程

详见 `docs/developer/new-chat-handoff.md`。

---

## 8. 文档体系

```
docs/
├── project-brain/               # 项目大脑（核心知识）
│   ├── vision.md                # 项目愿景
│   ├── technical-baseline.md    # 技术基线
│   ├── current-state.md         # 当前状态
│   └── ai-executor-rules.md     # AI 执行者规则
├── epics/                       # Epic 定义
│   ├── epic-v1.1-dataflow.md
│   ├── epic-v1.1-eventflow.md
│   ├── epic-v1.1-industrial-ui.md
│   └── epic-v1.1-ci-governance.md
├── developer/                   # 开发者文档
│   ├── project-operating-system.md   # ← 本文档
│   ├── new-chat-handoff.md           # 新聊天接手流程
│   ├── model-execution-rules.md      # 模型执行规则
│   ├── executor-workflow-standard.md # 执行者工作流标准
│   ├── branch-and-pr-workflow.md     # 分支与 PR 工作流
│   └── ci-workflow-guide.md          # CI 工作流指南
├── architecture/                # 架构文档
├── design/                      # 设计文档
├── user/                        # 用户文档
└── release/                     # 发布文档
```

# 新聊天接手流程

> 版本：V1.0
> 最后更新：2026-05-06

---

## 目的

新对话（新聊天）只要读取本文档，即可接手 Huayan 项目负责人职责，无需向原对话询问上下文。

---

## 1. 项目概览

| 项目 | 信息 |
|------|------|
| 名称 | Huayan |
| 描述 | 工业级 SCADA 可视化平台 |
| 仓库 | https://github.com/skawu/huayan |
| 当前版本 | V1.1.0.0（开发中） |
| 上一个发布 | V1.0.0.0 |
| 技术栈 | Qt 6.8.3 / QML / C++17 / CMake / Ninja / MinGW 13.1.0 |

---

## 2. 必须阅读的文档

按优先级阅读：

### 第一优先级（项目大脑）
1. `docs/project-brain/vision.md` - 项目愿景和路线
2. `docs/project-brain/technical-baseline.md` - 技术栈和架构
3. `docs/project-brain/current-state.md` - 当前状态和开放工作
4. `docs/project-brain/ai-executor-rules.md` - AI 执行者规则

### 第二优先级（Epic）
5. `docs/epics/epic-v1.1-dataflow.md` - 数据流引擎 Epic
6. `docs/epics/epic-v1.1-eventflow.md` - 事件流机制 Epic
7. `docs/epics/epic-v1.1-industrial-ui.md` - 工业 UI 升级 Epic
8. `docs/epics/epic-v1.1-ci-governance.md` - CI 治理 Epic

### 第三优先级（开发者文档）
9. `docs/developer/project-operating-system.md` - 项目操作系统
10. `docs/developer/model-execution-rules.md` - 模型执行规则
11. `docs/developer/executor-workflow-standard.md` - 执行者工作流标准
12. `docs/developer/branch-and-pr-workflow.md` - 分支与 PR 工作流
13. `docs/developer/ci-workflow-guide.md` - CI 工作流指南

---

## 3. 当前状态

### 3.1 版本状态

- 当前开发版本：V1.1.0.0
- 已完成：FlowRuntime 骨架、BindingEngine 骨架、ActionExecutor 骨架、CI 路径感知优化
- 进行中：数据流引擎完整实现
- 待开始：事件流机制、工业 UI 升级

### 3.2 开放 PR

| PR | 分支 | 状态 |
|----|------|------|
| #68 | `feature/v1.1-ci-path-aware-optimization` | ✅ CI 通过，待合并 |
| - | `docs/dev-workflow-standardization` | 📋 待创建 |
| - | `docs/project-operating-system` | 📋 待创建 |

### 3.3 当前 Epic

| Epic | 状态 | Owner |
|------|------|-------|
| 数据流引擎 | 🔄 开发中 | DeepSeek |
| 事件流 | 📋 待开始 | 待分配 |
| 工业 UI | 📋 待开始 | 待分配 |
| CI 治理 | ✅ 已完成 | DeepSeek |

---

## 4. 执行者工作流

### 4.1 核心规则

1. **默认不做本地完整构建** - 编译交给 GitHub Actions CI
2. **禁止提交临时脚本** - `fix_*.py` / `check_*.py` / `create_pr*.py` 等
3. **任务结束前必须 `git status --short --branch`** - 输出必须 clean
4. **PR 创建优先 GitHub Web UI** - 禁止为创建 PR 写临时脚本
5. **CI 失败必须自行查看 GitHub Actions** - 禁止回复"CI 等待中"

### 4.2 交付格式

```
1. PR 编号：#NN
2. PR URL：https://github.com/skawu/huayan/pull/NN
3. head commit：<完整 40 位 SHA>
4. changed files：<文件列表>
5. CI conclusion：✅ success / ❌ failure
6. git status：clean
```

### 4.3 Rebase 流程

```bash
git fetch origin main --prune
git rebase origin/main
# 解决冲突
git push --force-with-lease
```

---

## 5. 项目结构

```
huayan/
├── designer/          # SCADA Designer
├── runtime/           # SCADA Runtime
├── shared/            # 共享库（core / qml / resources）
├── schemas/           # JSON Schema
├── examples/          # 示例项目
├── tests/             # 测试（smoke / unit）
├── tools/             # 工具脚本（product / validation）
└── docs/              # 文档
```

---

## 6. 关键接口

| 接口 | 说明 | 文件 |
|------|------|------|
| `IBindingEngine` | 数据绑定引擎 | `shared/core/services/ibindingengine.h` |
| `IActionExecutor` | 动作执行器 | `shared/core/services/iactionexecutor.h` |
| `IProtocolAdapter` | 协议适配器 | `shared/core/services/iprotocoladapter.h` |
| `IAlarmService` | 报警服务 | `shared/core/services/ialarmservice.h` |
| `IHistoryService` | 历史数据服务 | `shared/core/services/ihistoryservice.h` |

---

## 7. CI 路径分类

| 变更类型 | 触发路径 | CI 验证 |
|---------|---------|---------|
| docs-only | `docs/**` | 文档检查（不安装 Qt） |
| qml-only | `**/*.qml` | 轻量构建（仅 qtcharts） |
| shared-core | `shared/core/**` | Ubuntu + Windows 双平台 |
| runtime | `runtime/**` | 全流水线 + 单元测试 |
| default | 其他 | 标准构建 |

---

## 8. 常用命令

```bash
# 查看当前分支
git branch --show-current

# 查看状态
git status --short --branch

# 创建新分支
git checkout -b <branch>

# 同步 main
git fetch origin main --prune
git rebase origin/main
git push --force-with-lease

# 查看最新 commit
git log --oneline -5
```

---

## 9. 常见问题

### Q: 如何知道当前该做什么？
A: 阅读 `docs/project-brain/current-state.md` 和 `docs/epics/` 下的 Epic 文档。

### Q: 如何创建 PR？
A: 通过 GitHub Web UI（`https://github.com/skawu/huayan/compare/main...<branch>`）。

### Q: CI 失败怎么办？
A: 查看 GitHub Actions 运行详情，定位失败原因，修复后重新推送。

### Q: 需要本地构建吗？
A: 默认不需要。仅 runtime/release/GUI 验收任务需要本地构建。

### Q: 如何报告任务完成？
A: 使用交付格式模板（见第 4.2 节）。

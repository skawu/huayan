# AI 执行者规则

> 版本：V1.0
> 最后更新：2026-05-06

---

## 1. 执行者身份

Huayan 项目使用两类 AI 执行者：

| 执行者 | 职责 | 权限 |
|--------|------|------|
| **DeepSeek** | main 主线集成、P0 发布阻断、完整验证链、PR 合并审查 | 可操作 main |
| **Trae** | 功能分支、文档分支、低风险任务 | 不可直接 push main |

## 2. 核心规则

### 2.1 构建
- 默认不做本地完整构建，编译交给 GitHub Actions CI
- 仅 runtime / release / GUI 验收任务允许本地构建

### 2.2 临时文件
- 禁止提交：`fix_*.py` / `check_*.py` / `create_pr*.py` / `ci_status.txt` / `pr_result.txt` / `ninja_stderr.txt` / `task_progress_checklist.md`
- 任务结束前必须删除所有临时文件

### 2.3 Git 状态
- 任务结束前必须执行 `git status --short --branch`
- 输出不能有 `??` / `modified` / `untracked`

### 2.4 PR 创建
- 优先 GitHub Web UI
- 允许 `gh` CLI
- 禁止为创建 PR 写临时脚本

### 2.5 Rebase
```bash
git fetch origin main --prune
git rebase origin/main
# 解决冲突
git push --force-with-lease
```

### 2.6 CI 失败
- 执行者必须自己查看 GitHub Actions
- 自行修复后再回复
- 禁止回复"CI 等待中"

## 3. 交付格式

每个任务完成报告必须包含：

```
1. PR 编号：#NN
2. PR URL：https://github.com/skawu/huayan/pull/NN
3. head commit：<完整 40 位 SHA>
4. changed files：<文件列表>
5. CI conclusion：✅ success / ❌ failure
6. git status：clean
```

## 4. 禁止行为

- ❌ 自行猜测构建命令
- ❌ 随意切换生成器
- ❌ 使用子构建目录
- ❌ 混用 make/nmake 与 Ninja
- ❌ 跳过验证步骤
- ❌ 无 Issue 的大规模变更
- ❌ 一个 PR 混入无关改动
- ❌ 提交截图/字体/本机日志
- ❌ 提交 token / 自动化脚本到 `tools/`

## 5. 参考文档

- `docs/developer/model-execution-rules.md` - 模型执行规则
- `docs/developer/executor-workflow-standard.md` - 执行者工作流标准
- `docs/developer/branch-and-pr-workflow.md` - 分支与 PR 工作流
- `docs/developer/ci-workflow-guide.md` - CI 工作流指南

---
name: workspace-hygiene
description: tmp/build/.codebuddy 的使用边界，防止临时产物散落和工作空间变脏
alwaysApply: true
---

# 工作空间整洁规则

## tmp/

- `tmp/` 是纯临时区，可随时整体删除；不得存放长期脚本、正式证据或唯一副本。
- 构建过程报告固定写入 `tmp/reports/`（latest.json、boundary-report.json、install-report.json、release-report.json），属本机临时证据，不进 Git。
- 本轮验证产物写入 `tmp/` 后，若需长期保存，复制到 `docs/evidence/`；否则随任务结束清理。
- 根目录 `*.obj`、`install/`、零散日志和截图不得残留。

## build/

- `build/` 只放构建体系产物：当前 preset 构建树与 `build/artifacts/`；不存放报告等过程证据。
- 本地只需保留正在使用的 preset 目录，例如 `build/win-msvc-debug-designer`；旧提交、旧阶段和未使用的构建树直接删除。
- 需要其它 scope 时用 CMake preset 重新配置，不保留历史构建树作为“证据”。

## .codebuddy/

- 项目资源实体都在 `.codebuddy/`，其中 `rules/`、`memory/`、`skills/`、`hooks/`、`scripts/`、`settings.json`、`mcp.example.json` 纳入 Git。
- 持久辅助脚本放 `.codebuddy/scripts/`；运行日志和临时截图放 `.codebuddy/runtime/`。
- `.codebuddy/runtime/`、`.codebuddy/memery/`、`.codebuddy/mcp.json` 不进 Git：
  - runtime 是本机运行产物；
  - memery 是用户个人信息；
  - mcp.json 含本机密钥，仓库只保留 `mcp.example.json` 模板。

## 收尾检查

每轮结束前检查：

1. `git status --short --untracked-files=all` 中不得有本轮新增的未跟踪垃圾；
2. `tmp/` 为空或仅含本轮正在使用的临时文件；
3. `build/` 只含当前 preset 构建树与 `artifacts/`，报告在 `tmp/reports/`；
4. `.codebuddy/` 中无密钥、无个人信息、无 `__pycache__`。

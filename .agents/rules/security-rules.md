# 安全规则

## 代码安全

- 禁止命令注入 — 传入 shell 命令的用户输入必须消毒。
- 禁止路径遍历 — 读写文件时验证文件路径。
- 禁止在日志中记录凭据。

## 外部访问

详见 `AGENTS.md` §「安全边界」。

## 许可证

详见 `AGENTS.md` §「Qt / QML / CMake / 标准 C++ 规则」。

## Git 操作红线

> 与 `.codebuddy/rules/command-safety.md` 同源，以本文件为项目制度事实源。IDE 护栏仅作运行期补充，不得放宽以下约束。

- **禁止强制推送**：`git push --force` / `-f` 一律禁止。
- **禁止直推受保护分支**：目标为 `main`、`master` 的 `git push` / `git push origin` 一律禁止（无论是否 `--force`）；变更须走分支审查 / 合并流程，由用户或 Owner 裁决。
- **禁止破坏性重置**：`git reset --hard` 默认需确认；仅"将本地分支硬同步到远端跟踪分支"（`git reset --hard origin/<分支>`）形式允许自动执行。
- **禁止工作区清理**：`git clean` 禁止自动执行。
- **丢弃改动形式需确认**：`git checkout -- <文件>` / `git checkout .` / `git checkout <提交> -- <文件>` 会不可逆丢弃工作区改动，需先确认；合并 / 变基冲突中的 `git checkout --ours` / `--theirs` 单文件解决除外。
- **分支操作允许自动执行**：`git checkout -b` / `git switch -c` / `git checkout <分支>` / `git switch <分支>` 无需确认（git 在存在冲突未提交改动时会拒绝切换，不会静默丢数据）。
- **合并入口**：`gh pr merge`（含 `--squash` / `--delete-branch`）是经裁决的合并入口，允许执行，且不等同于被禁止的"直推 main"。

## 测试与验证红线

> 与 `.codebuddy/rules/no-test-masking.md` 同源，以本文件为项目制度事实源。

- 不得为让构建或测试通过而删除、跳过、忽略（`@Ignore` / `skip`）、禁用测试用例，或删除 / 弱化断言、错误处理、日志输出。
- 不得修改被测代码使其"恰好通过"而不解决真实缺陷（如把断言改宽松、把异常吞掉）。
- 构建 / 测试失败必须**修复根因**；若确属过时或错误的测试，需先向用户说明并获确认后方可调整。
- 见 `AGENTS.md` §「验证规则」：测试失败必须分类为本次回归、既存缺陷、环境问题或基础设施问题，不得含混标为"与本次无关"。

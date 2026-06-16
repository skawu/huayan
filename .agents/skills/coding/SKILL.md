---
name: coding
description: "Implement Huayan C++20/QML changes only inside an approved Issue / PR scope and task branch. Coding Agents must not commit or push directly to main, bypass PR review, expand scope, or hide failed validation."
---

# coding

## Purpose

提供 Huayan 项目 C++20 / QML 代码实现规范，确保代码符合项目约定、Qt 6.8.3+ 技术栈、CMake 组织、安全边界和开源许可边界。

This Skill governs source changes only inside approved Issue / PR scope and an authorized task branch.

Coding Agents are not allowed to push directly to `main`.

## When to use

- 需要编写或修改 C++ 源码（`.cpp`、`.h`）。
- 需要编写或修改 QML 组件（`.qml`）。
- 需要修改 CMake 构建配置（`CMakeLists.txt`）。
- 需要向 `resources.qrc` 或 `qmldir` 注册新 QML 文件。
- Issue 已通过 Atomic Task Gate 且进入开发阶段。

Do not use this Skill when the current branch is `main` except to stop and report the blocker.

## Inputs

| 输入 | 来源 | 说明 |
|---|---|---|
| GitHub Issue | GitHub Issue | 任务范围和验收标准。 |
| GitHub PR | GitHub PR | 代码交付与 review 入口。 |
| 当前分支 | Git branch | 必须是授权任务分支，不能是 `main`。 |
| 现有源码 | 仓库文件 | 理解代码约定和模式。 |
| CMake 配置 | `CMakeLists.txt` | 构建目标配置。 |
| QML 资源 | `resources.qrc`、`qmldir` | 资源注册。 |

## Outputs

| 产出 | 路径/形式 | 验证标准 |
|---|---|---|
| 修改后的源文件 | 对应 `.cpp` / `.h` / `.qml` | LSP 诊断零错误，遵循项目代码规范，无 AI code smells。 |
| 更新后的 CMake 文件 | `CMakeLists.txt` | 新增 `.cpp` / `.h` 已加入对应 target，无 GPL-only 依赖。 |
| 更新后的资源文件 | `resources.qrc` 或 `qmldir` | 新增 `.qml` 已注册，启动链路可正常加载。 |
| 构建结果 | `cmake --build build --parallel` | exit 0，无新增编译警告。 |
| 测试结果 | `ctest --test-dir build --output-on-failure` | exit 0，全部测试通过或无新增回归。 |
| PR 交付 | GitHub PR | 代码通过 PR 进入 main，不直接 push main。 |

## Main branch rule

`main` is not a Coding Agent working branch.

Allowed on `main`:

- read files
- inspect status
- confirm that work must move to a task branch

Forbidden on `main`:

- edit files
- commit
- push
- merge
- rebase with write intent
- reset
- tag
- release

If the current branch is `main`, stop before editing and require an authorized task branch.

## Steps

1. **确认任务门禁**
   - 确认 Issue 已通过 Atomic Task Gate。
   - 确认 Owner Gate 为 not-required 或已裁决通过。
   - 确认当前分支不是 `main`、release、stable、protected 或 long-lived 分支。

2. **读取范围与源码**
   - 读取 Issue / PR、相关源码、CMake、QML 资源文件。
   - 明确允许修改的文件范围。

3. **实现最小必要变更**
   - 遵循现有代码风格：命名、缩进、include 顺序、QML component pattern。
   - 不扩大 Issue / PR 范围。
   - 不引入 GPL-only 或 Commercial-only 依赖。

4. **维护 Qt/QML 注册链路**
   - 若添加新 `.qml` 文件，检查并更新 `resources.qrc` 和 / 或 `qmldir`。
   - 若修改 QML import，检查启动链路和 fallback error page。

5. **维护 CMake 链路**
   - 若修改 `CMakeLists.txt`，明确记录 target / source / resource / dependency 变更及原因。

6. **执行验证**
   - 运行构建命令。
   - 运行任务要求的 CTest、smoke、UI 启动或手工验证。
   - 无法运行时必须记录 NOT-RUN 原因。

7. **准备 PR 交付**
   - 代码变更必须通过 PR 提交。
   - PR body 必须记录范围、验证证据、NOT-RUN 原因和风险。
   - 不自动合并 PR，不自动关闭 Issue。

## Validation

- 当前分支不是 `main`。
- 当前分支是授权任务分支。
- 变更文件属于 Issue / PR 范围。
- `cmake --build build` 零错误通过，或记录 NOT-RUN 原因。
- 新增 QML 文件已在 `resources.qrc` 或 `qmldir` 中注册。
- 不包含 GPL-only 或 Commercial-only 头文件 / 库引用。
- 未删除日志、测试、断言或错误处理。
- PR body 已记录验证证据。

## GitHub write-back

- 代码变更通过 PR 提交。
- 构建和验证结果回写到 PR comment 或 PR body。
- 阻塞项回写到 Issue / PR。
- Chat reply 仅输出变更摘要和 PR 位置。

## Forbidden

- 不可在 `main` 上编辑、提交或 push。
- 不可直接 push 到 `main`。
- 不可绕过 PR review。
- 不可自动合并 PR。
- 不可自动关闭 Issue。
- 不可删除日志、测试、断言或错误处理来掩盖构建失败。
- 不可引入 GPL-only 或 Commercial-only 依赖。
- 不可跳过 `resources.qrc` 或 `qmldir` 注册。
- 不可引入 API 密钥、令牌、密码或生产配置。
- 不可添加冗余注释。

## Stop conditions

- 当前分支是 `main`。
- 当前分支是 release、stable、protected 或 long-lived 分支。
- Issue 不满足 Atomic Task 标准。
- 需要外部 API 密钥或凭据但未通过 Owner Gate。
- 代码变更依赖未合并的 PR。
- 构建环境不可用且无法给出 NOT-RUN 说明。
- 变更范围超出 Issue / PR。
- 用户要求直接 push main 或跳过 PR。

## 3O alignment

- `atomic-task-gate` 决定是否可以进入 coding。
- `branch-lifecycle` 确认当前分支是否安全。
- `git-commit` 负责提交前检查和提交信息。
- `local-validation` / `validation` 负责验证证据。
- `pr` 负责 PR 交付路径。
- Owner Gate 对范围扩大、受保护分支、外部凭据、许可证和发布行为保持上位约束。

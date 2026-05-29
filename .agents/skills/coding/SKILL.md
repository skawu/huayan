---
name: coding
description: Implement production-quality C++20/QML code following Huayan project conventions, CMake rules, and Qt 6.8.3+ standards.
---

## Purpose

提供 Huayan 项目 C++20/QML 代码实现规范，确保代码符合项目约定（命名、CMake、Qt 版本、安全边界），产出可直接通过构建和测试的代码。

## When to use

- 需要编写或修改 C++ 源码（`.cpp`、`.h`）。
- 需要编写或修改 QML 组件（`.qml`）。
- 需要修改 CMake 构建配置（`CMakeLists.txt`）。
- 需要向 `resources.qrc` 注册新 QML 文件。
- Issue 标签为 `atomic-task` 且进入开发阶段。

## Inputs

| 输入 | 来源 | 说明 |
|---|---|---|
| GitHub Issue | `gh issue view` | 任务范围和验收标准 |
| 现有源码 | 仓库文件 | 理解代码约定和模式 |
| CMake 配置 | `CMakeLists.txt` | 构建目标配置 |
| QML 资源 | `resources.qrc`、`qmldir` | 资源注册 |

## Outputs

| 产出 | 路径/形式 | 验证标准 |
|---|---|---|
| 修改后的源文件 | 对应 `.cpp`/`.h`/`.qml` | LSP 诊断零错误，遵循项目代码规范，无 AI code smells |
| 更新后的 CMake 文件 | `CMakeLists.txt` | 新增 `.cpp`/`.h` 已加入对应 target，无 GPL-only 依赖 |
| 更新后的资源文件 | `resources.qrc` 或 `qmldir` | 新增 `.qml` 已注册，启动链路可正常加载 |
| 构建结果 | `cmake --build build --parallel` | exit 0，无新增编译警告 |
| 测试结果 | `ctest --test-dir build --output-on-failure` | exit 0，全部测试通过或无新增回归 |

## Steps

1. 读取 Issue 和相关源码，理解上下文和现有模式。
2. 遵循现有代码风格：命名、缩进、include 顺序。
3. 实现变更，确保不引入 GPL-only 或 Commercial-only 依赖。
4. 若添加新 `.qml` 文件，检查并更新 `resources.qrc` 和/或 `qmldir`。
5. 若修改 `CMakeLists.txt`，明确记录变更的 target/source/resource 及原因。
6. 验证启动链路：QML import paths、`rootObjects()`、fallback error page、startup 日志。
7. **QA 验证**：运行构建命令确认无编译错误（`cmake --build build`）。

## Validation

- `cmake --build build` 零错误通过
- 新增 QML 文件已在 `resources.qrc` 或 `qmldir` 中注册
- 不包含 GPL-only 或 Commercial-only 头文件/库引用
- 未删除日志、测试、断言或错误处理

## GitHub write-back

- 代码变更通过 PR 提交。
- 构建和验证结果回写到 PR comment。
- Chat reply 仅输出变更摘要。

## Forbidden

- 不可删除日志、测试、断言或错误处理来掩盖构建失败。
- 不可引入 GPL-only 或 Commercial-only 依赖。
- 不可跳过 `resources.qrc` 注册。
- 不可引入 API 密钥、令牌、密码或生产配置。
- 不可添加冗余注释。

## Blocked conditions

- Issue 不满足 Atomic Task 标准。
- 需要外部 API 密钥或凭据但未通过 Owner Gate。
- 代码变更依赖未合并的 PR。
- 构建环境不可用。

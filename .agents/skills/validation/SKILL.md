---
name: validation
description: Run targeted local validation (build, test, encoding check) for scoped Huayan changes and classify failures correctly.
---

## Purpose

为 Huayan 的局部变更提供最小必要验证流程，包括构建、CTest 和文本编码检查，确保变更不引入回归，并将验证结果分类回写。

## When to use

- 代码变更完成后，PR 创建前。
- 本地修改需要验证无回归。
- Issue 要求附上验证证据。

## Inputs

| 输入 | 来源 | 说明 |
|---|---|---|
| 变更文件列表 | `git diff --name-only` | 确定验证范围 |
| 构建目录 | `build/` | CMake 构建输出 |
| 编码检查脚本 | `tools/ai-governance/check_text_encoding.py` | 文本编码合规 |

## Outputs

| 产出 | 路径/形式 | 验证标准 |
|---|---|---|
| 构建结果 | `cmake --build build --parallel` stdout/stderr | exit 0，无新增编译错误 |
| 测试结果 | `ctest --test-dir build --output-on-failure` stdout/stderr | exit 0，每条失败已标注分类 |
| 编码检查结果 | `python tools/ai-governance/check_text_encoding.py` stdout/stderr | exit 0，所有修改文件通过 UTF-8 检查 |
| 冒烟测试结果 | SCADARuntime smoke run stdout/stderr | V0.1 minimal project 加载成功 |
| 验证证据 | GitHub Issue/PR comment | 格式化为证据表（命令 + exit code + 失败分类 + 时间戳），每条失败标注正确分类 |

## Steps

1. 确认变更文件范围（`git diff --name-only origin/main...HEAD`）。
2. 运行构建：`cmake --build build`，记录结果。
3. 若构建通过，运行测试：`cd build && ctest --output-on-failure`。
4. 运行编码检查：`python tools/ai-governance/check_text_encoding.py`。
5. **QA 验证**：检查所有步骤输出，按以下分类判断：
   - **PASS**：三者全部通过。
   - **BUILD FAIL**：构建失败，分类为编译错误或环境问题。
   - **TEST FAIL**：构建通过但测试失败，列出失败用例。
   - **ENCODING FAIL**：编码违规，列出违规文件。

## Validation

- `cmake --build build` 执行完成
- `ctest --test-dir build --output-on-failure` 执行完成
- `python tools/ai-governance/check_text_encoding.py` 执行完成

## GitHub write-back

- 验证结果写入 PR comment，附上分类标签（PASS / BUILD FAIL / TEST FAIL / ENCODING FAIL）。
- 失败时附上关键错误摘要，不粘贴完整日志。
- Chat reply 仅输出验证摘要（≤ 3 行）。

## Forbidden

- 不可跳过任意验证步骤。
- 不可修改测试用例或编码检查脚本来掩盖失败。
- 不可在构建失败时继续后续步骤（除非确认失败为环境问题）。
- 不可伪造验证证据。

## Blocked conditions

- 构建系统未配置或环境不可用。
- 验证脚本缺失。
- 变更范围过大，超出本地验证能力。

---
name: release-executor
description: Execute Huayan software release process including version bump, changelog, tagging, gate checks, and evidence collection.
---

## Purpose

为 Huayan 版本发布提供标准化执行流程，确保每个发布在构建、测试、编码、可视化验证、人工验收和 Owner Gate 审批等环节均有可追溯证据。

## When to use

- 发布门禁触发（Release Gate 文档中所有检查项需验证）。
- 准备发布资产（二进制、打包、发布说明）。
- 版本号需要提升（CMakeLists.txt 及发布文档）。
- 发布结束时汇总所有验证证据。

## Inputs

- 发布版本号（如 `v0.1`, `v1.0.0.0`）。
- 发布门禁文档路径（如 `docs/02-roadmap/v0.1-runtime-release-gate.md`）。
- 发布就绪清单（如 `docs/07-release/v0.1-release-readiness-checklist.md`）。
- 人工验收文档（如 `docs/07-release/v0.1-manual-acceptance.md`）。

## Outputs

- 发布门禁检查结果表（包含每项的状态与证据路径）。
- 更新后的 `CMakeLists.txt`（版本号提升）diff。
- 发布说明草稿（新特性、已修复 Issue、已知限制、发布资产列表）。
- 截图与录屏证据（参见 `screenshot-capture` 和 `screen-recording` skill）。
- Owner Gate 最终审批结论。

## Steps

1. **预发布验证**：执行完整构建（Release 模式）、运行 ctest、编码检查、可视化启动检查。
2. **收集发布证据**：调用 `screenshot-capture` 和 `screen-recording` 采集 Runtime 运行截图与录屏。
3. **人工验收**：按对应版本的人工验收文档逐项执行，记录每项通过/失败结果。
4. **版本号提升**：更新 `CMakeLists.txt` 中的 `project(... VERSION ...)` 及相关发布文档中的版本号。
5. **编写发布说明**：汇总新特性、已修复 Issue、已知限制、发布资产（二进制/打包文件）。
6. **发布门禁决策**：逐项对照发布门禁文档，任一项失败则阻塞并附原因；全部通过则提请 Owner Gate 最终审批。

## QA Scenarios

### Scenario: 预发布验证发现 ctest 失败

- **Tool**: cmake, ctest
- **Preconditions**: 某次提交导致一个测试用例失败
- **Steps**:
  1. 运行 `cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release && cmake --build build`
  2. 运行 `ctest --test-dir build --output-on-failure`
  3. 发现失败用例，回写失败日志到 Issue
  4. 阻塞发布直到测试修复
- **Expected Result**: ctest 全部通过后发布继续
- **Evidence**: ctest 输出日志、失败用例详情

### Scenario: 版本号提升后遗漏发布文档更新

- **Tool**: grep, git diff
- **Preconditions**: CMakeLists.txt 版本已更新但 `docs/07-release/` 中版本号未同步
- **Steps**:
  1. 用 grep 搜索旧版本号在整个仓库中的出现位置
  2. 逐文件更新 `docs/07-release/` 下所有版本引用
  3. 检查 git diff 确认无遗漏
- **Expected Result**: 所有版本号统一
- **Evidence**: git diff 输出、grep 搜索结果

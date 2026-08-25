---
name: coding
description: Implement scoped Huayan changes on an authorized task branch, then hand the completed change set to the canonical validation Skill.
contract_version: "1"
ownership: scoped-implementation
consumes: gate-record|branch-state|preflight-scope|repository-facts
produces: change-set-handoff
handoff_to: validation
---

# coding

## Purpose

在已通过 Atomic Task Gate 的 GitHub Issue 范围内完成最小必要实现，并保持产品、架构、构建、Qt/QML、安全和许可证边界。

本 Skill 只负责**实现过程和实现边界**。最终验证、失败分类和验证门禁结论统一交给 `validation`；`validation` 不拥有 PR Ready 判断，PR Ready / Review / 交付状态属于 `pr` 与 `code-review`。Coding 自身不声明、不拥有、不修改 PR Ready，也不在 Coding 中维护第二套验证流程。

## When to use

- Registry route 为 `code.cpp`、`ui.qml` 或 `build.cmake`，且任务已进入实现阶段；
- 需要修改 C++、QML、资源注册、CMake 或任务明确允许的工程文件；
- 当前分支是与 Issue 关联的独立任务分支。

当前分支为 `main`、release、stable 或受保护分支时，只允许读取和报告阻断，不得编辑。

## Inputs

| 输入 | 来源 | 要求 |
|---|---|---|
| Issue / PR | GitHub | 范围、非范围、验收标准、依赖和 Owner Gate 明确 |
| Gate record | GitHub | 有效 `gate-record`，确认可进入实现 |
| Route ID | `.agents/registry.json` | 唯一且与任务类型一致 |
| 当前分支 | Git | 独立任务分支，不是受保护分支 |
| 允许修改范围 | Preflight | 文件或目录边界明确 |
| 语义/机器事实源 | Route / repo | 只读取与任务相关的已生效事实 |
| Validation profile | Registry | 交付给 `validation` 的最终验证基线 |

## Outputs

- 严格属于 Issue 范围的实现变更；
- 受影响文件、target、resource、dependency 和行为边界摘要；
- 供 `validation` 使用的 base/head、changed files、Scope、task-specific checks 和已知限制；
- 未解决阻断项或 Owner Gate 缺口。

Coding 不直接声明 `PASS`、Ready 或可合并；这些结论必须由 `validation` 的正式证据支持。

## Steps

1. **确认门禁与分支**：读取 Issue/PR、根契约和 Registry route；确认 Atomic Task、Owner Gate、依赖、开放 PR 冲突和当前分支；对照 Preflight 锁定允许修改范围。
2. **读取最小必要上下文**：读取受影响代码、测试、Schema、CMake 和相关已生效设计；不批量加载无关 Skill、memory 或文档；事实冲突时停止。
3. **实现最小变更**：复用现有模式和命名；不顺带重构无关模块；不引入未批准依赖、网络下载、凭据或技术栈；不删除测试、断言、日志和错误处理来掩盖失败。
4. **维护工程链路**：新增或移动 QML 时检查 `resources.qrc`、`qmldir` 和 import path；修改 CMake 时记录 target、source、resource、dependency、install 和原因；标准 C++ 层不得新增 Qt 依赖。
5. **执行实现期快速反馈**：按当前 Route/Profile 和统一构建指南解析命令，不维护固定的第二套验证命令；LSP 只能作为补充诊断，不能成为全部任务的通用完成门槛。
6. **自查范围与安全**：核对 changed files 与 Preflight；检查凭据、许可证、资源注册、Qt 边界和无关改动；发现范围漂移时回退到任务边界或停止回写。
7. **移交 Validation**：向 `validation` 提供 Route ID、profile、Issue 验收标准、base/head、changed files、平台、Scope、工具可用性、task-specific checks 和已知限制；验证未闭环前保持 Draft，不声明 Ready。

## Validation

Coding 阶段只确认移交条件：

- 分支和范围符合 Preflight；
- 实现变更已完成且无已知未记录漂移；
- QML/CMake/依赖链路已按改动类型维护；
- 未删除或弱化测试、安全检查、日志和错误处理；
- 已整理 `validation` 所需全部输入；
- 实现期快速反馈结果已记录，未运行项未伪造。

最终验证标准只以 Registry validation profile、Issue 验收标准和 `validation` Skill 为准。

## GitHub write-back

- 实现计划、范围变化、阻断和结果写回当前 Issue/PR；
- PR 正文列出变更文件、实现摘要、风险和 Validation 状态；
- 正式验证证据由 `validation` 回写；
- Chat 只给出简短摘要和 GitHub 指针。

## Contract

| 字段 | 值 |
|---|---|
| contract_version | 1 |
| ownership | scoped-implementation |
| consumes | gate-record / branch-state / preflight-scope / repository-facts |
| produces | change-set-handoff |
| handoff_to | validation |
| build_entry | 仅 `build.cmd`（Windows）/ `./build.cmd`（POSIX）；禁止自拼裸 CMake/Ninja/MSBuild/CTest 产品构建链（窄例外见 `qt-cmake-qml-rules.md`「统一构建入口」） |

### 统一构建入口硬门禁（#2235/#2236）

- 任何产品 / 开发任务的编译级验证只走统一入口 `build.cmd`（Windows）/ `./build.cmd`（POSIX），并使用已定义的 command / scope / config / platform / preset 语义。
- 禁止 Agent 自拼裸 `cmake` 构建链（含 `-S/-B`、`--build` 等子命令）、`ninja` / `make` / `msbuild`、直接 `ctest`、直接调用编译器 / linker、自造脚本编排器或 IDE 私有 build action 作为产品构建或验收替代路径。
- 当任务通过 `build.cmd` 暴露构建体系缺陷时，不得绕过统一入口自造构建路径伪装 PASS；先分类 `task regression | pre-existing product defect | build-system defect | environment`，build-system defect 进入独立 `build.cmake` Atomic Task，当前任务按真实证据 `partial / blocked` 或受控继续。

## Handoff

完成的最小变更集合以 `change-set-handoff` 移交 `validation`；不直接进入 Review、Commit、PR、Merge 或 Owner waiver。

## Forbidden

- 在 `main` 或受保护分支编辑、提交、推送、重置、变基或发布；
- 绕过 Issue、Atomic Task Gate、Owner Gate、独立分支或 PR；
- 在 Coding 中复制另一套验证命令、失败分类或证据格式；
- 把裸 CMake/CTest/Ninja/MSBuild、固定构建目录或特定 LSP 设为通用默认流程，或自拼产品构建链替代统一入口 `build.cmd`（根 `build.sh` 已退役，不再作为公开入口）；
- 自动声明 Ready、自动合并或自动关闭 Issue；
- 引入 GPL-only、Commercial-only、无许可证或未批准依赖；
- 提交凭据、生产配置、客户数据或现场敏感信息。

## Stop conditions

- 当前分支为受保护分支或分支状态不安全；
- Issue 非 Atomic、验收标准缺失或范围与开放 PR 冲突；
- 需要未批准的产品、模型、架构、UI、安全、权限或依赖决策；
- 前置 PR 未合并；
- 实际修改必须越过 Preflight 范围；
- 工具链不可用且无法形成准确的 NOT-RUN 移交；
- 正式事实源互斥或当前实现无法支持既定语义。

## 3O alignment

- `atomic-task-gate` 决定是否可进入实现；
- `branch-lifecycle` 管理任务分支；
- `validation` 是唯一最终验证 Owner；
- `git-commit` 与 `pr` 负责提交和 PR 交付；
- Owner Gate 对产品、架构、安全、权限、依赖和发布决策保持上位约束。

---
name: repo-cartographer
description: Map and document Huayan repository structure, CMake target dependencies, QML/qrc relationships, and architecture layers.
---

## Purpose

生成并维护 Huayan 仓库的代码地图，涵盖目录结构、CMake target 依赖关系、QML/qrc 模块关系、Docs 文档与代码的交叉引用，帮助新贡献者和 AI Worker 快速理解项目骨架。

## When to use

- 新贡献者或 AI Worker 首次接手仓库时需要了解整体结构。
- 大范围重构前需要评估影响面。
- 新增模块或 CMake target 后需要更新依赖关系图。
- PR Review 时需确认改动是否破坏模块边界。
- 定期（每 release 周期）刷新代码地图以保持准确性。

## Inputs

- 仓库根目录路径。
- 输出目标：默认回写当前 GitHub Issue/PR；只有 Atomic Task 明确批准长期正式文档时，才写入文档治理规则指定的 canonical 目录。

## Outputs

- 仓库代码地图文档（Markdown 格式），包含以下章节：
  - 目录结构总览（关键目录树，标注设计与运行时边界）。
  - CMake target 依赖图（target 间链接关系）。
  - QML / qrc 关系表（qrc 文件与所含 QML 组件映射）。
  - 模块依赖拓扑（`apps/services → src`、内外层与 Qt Adapter 的依赖方向）。
  - 外部依赖清单（Qt 模块、第三方库、许可证）。
- 证据位置：当前 GitHub Issue/PR；获批的长期地图按主题进入 `docs/zh-CN/04-系统架构/`，不得创建第二架构入口。

## Steps

1. **扫描目录结构**：遍历仓库顶层及二级目录，识别关键目录（`apps/`、`services/`、`src/`、`schemas/`、`docs/`、`.agents/`、`tests/`、`examples/`、`tools/`）。
2. **解析 CMake 关系**：读取所有 `CMakeLists.txt`，提取 `add_executable`、`add_library`、`target_link_libraries` 声明，构建 target 依赖图。
3. **解析 QML 关系**：读取所有 `resources.qrc` 文件，提取 `<file>` 声明；读取 `qmldir` 文件，提取模块声明，构建 QML 组件到 qrc 的映射。
4. **分析模块边界**：按 ADR-HY-006 识别 `apps/services`、`src` 内外层、`schemas` 与 Qt Adapter 的依赖方向，标记违规循环或反向依赖。
5. **生成代码地图**：将结果作为任务证据回写当前 GitHub Issue/PR；只有任务明确批准时才更新 canonical 架构文档。
6. **交叉验证**：用 `git grep` 抽查关键文件路径和 target 名称，确保地图中每条记录与实际代码一致。

## QA Scenarios

### Scenario: 新增 CMake target 后代码地图过时

- **Tool**: cmake, grep
- **Preconditions**: 仓库新增了一个 shared/network 库，代码地图未更新
- **Steps**:
  1. 读取当前 Issue/PR 中上一版代码地图证据
  2. 重新执行扫描步骤 1-4
  3. 确认新的 shared/network target 及其依赖关系已出现在地图中
- **Expected Result**: 代码地图包含新 target，依赖关系正确
- **Evidence**: Issue/PR 中的更新证据；若获批修改 canonical 文档，则附对应 diff

### Scenario: QML 文件未在任何 qrc 中注册

- **Tool**: glob, grep
- **Preconditions**: 新增 MyWidget.qml 文件但未加入 resources.qrc
- **Steps**:
  1. 用 glob 查找所有 .qml 文件
  2. 用 grep 检查每个 .qml 是否出现在 resources.qrc 中
  3. 列出未注册的 QML 文件清单
- **Expected Result**: 所有 QML 文件均被 qrc 覆盖或已明确标记为试验性文件
- **Evidence**: 未注册 QML 文件清单、最终 qrc 覆盖报告

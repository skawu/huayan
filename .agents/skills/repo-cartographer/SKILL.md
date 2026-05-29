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
- 输出目标文件路径（默认 `docs/04-development/repo-codemap.md`）。

## Outputs

- 仓库代码地图文档（Markdown 格式），包含以下章节：
  - 目录结构总览（关键目录树，标注设计与运行时边界）。
  - CMake target 依赖图（target 间链接关系）。
  - QML / qrc 关系表（qrc 文件与所含 QML 组件映射）。
  - 模块依赖拓扑（shared/core、runtime、designer 之间的依赖方向）。
  - 外部依赖清单（Qt 模块、第三方库、许可证）。
- 证据路径：`docs/04-development/repo-codemap.md`

## Steps

1. **扫描目录结构**：遍历仓库顶层及二级目录，识别关键目录（`runtime/`、`designer/`、`shared/core/`、`docs/`、`.agents/`、`tests/`、`examples/`、`tools/`）。
2. **解析 CMake 关系**：读取所有 `CMakeLists.txt`，提取 `add_executable`、`add_library`、`target_link_libraries` 声明，构建 target 依赖图。
3. **解析 QML 关系**：读取所有 `resources.qrc` 文件，提取 `<file>` 声明；读取 `qmldir` 文件，提取模块声明，构建 QML 组件到 qrc 的映射。
4. **分析模块边界**：识别 shared/core 公共层、Runtime 层、Designer 层之间的依赖方向，标记任何违规的循环依赖或反向依赖。
5. **生成代码地图**：将以上分析结果组织为结构化 Markdown 文档，写入指定输出路径。
6. **交叉验证**：用 `git grep` 抽查关键文件路径和 target 名称，确保地图中每条记录与实际代码一致。

## QA Scenarios

### Scenario: 新增 CMake target 后代码地图过时

- **Tool**: cmake, grep
- **Preconditions**: 仓库新增了一个 shared/network 库，代码地图未更新
- **Steps**:
  1. 读取旧版 `docs/04-development/repo-codemap.md`
  2. 重新执行扫描步骤 1-4
  3. 确认新的 shared/network target 及其依赖关系已出现在地图中
- **Expected Result**: 代码地图包含新 target，依赖关系正确
- **Evidence**: 更新后的 `repo-codemap.md` diff

### Scenario: QML 文件未在任何 qrc 中注册

- **Tool**: glob, grep
- **Preconditions**: 新增 MyWidget.qml 文件但未加入 resources.qrc
- **Steps**:
  1. 用 glob 查找所有 .qml 文件
  2. 用 grep 检查每个 .qml 是否出现在 resources.qrc 中
  3. 列出未注册的 QML 文件清单
- **Expected Result**: 所有 QML 文件均被 qrc 覆盖或已明确标记为试验性文件
- **Evidence**: 未注册 QML 文件清单、最终 qrc 覆盖报告

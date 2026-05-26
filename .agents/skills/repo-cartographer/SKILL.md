# repo-cartographer（仓库制图）

## 描述

生成 Huayan 项目代码地图，覆盖 Designer、Runtime、shared/core、docs、tests、CMake、qrc 和 QML 的引用关系。

## 输入

- 仓库根路径
- 关注的模块列表（默认全部）

## 处理步骤

1. 非侵入式目录分析：遍历目录结构，不修改文件。
2. 关键文件识别：
   - CMakeLists.txt（构建目标）
   - resources.qrc（QML 资源注册）
   - qmldir（QML 模块注册）
   - QML 文件和 C++ 源文件
3. 关系映射：
   - Distinguish between `.agents/skills/`（共享 AI Skills）和 `.opencode/skills/`（OpenCode Skills，兼容层）。
   - 记录 CMake target 依赖、qrc 注册、QML import 关系。
4. 输出结构化代码地图。

## 输出

代码地图包含：

- 目录概览
- 关键模块及路径
- 构建依赖关系（CMake target 图）
- QML ↔ C++ 交互点
- 数据流：Model → Service → ProtocolAdapter 链
- 技能归属：明确 `.agents/skills/`（规范源）与 `.opencode/skills/`（兼容层）的关系。

## 约束

- 不修改任何文件。
- 不执行构建或测试。

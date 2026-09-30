# Qt / QML / CMake 规则

本规则适用于 Registry 的 `ui.qml` 和 `build.cmake` route。构建命令、Scope、Preset 和工具链要求以 `docs/zh-CN/07-开发指南/统一构建使用指南.md` 与当前 CMake 机器事实为准。

## QML 资源与启动链

- 修改或新增 `.qml` 文件后，检查对应 `resources.qrc` 和 `qmldir`。
- 新组件必须通过当前模块注册方式可达，不得依赖开发机偶然 import path。
- 修改启动链路后必须验证 QML import path、`rootObjects()`、故障回退页面和启动日志。
- QML 不得直接连接现场协议；必须通过项目批准的 Adapter、应用服务或模型边界。

## CMake

- 修改 `CMakeLists.txt` 必须说明受影响的 target、source、resource、dependency 和原因。
- 新增源文件、QML、资源、测试或安装项必须进入对应当前 target 和验证链。
- 不得新建平行构建入口、临时下载器或与当前 Scope/Preset 冲突的配置文件。

## 统一构建入口（#2235/#2236 硬门禁，fail-closed）

- 根 `build.cmd` 是**唯一公开产品构建入口**：Windows `build.cmd <command>`，Linux/macOS/POSIX `./build.cmd <command>`（根 `build.sh` 已于 #2190/PR #2191 退役，不再作为公开入口）。`doctor`、`dev`、`verify`、`release` 的命令与参数语义跨平台一致。
- 任何产品 / 开发任务的编译级验证**必须**通过 `build.cmd` 已定义的 command / scope / config / platform / preset 语义，Agent 不得为了完成当前任务自行拼装另一条产品构建链。
- **禁止**把以下命令自行组合成产品构建或验收替代路径：`cmake -S/-B` / `cmake --build`、`ninja` / `make` / `msbuild`、直接 `ctest` 承担完整产品验证、直接调用编译器 / linker、自造 Python·PowerShell·Shell 编排器、IDE 私有 build action 作为正式构建证据。
- **窄例外（仅限构建体系自身）**：原生 `cmake` / `ctest` / `ninja` 等底层命令只允许用于：① 统一构建体系（Route `build.cmake`）自身的实现与脚本型单测；② 已明确授权的构建体系故障诊断（定位 `build.cmd` 内部某一阶段）；③ 正式构建文档明确要求的底层兼容性专项测试。这些底层命令只能作为**内部 / 诊断证据**，不能替代最终产品构建 PASS；修复完成后仍须回到 `build.cmd` 对受影响 scope 做最小充分复验。
- **禁止绕过构建体系缺陷**：当业务 / 产品任务通过 `build.cmd` 暴露构建体系缺陷（缺失 scope、错误工具链发现、错误依赖装配、跨平台问题等）时，Agent 不得绕过 `build.cmd` 自行完成构建，也不得通过临时 PATH、手工 CMake/Ninja pipeline、另建 build script 把任务伪装为 PASS；应先区分 `task regression | pre-existing product defect | build-system defect | environment`，build-system defect 进入独立 `build.cmake` Atomic Task / Follow-up，当前产品任务按真实证据 `partial / blocked` 或受控继续，不得把绕过结果计为正式构建证据。
- 统一构建体系不是一次性交付；后续产品开发持续消费它并把真实缺陷回流（`产品任务使用 build.cmd → 暴露缺陷/缺口 → 独立构建任务修复 → build.cmd 复验 → 基线收敛`），禁止“每个 Agent 自己找工具链/拼命令，构建体系长期无人使用”的反模式。

## 构建与验证

- 工具链缺失、Qt Kit 歧义或 ABI 不匹配时必须失败并列出诊断；不得静默切换编译器、Qt、生成器或技术栈。
- QML/UI 任务还必须执行当前 Issue 规定的启动、状态、视觉或人工验收。

> 构建入口硬门禁由 `tools/project-gates/check_core_skill_boundaries.py`（CSB090）以 fail-closed 回归守护；Coding / Validation / Review Skill 已同步引用本规则章节。

## 禁止事项

- 不得因 UI 实现方便把领域逻辑降格为 QML 胶水。
- 不得让 `src/foundation`、`src/domain`、`src/application` 依赖 Qt。
- 不得绕过资源注册、启动错误处理或测试来掩盖运行问题。
- 不得引入 GPL-only 或 Commercial-only Qt 扩展或第三方依赖。

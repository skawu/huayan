# 环境与构建入口导航

> lifecycle: active-derived  
> source_type: formal build guide / Registry validation profiles / current CMake  
> source_ref: `docs/zh-CN/07-开发指南/统一构建使用指南.md`、根 `build.cmd`、`.agents/registry.json`  
> reviewed_on: 2026-08-20

本文件不保存固定个人工具路径、一次性全绿计数、旧裸 CMake 命令或历史构建参数。

## 当前入口

- 根 `build.cmd` 是唯一公开构建入口；
- Windows：`build.cmd <command> [options]`；
- Linux/macOS：同一文件使用 `./build.cmd <command> [options]`；
- 具体 `doctor/dev/verify/release`、Scope、Preset、Qt Kit 和构建目录以正式统一构建指南及当前脚本输出为准；
- Qt/CMake/编译器/生成器不得因本机可用性静默切换；缺失时由 doctor/validation 记录 environment 或 infrastructure 证据；
- raw CMake/CTest 只在正式构建指南或定向诊断明确允许时使用，不形成第二构建流程。

## 环境事实所有者

| 事实类型 | 所有者 |
|---|---|
| 项目最低 Qt/CMake/C++ 要求 | 当前 CMake、正式开发指南 |
| 用户具体 Qt 安装路径和 Kit | `CMakeUserPresets.json`、命令参数或本机配置；不进入共享 memory |
| Scope 对 target/feature 的映射 | 当前 CMake/Scope 机器事实 |
| required checks | Registry validation profile + 当前 Issue 验收标准 |
| 当前构建/测试结果 | 当前 Issue/PR Validation Evidence |
| 缓存、依赖、运行环境问题 | 当前日志/Issue；不得长期固化为默认基线 |

## 已退役内容

以下旧摘要不再作为默认事实：

- 固定 `C:\Qt\...`、Ninja、CMake 个人路径/版本组合；
- `cmake -B build ...` 作为通用入口；
- `HUAYAN_BUILD_REALTIME=OFF`、`FETCHCONTENT_SOURCE_DIR_SPDLOG` 等历史参数；
- “70/70 全绿”等时点结果；
- 固定删除 `build/CMakeCache.txt` / `build/_deps` 的缓存处理；
- 通过 memory 规定 PATH、QML import 或工具链切换。

需要复用的本机提示应进入 non-canonical Adapter 或当前 Issue，而不是所有 Agent 默认读取的共享 memory。

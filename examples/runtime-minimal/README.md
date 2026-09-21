# Runtime 最小演示工程

> Status: demo
> Maintainer: Project Owner
> Last updated: 2026-09-15

## 概述

本目录包含 Huayan Runtime 最小演示工程，用于验证 ProjectDocument → Runtime → DataFlow 的最小闭环。

本示例只提供当前工程资产和可执行入口说明，不代表其引用的全部历史演示能力已经达到当前版本验收状态。实际构建、测试和启动结果必须以当前仓库机器事实与本地验证为准。

## 使用方式

Huayan 当前唯一公开构建入口为仓库根 `build.cmd`。`runtime-minimal` Scope 只构建 Runtime 产品；构建目录和安装目录由 `<platform>-<config>-<scope>` preset 规则派生，不使用固定 `build/bin` 路径。

### Windows / MSVC

```bat
build.cmd dev --scope runtime-minimal --platform win-msvc --config Debug

build\win-msvc-debug-runtime-minimal\install\bin\HuayanRuntime.exe ^
  --project examples\runtime-minimal\minimal-demo.hy
```

### Linux / GCC

```bash
./build.cmd dev --scope runtime-minimal --platform linux-gcc --config Debug

build/linux-gcc-debug-runtime-minimal/install/bin/HuayanRuntime \
  --project examples/runtime-minimal/minimal-demo.hy
```

`dev` 流程包含配置、构建、单元测试、安装、安装后 smoke 与报告阶段。若只需要正式受影响范围验证，使用：

```text
build.cmd verify --scope runtime-minimal --platform <platform> --config <Debug|Release>
```

若本地环境未满足 Qt/编译器等前置条件，应记录为 `NOT-RUN` 或明确环境失败，不得把未执行写成 PASS。

## 工程结构

```text
runtime-minimal/
├── README.md              # 本文件
└── minimal-demo.hy        # 最小演示工程
```

## 演示范围

- ProjectDocument 工程加载；
- Tag 数据驱动 UI 属性的 DataFlow：tag → BindingModel → UI property；
- 示例中的模拟数据配置与 Runtime 页面加载。

具体能力是否可计入当前版本 Acceptance，以对应产品任务、测试注册和真实 Runtime 验证为准；示例资产本身不构成验收证明。

## 当前未包含

- 本示例不作为 EventFlow 动作闭环验收资产；
- 本示例不作为数据质量 UI 渲染完整性的发布证明；
- 未执行真实 Runtime smoke 时，不得仅依据工程文件可读取而宣称运行链 PASS。

## 相关事实源

- 仓库根 `build.cmd`：唯一公开构建入口；
- `cmake/scope-targets.cmake`：Scope → 产品目标事实；
- `cmake/scripts/HuayanBuild.cmake`：构建/安装目录与流水线事实；
- `apps/runtime/CMakeLists.txt`：Runtime target = `HuayanRuntime`；
- `tests/README.md`：测试域与验收结果解释规则。

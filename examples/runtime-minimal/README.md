# Runtime 最小演示工程

> Status: demo
> Maintainer: Project Owner
> Last updated: 2026-05-18

## 概述

本目录包含 Huayan Runtime 最小演示工程，用于验证 ProjectDocument → Runtime → DataFlow 的最小闭环。

## 使用方式

```bash
# 确保已构建 Runtime
cmake -B build -DCMAKE_PREFIX_PATH=/opt/Qt/6.8.3/gcc_64
cmake --build build --parallel

# 启动 Runtime 加载演示工程
build/bin/SCADARuntime --project examples/runtime-minimal/minimal-demo.hy
```

## 工程结构

```
runtime-minimal/
├── README.md              # 本文件
└── minimal-demo.hy        # 最小演示工程
```

## 演示范围

- V0.1 schema 下的 ProjectDocument 加载
- Tag 数据驱动 UI 属性（DataFlow：tag → BindingModel → UI property）
- 模拟数据源（MockTagService + simulated_points.json，详见 #274）
- Runtime 可独立加载并显示最少页面

## 当前未包含

- EventFlow actionModels：当前示例仅演示 DataFlow（tag → property 单向绑定），未包含动作触发。后续可结合 #150/#148 扩展。
- quality 状态 UI 显示：quality 信号已在 #244/#245 实现消费链路，UI 质量状态渲染为后续任务。

## 依赖

- #274 Runtime 模拟数据源测试框架
- #245 quality 消费链路
- #244 ModbusAdapter

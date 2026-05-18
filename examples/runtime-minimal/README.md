# Runtime 最小演示工程

> Status: demo
> Maintainer: Project Owner
> Last updated: 2026-05-18

## 概述

本目录包含 Huayan Runtime 最小演示工程，用于证明 ProjectDocument → Runtime → DataFlow / EventFlow 的最小闭环可用。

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

- ProjectDocument 加载
- Tag 数据驱动 UI 属性（DataFlow）
- 按钮触发动作（EventFlow）
- 模拟数据源（通过 MockTagService）
- Runtime 可独立运行

## 依赖

- #274 Runtime 模拟数据源测试框架
- #245 quality 消费链路
- #244 ModbusAdapter
- #239 libmodbus 子模组

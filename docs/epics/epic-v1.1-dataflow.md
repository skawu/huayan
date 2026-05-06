# Epic: V1.1 数据流引擎

> 状态：🔄 开发中
> 目标版本：V1.1.0.0
> 负责人：DeepSeek

---

## 概述

构建 Huayan 核心数据流引擎，实现从数据源到 UI 绑定的完整数据通路。

## 范围

### 包含
- BindingEngine 完整实现
- ActionExecutor 完整实现
- FlowRuntime 数据流编排
- 数据绑定 QML 组件
- 单元测试 + 集成测试

### 不包含
- 事件流机制（见 `epic-v1.1-eventflow.md`）
- 协议适配器（V1.2 规划）

## 任务分解

| 任务 | 分支 | 状态 |
|------|------|------|
| BindingEngine 骨架 | `feature/v1.1-binding-engine-skeleton` | ✅ 已完成 |
| ActionExecutor 骨架 | `feature/v1.1-action-executor-skeleton` | ✅ 已完成 |
| FlowRuntime Wireup | `feature/v1.1-flow-runtime-wireup` | ✅ 已完成 |
| BindingEngine 完整实现 | `feature/v1.1-binding-engine-impl` | 📋 待开始 |
| ActionExecutor 完整实现 | `feature/v1.1-action-executor-impl` | 📋 待开始 |
| 数据流集成测试 | `feature/v1.1-dataflow-integration` | 📋 待开始 |

## 依赖

- CI 路径感知优化（PR #68）✅
- 执行者工作流标准 📋

## 验收标准

- [ ] BindingEngine 通过单元测试
- [ ] ActionExecutor 通过单元测试
- [ ] FlowRuntime 可编排完整数据流
- [ ] Designer 中可配置数据绑定
- [ ] Runtime 中数据绑定实时生效
- [ ] CI 全流水线通过

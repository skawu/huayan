## Why

V0.2.0.0 是 Huayan 工程核心里程碑（IEC 61499 功能块框架），其发布门禁 23 项检查点中已完成 17 项，剩余 5 项未关闭。这导致 V0.2.0.0 无法正式宣告完成，进而阻塞 V0.4.x 微服务系列的启动。当前 V0.3.x Designer 系列已基本完成，关闭 V0.2.0.0 门禁是最优先的前提工作。

## What Changes

- **#7 FB 类型继承/组合规则** — 为 IEC 61499 功能块类型系统添加继承层级和组合约束的文档规范，明确 BasicFunctionBlock/ServiceInterfaceFunctionBlock/CompositeFunctionBlock 之间的继承关系与组合限制
- **#19 CTest 基线维护** — 修复已禁用的 test_runtime_integration 测试，建立 CTest 全量通过的基线，确保 CMake 构建后 ctest 零失败
- **#20 ModelValidator 接口抽象** — 将 ProjectValidator 的 7 条验证规则提炼为接口抽象层，使验证逻辑不绑定于具体模型类型
- **#22 发布门禁文档更新** — 核对 V0.2.0.0 路线图文档中 23 项检查点列表，修正计数不一致（文档声称 23 项但仅列出了 17 项），补齐遗漏的检查点条目
- **#23 多轨道并行依赖对齐** — 对 V0.2.0.0 路线图的多轨道并行依赖矩阵进行最终审核，确保与 V0.3.x/V0.4.x 的实际依赖关系一致

## Scope

### In

- IEC 61499 功能块类型继承层级文档（仅文档，无代码变更）
- `test_runtime_integration` 测试修复或标记，CTest 全量通过基线
- `ProjectValidator` → `IModelValidator` 接口抽象重构（无逻辑变更）
- `v0.2.0.0-roadmap.md` 发布门禁检查点列表补齐
- 多轨道并行依赖矩阵审核与对齐

### Out

- 新增功能块类型或修改现有功能块代码
- 新增测试用例（仅修复现有测试）
- 新增验证规则（仅抽象现有规则）
- V0.2.0.0 路线图文档的实质性内容重写（仅补齐缺失条目和修复计数）

## Capabilities

### New Capabilities

- `fb-type-inheritance`: IEC 61499 功能块类型的继承层级和组合规则文档
- `ctest-baseline`: CTest 全量测试基线，确保所有活跃测试目标通过
- `model-validator-abstraction`: 模型验证器接口抽象层，支持多模型类型注入
- `release-gate-docs`: V0.2.0.0 发布门禁文档完整性检查和核对
- `track-dependency-alignment`: 多轨道并行依赖矩阵对齐

### Modified Capabilities

<!-- None -->

## Impact

- 文档: docs/02-roadmap/v0.2.0.0-roadmap.md — 更新发布门禁检查点列表
- 源码: src/iec61499/ — 添加类型继承/组合文档；src/common/core/validation/ — ModelValidator 接口抽象
- 测试: tests/iec61499/CMakeLists.txt — 处理 test_runtime_integration；全量 CTest 验证通过
- 架构: V0.4.x 微服务系列的前置条件解除

## Why

IEC 61499 定义了 Composite FB（复合功能块）作为 Basic FB、Service FB、Subapplication 的结构化拓扑容器。V0.2.0.0 Engineering Core 已实现了 Basic FB 类型系统（#5）和 FBTypeRegistry（#5），下一步需要支持 Composite 跨类型嵌套才能形成完整的 IEC 61499 FB 类型系统。此能力是 V0.2.0.0 Release Gate 的 P0 阻塞项 (#6)。

## What Changes

### 新增
- `CompositeFB` 运行时类（继承 `FunctionBlock`）
- `CompositeFBTypeDefinition` 数据模型（扩展 FBTypeDefinition，含 internalFBNetwork）
- CompositeFB 的 JSON 序列化/反序列化
- FBTypeRegistry Composite 类型注册 + 实例化支持
- Adapter fbTypesToJson/fbTypesFromJson 的 Composite 分支

### 约束
- MVP：类型名 + internal FB network（子 FB 列表 + 连接列表），嵌套深度 ≤ 1
- 不支持 ECC 模板
- Composite FB 的 toJson/fromJson 格式与 Serializer::serialize() 字节级一致
- 现有 FBTypeDefinition JSON 格式向后兼容

### 范围 OUT（V0.2.0.0）
- 多层嵌套 CompositeFB
- CompositeFB 的 ECC（执行控制图）
- CompositeFB 的参数化/模板化

## Capabilities

### New Capabilities
- `composite-fb`: Composite FB 类型定义、实例化、序列化、注册

### Modified Capabilities
-（无—IEC 61499 领域尚无现有 specs）

## Impact

### 新增文件
- `src/iec61499/CompositeFB.h/.cpp` — CompositeFB 运行时类
- `src/iec61499/CompositeFBTypeDefinition.h/.cpp` — 类型定义数据模型
- `tests/iec61499/test_composite_fb.cpp` — 测试

### 修改文件
- `src/iec61499/FBTypeRegistry.h/.cpp` — registerCompositeType, createComposite
- `src/iec61499/Serializer.h/.cpp` — CompositeFB 序列化方法
- `src/iec61499/adapter/ProjectDocumentModelAdapter.h/.cpp` — Composite 分支
- `src/iec61499/CMakeLists.txt` — 注册新文件
- `src/iec61499/iec61499_types.cpp` — 注册新类型
- `tests/iec61499/CMakeLists.txt` — 注册测试

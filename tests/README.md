# 测试目录

## 目录结构

```
tests/
├── unit/             # 单元测试（Qt Test Framework）
├── iec61499/         # IEC 61499 模型与引擎测试
├── README.md         # 本文件
```

## 当前 CTest 测试列表

| 测试 | 文件 | 覆盖内容 |
|------|------|----------|
| test_runtimedatabridge | test_runtimedatabridge.cpp | RuntimeDataBridge tag 读写、快照、信号 |
| test_bindingengine | test_bindingengine.cpp | 绑定注册/更新/取消、信号、回退、5种属性 |
| test_projectfilereader | test_projectfilereader.cpp | ProjectDocument 读写、老旧格式兼容、错误处理 |
| test_statictagservice | test_statictagservice.cpp | 静态 tag 注册、类型校验、重复检测、数据质量 |
| test_actionexecutor | test_actionexecutor.cpp | ActionExecutor 写 tag/设置属性/切页/失败路径 |
| test_tagquality | test_tagquality.cpp | TagQuality 枚举、序列化、信号、状态转移 |

### IEC 61499 测试

| 测试 | 文件 | 覆盖内容 |
|------|------|----------|
| test_basic_blocks | test_basic_blocks.cpp | AI/AO/DI/DO/PID 基础功能块缩放、滤波、序列化 |
| test_ecc_engine | test_ecc_engine.cpp | ECCEngine 状态转移、算法执行、事件驱动语义 |
| test_fbnetwork_serializer | test_fbnetwork_serializer.cpp | FB 网络 JSON 序列化/反序列化、往返字节校验 |
| test_integration | test_integration.cpp | ECC 引擎 + FB 网络 + 序列化集成测试 |
| test_model_validator | test_model_validator.cpp | DeviceModel 校验（空名称、重复 ID、孤立连接） |
| test_fbtype_definition | test_fbtype_definition.cpp | FBTypeDefinition 构造、JSON 序列化、合法性校验 |
| test_fbtype_registry | test_fbtype_registry.cpp | FBTypeRegistry 注册/查找/创建、SIFBRegistry 内置类型 |
| test_adapter | test_adapter.cpp | ProjectDocumentModelAdapter FB 类型 JSON 导入/导出 |
| test_hy_roundtrip | test_hy_roundtrip.cpp | DeviceModel + FB 类型通过 ProjectDocument .hy 文件往返 I/O |
| test_composite_fb_type | test_composite_fb_type.cpp | CompositeFBTypeDefinition 内部网络 JSON 往返、合法性校验 |
| test_composite_fb_runtime | test_composite_fb_runtime.cpp | CompositeFunctionBlock 子 FB 初始化、端口匹配、运行时执行 |
| test_composite_fb_registry | test_composite_fb_registry.cpp | Composite FB 类型注册、创建、Basic/Composite 共存 |
| test_composite_fb_adapter | test_composite_fb_adapter.cpp | Composite FB 类型通过 Adapter 与 ProjectDocument JSON 互通 |

## 运行测试

```bash
# 构建
cmake -B build -DCMAKE_PREFIX_PATH=/opt/Qt/6.8.3/gcc_64
cmake --build build --parallel

# 运行全部 CTest
ctest --test-dir build --output-on-failure

# 运行单个测试（单元测试）
./build/bin/test_bindingengine
./build/bin/test_actionexecutor
QT_QPA_PLATFORM=offscreen ./build/bin/test_bindingengine

# 运行单个测试（IEC 61499）
./build/bin/test_ecc_engine
./build/bin/test_basic_blocks

# 运行全部测试
ctest --test-dir build -R "^test_" --output-on-failure
```

## 添加新测试

### 单元测试（`tests/unit/`）

1. 在 `tests/unit/` 下创建 `test_<name>.cpp`
2. 在 `tests/unit/CMakeLists.txt` 中添加：
   ```
   huayan_add_unit_test(test_<name> test_<name>.cpp)
   ```
3. `huayan_add_unit_test` 会自动：
   - 链接 HuayanShared 和 Qt6::Test
   - 添加 include 路径
   - 注册到 CTest
   - 设置 `QT_QPA_PLATFORM=offscreen` 环境变量

### IEC 61499 测试（`tests/iec61499/`）

1. 在 `tests/iec61499/` 下创建 `test_<name>.cpp`
2. 在 `tests/iec61499/CMakeLists.txt` 中添加：
   ```
   huayan_add_iec61499_test(test_<name>
       SOURCES test_<name>.cpp
   )
   ```
3. `huayan_add_iec61499_test` 会自动：
   - 链接 `huayan_iec61499_model` 和 Qt6::Test
   - 添加 include 路径
   - 注册到 CTest
   - 设置 `QT_QPA_PLATFORM=offscreen` 环境变量
   - 支持可选的 `LINK_LIBRARIES` 和 `COMPILE_DEFINITIONS` 参数

## 平台说明

- **Linux**: 需要 Qt 6.8+，使用 `QT_QPA_PLATFORM=offscreen` 在无头环境运行
- **Windows**: 无需特殊设置，直接运行
- **CI**: GitHub Actions 使用 `QT_QPA_PLATFORM=offscreen` 确保无头运行

## 测试覆盖

当前 19 个测试覆盖：

### 单元测试（6 个）
- 数据桥接层：test_runtimedatabridge
- 绑定引擎层：test_bindingengine
- 动作执行层：test_actionexecutor
- 数据质量层：test_tagquality
- 静态数据层：test_statictagservice
- 工程文档层：test_projectfilereader

### IEC 61499 测试（13 个）
- 基础功能块：test_basic_blocks
- ECC 引擎：test_ecc_engine
- FB 网络序列化：test_fbnetwork_serializer
- 集成测试：test_integration
- 模型校验：test_model_validator
- FB 类型定义：test_fbtype_definition
- FB 类型注册：test_fbtype_registry
- 适配器：test_adapter
- .hy 文件往返：test_hy_roundtrip
- Composite FB 类型：test_composite_fb_type
- Composite FB 运行时：test_composite_fb_runtime
- Composite FB 注册：test_composite_fb_registry
- Composite FB 适配器：test_composite_fb_adapter

# 测试目录

## 目录结构

```
tests/
├── unit/             # 单元测试（Qt Test Framework）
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

## 运行测试

```bash
# 构建
cmake -B build -DCMAKE_PREFIX_PATH=/opt/Qt/6.8.3/gcc_64
cmake --build build --parallel

# 运行全部 CTest
ctest --test-dir build --output-on-failure

# 运行单个测试
./build/bin/test_bindingengine
./build/bin/test_actionexecutor
QT_QPA_PLATFORM=offscreen ./build/bin/test_bindingengine

# 运行全部单元测试
ctest --test-dir build -R "^test_" --output-on-failure
```

## 添加新测试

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

## 平台说明

- **Linux**: 需要 Qt 6.8+，使用 `QT_QPA_PLATFORM=offscreen` 在无头环境运行
- **Windows**: 无需特殊设置，直接运行
- **CI**: GitHub Actions 使用 `QT_QPA_PLATFORM=offscreen` 确保无头运行

## 测试覆盖

当前 6 个测试覆盖：
- 数据桥接层：test_runtimedatabridge
- 绑定引擎层：test_bindingengine
- 动作执行层：test_actionexecutor
- 数据质量层：test_tagquality
- 静态数据层：test_statictagservice
- 工程文档层：test_projectfilereader

# 本地构建与 CTest 最小验证基线

> Status: canonical
> Maintainer: Project Owner
> Last updated: 2026-05-19
> 关联：#155

## 概述

当 GitHub Actions 额度不足或流水线不可用时，所有代码变更必须通过本地构建和 CTest 验证。

本文档定义本地验证的硬性最小要求，以及验证优先级顺序。

## 前置条件

- CMake 3.22+
- Qt 6.8.3（Linux）或 Qt 6.8+（Windows）
- C/C++ 编译器（gcc / Clang / MSVC）
- libmodbus v3.1.12（作为 git submodule 管理）

## 构建命令

```bash
# 首次构建或清理重建
cmake -B build -DCMAKE_PREFIX_PATH=/opt/Qt/6.8.3/gcc_64 -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel

# 增量构建（仅重新编译修改的文件）
cmake --build build --parallel
```

详细构建说明见 `docs/04-development/cmake-build-and-install.md`。

## CTest 运行

```bash
# 运行全部测试
ctest --test-dir build --output-on-failure

# 运行单个测试
QT_QPA_PLATFORM=offscreen ./build/bin/test_<name>
```

测试列表与添加新测试的方法见 `tests/README.md`。

## 当前测试状态

**7 个 CTest，64 个测试用例，100% 通过。**

| 测试名称 | 用例数 | 覆盖内容 |
|----------|--------|----------|
| test_bindingengine | 17 | 绑定注册/更新/取消/信号/回退/5种属性 |
| test_statictagservice | 13 | tag CRUD/类型校验/重复检测/数据质量 |
| test_runtimedatabridge | 11 | tag 读写/快照/信号/quality 缓存同步 |
| test_datasourcenode | 11 | DataSourceNode 序列化/错误处理 |
| test_tagquality | 11 | 枚举映射/序列化/信号/状态转移 |
| test_actionexecutor | 6 | 写 tag/设置属性/切页/失败路径 |
| test_projectfilereader | 6 | 文档读写/格式兼容/错误处理 |

## GitHub Actions 额度不足时的验证优先级

当 Actions 不可用时，按以下顺序执行验证：

1. **P0 — 编译通过**：`cmake --build build --parallel` 零错误零警告
2. **P1 — CTest 全部通过**：`ctest --test-dir build --output-on-failure` 100% passed
3. **P2 — 变更范围审核**：人工确认 PR diff 未超出 Issue 范围
4. **P3 — 不做范围审核**：人工确认未违反 Issue 中 "不做范围"
5. **P4 — 文本编码/格式检查**：`python tools/ai-governance/check_text_encoding.py`
6. **P5 — 命名规范/样式检查**：人工 diff 确认命名符合项目规范

> 注意：优先级仅表示验证顺序，不表示某些验证可跳过。所有代码变更必须满足 P0+P1。

## 跨平台说明

- **Linux**：使用 `QT_QPA_PLATFORM=offscreen` 在无头环境运行测试
- **Windows**：无需特殊环境变量，直接运行
- **macOS**：参考 Linux 流程，Qt 安装路径可能不同

## 测试添加流程

1. 在 `tests/unit/` 下创建 `test_<name>.cpp`
2. 在 `tests/unit/CMakeLists.txt` 中添加 `huayan_add_unit_test(test_<name> test_<name>.cpp)`
3. 该宏自动处理链接、include 路径、CTest 注册和 `QT_QPA_PLATFORM=offscreen` 设置

详见 `tests/README.md`。

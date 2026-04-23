# PR-BS 结构迁移删除项审计

## 1. 审计目标

本轮审计只回答三个问题：

1. 上一轮删除的目录和文件为什么可以删除。
2. 删除后的正式替代路径是什么。
3. 本轮用什么验证覆盖删除带来的风险。

## 2. 删除项与替代路径

### 2.1 `src/`

- 删除原因：原顶层 `src/` 只剩旧 Designer 外壳入口，已经被正式路径替代。
- 正式替代：
  - C++ 入口：`designer/src/designer_entry.cpp`
  - QML root：`designer/qml/app/HyDesignerApp.qml`
  - 窗口实现：`designer/qml/app/HyDesignerWindow.qml`
- 风险：Designer 入口引用失效。
- 本轮覆盖：重新 configure/build/install，并做 Designer smoke。

### 2.2 `runtime/components/`

- 删除原因：该目录长期承担历史 Runtime 组件实现，已经不符合 V1 正式目录结构。
- 正式替代：
  - `runtime/qml/components/base/`
  - `runtime/qml/components/common/`
  - `runtime/qml/components/overview/`
  - `runtime/qml/components/process/`
  - `runtime/qml/components/video/`
  - `runtime/qml/components/phase2/`
- 风险：模板或元数据仍引用旧组件路径。
- 本轮覆盖：Runtime smoke、V1 正式样例加载、产品流水线与 ZIP 校验。

### 2.3 `runtime/qml/components/legacy/`

- 删除原因：该目录只为过渡兼容存在，不应继续作为正式主路径。
- 正式替代：活跃实现已回到正式 `runtime/qml/components/*` 分类目录；兼容名称通过正式目录下 `qmldir` 和元数据完成。
- 风险：旧 kind 或旧导入名失效。
- 本轮覆盖：回归样例与正式 V1 样例均由 Runtime 成功加载。

### 2.4 `shared/components/`

- 删除原因：共享组件路径已收口到 Shared/Core 与 Shared Theme，不再保留独立旧目录。
- 正式替代：
  - `shared/core/`
  - `shared/qml/theme/`
  - `shared/resources/`
- 风险：共享能力引用断裂。
- 本轮覆盖：完整构建、Designer/Runtime 双端 smoke。

### 2.5 `shared/designtokens/`

- 删除原因：旧设计令牌目录已被正式品牌化令牌替代。
- 正式替代：
  - `shared/qml/theme/HySharedDesignTokens.qml`
  - `runtime/qml/theme/HyDesignTokens.qml`
- 风险：设计令牌引用失效。
- 本轮覆盖：QML 编码检查、Designer/Runtime smoke、正式样例加载。

### 2.6 `tests/`

- 当前结论：删除保留，不恢复旧目录。
- 删除原因：
  - 旧 `tests/` 对应的是迁移前的目录和入口，不再覆盖当前正式结构。
  - 顶层 CMake 未再接入该目录，继续保留只会制造“有测试目录但不参与验证”的假象。
  - 当前 V1 的有效回归链已经迁移到 install 后 smoke、Runtime 样例加载、产品流水线、ZIP 校验、编码检查。
- 风险：缺少正式测试目录可能让后续自动化测试落点不清。
- 本轮处理：在本审计文档中明确，后续若重建测试，应基于正式路径重新建立，而不是恢复旧 `tests/` 壳目录。

## 3. 命名与入口核对

- Designer 正式 root：`qrc:/designer/qml/app/HyDesignerApp.qml`
- Runtime 正式 root：`qrc:/runtime/qml/app/HyRuntimeApp.qml`
- 关键窗口/场景：
  - `HyDesignerWindow`
  - `HyRuntimeWindow`
  - `HyRuntimeScene`
- 资源入口由 `resources.qrc` 统一维护，C++ 入口直接加载正式 root。

## 4. 本轮验证如何覆盖风险

### 4.1 构建层

- `cmake -S . -B build ...`
- `cmake --build build --parallel 4`
- `cmake --install build`

### 4.2 运行层

- Designer install 后 smoke
- Runtime install 后 smoke
- Runtime 加载 `examples/projects/v1/huayan-v1-baseline.huayan.json`

### 4.3 交付层

- `tools/product/Invoke-ProductPipeline.ps1`
- ZIP package 生成与解包校验
- `tools/validation/Invoke-EncodingCheck.ps1`

## 5. 审计结论

- 已删除目录均有明确正式替代路径。
- 本轮验证覆盖了入口、构建、运行、交付四层风险。
- `tests/` 删除保留，但未来测试能力必须按正式目录结构重建，而不是恢复旧目录壳。

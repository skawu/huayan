# Huayan 资产体系合并后验证说明

## 目标

本说明用于验证 #784 合并后的工业资产体系是否保持最小闭环：

`schemas/assets/* -> src/domain -> src/application -> src/runtime -> Designer / Runtime 入口 -> tests/assets`

## 架构边界

- 不在 `services/hy-*` 中承载资产业务逻辑。
- 不在 `src/domain` 或 `src/application` 中引入 Qt / QML 类型。
- 不为资产 smoke test 引入 MQTT、Modbus 或数据库依赖。
- QML 入口在资产定义中仅作为 URI 字符串存在，实际加载由 Designer / Runtime 侧承担。

## 最小验证命令

```bash
cmake -S . -B build-assets-check \
  -DHUAYAN_BUILD_CORE=OFF \
  -DHUAYAN_BUILD_PLATFORM_CORE=ON \
  -DHUAYAN_BUILD_TESTS=ON \
  -DHUAYAN_BUILD_GATEWAYS=OFF \
  -DHUAYAN_BUILD_REALTIME=OFF \
  -DHUAYAN_BUILD_SERVICE_SKELETONS=OFF \
  -DHUAYAN_BUILD_PROJECT_MGMT=OFF \
  -DHUAYAN_BUILD_MODBUS=OFF \
  -DHUAYAN_BUILD_MQTT=OFF

cmake --build build-assets-check --target test_asset_registry_smoke
ctest --test-dir build-assets-check -R test_asset_registry_smoke --output-on-failure
```

Windows PowerShell 可使用同样参数，把换行续写符替换为反引号。

## 必须覆盖的验证点

- `tests/assets` 已被根 `CMakeLists.txt` 在 `HUAYAN_BUILD_PLATFORM_CORE` 下接入。
- `test_asset_registry_smoke` 能编译并通过。
- `resources.qrc` 包含：
  - `designer/qml/app/DesignerAssetTemplateFactory.js`
  - `designer/qml/app/DesignerAssetProjectCreator.js`
  - `assets/resources/industrial-assets/catalog.json`
  - `assets/resources/industrial-assets/components/component.industrial-pump.json`
  - `assets/resources/industrial-assets/components/component.industrial-metric-card.json`
  - `assets/resources/industrial-assets/kits/kit.pump-station-monitoring.json`
  - `assets/resources/industrial-assets/templates/template.pump-station-overview.json`
- `NewProjectDialog.qml` 可解析 `DesignerAssetProjectCreator.js` 与 `DesignerAssetTemplateFactory.js`。
- `RuntimeAssetResolver` 的校验问题字段与 `AssetValidationIssue` 保持一致。

## 后续扩展原则

资产体系继续扩展时，应优先新增契约和 `src` 层模型，再接入 Designer / Runtime。不要先在 QML 中堆硬编码清单。

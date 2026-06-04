# D4 + #34 修复计划：水质处理 PID 场景绑定模型演示

## 目标
1. **D4 修复**：标签颜色依据阈值变色（COD>40 红色、NH₃N>6.4 红色 等）
2. **#34 修复**：使用 HyLabeledValue 的 bindingModels 替换 QML 面板，演示绑定机制

## 技术方案

### 1. MockTagService — 添加 computed `status` 字段（1 文件）
- **文件**: `runtime/mock/MockTagService.cpp`
- **改动**: 在 `getTagInfo()` 返回值中新增 `status` 字段（"normal"/"warning"/"alarm"）
- **计算规则**:
  - 水质标签 (effluent_cod/effluent_nh3n/effluent_tp): alarm 当值 > 最大值 * 80%
  - 设备状态标签 (pump_*_status 等): "运行"→normal, "备用"→warning, "停止"→alarm, "故障"→alarm
  - 其余标签: 一律 "normal"

### 2. water-plant-pid.hy — 添加 info panel widget 节点（1 文件）
- **文件**: `runtime/scenes/water-treatment/water-plant-pid.hy`
- **改动**: 新增 ~10 个 IndustrialLabeledValue widget 节点，每个含双 bindingModels
- **布局**: 右侧面板区域 (x: 1310-1550, y: 100-650)
  - 5 个水质监测标签: effluent_cod, effluent_nh3n, effluent_tp, wastewater_flow, treatment_temp
  - 5 个设备状态标签: pump_inlet_1_status → pump_ozone_status

### 3. WaterPIDScene.qml — 移除 QML 面板（1 文件）
- **文件**: `runtime/scenes/water-treatment/WaterPIDScene.qml`
- **移除**: 3 个 Rectangle 面板容器（水质监测、设备状态、报警摘要）及其 Column 子项
- **保留**: dataTimer 中设备符号更新逻辑
- **移除**: dataTimer 中面板值更新逻辑

### 4. 构建验证
- `cmake --build build` 通过
- `ctest` 保持 13/13 通过
- lsp_diagnostics 通过

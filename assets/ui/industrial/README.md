# Huayan Industrial UI Assets

目标版本：V1.1.0.0  
技术路线：Qt 6.8.3 / QML  

本目录用于存放 Huayan 正式工业 UI 视觉资产。

## 目录

```text
assets/ui/industrial/  场景级工业视觉资产
assets/ui/device/      工业设备资产
assets/ui/status/      状态图标与状态标识
assets/ui/hud/         Runtime HUD 叠加元素
assets/ui/icons/       平台功能图标
```

## 资产原则

1. 优先 SVG。
2. 深色工业风。
3. 低饱和度。
4. 数据优先。
5. 状态驱动。
6. 适配 Qt 6.8.3 / QML。
7. 静态外观与 QML 状态叠加层分离。

## 禁止

```text
宿主机环境截图
私人信息
桌面/UI污染
无关图片
临时测试截图
字体文件
设计源文件
```

## 状态 Token

| 状态 | Hex |
|---|---|
| normal / success | #22C55E |
| warning | #FFB020 |
| alarm / danger | #FF4D4F |
| offline | #6B7280 |
| maintenance | #8B5CF6 |
| primary / data flow | #1EA7FF |

## QML 接入建议

SVG 资产建议通过 `Image` 或包装组件 `IndustrialAssetItem` 引用，状态由 QML 叠加层表达，不建议为每个状态复制完整设备 SVG。

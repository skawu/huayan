# Huayan 原型复刻运行审核说明

## 目的

本说明用于运行查看 Designer / Runtime 原型复刻页面，便于负责人在业务接线前先审核视觉结构和产品方向。

## 审核入口

新增 QML 入口：

```text
apps/designer/qml/app/HyPrototypeReviewApp.qml
```

资源路径：

```text
qrc:/designer/qml/app/HyPrototypeReviewApp.qml
```

## 包含页面

该入口通过 Tab 方式展示四个静态高保真原型页面：

1. 设备模型编辑器
2. 点表导入与字段映射
3. 绑定与动作编辑器
4. Runtime 总览

## 建议运行方式

在本地 Qt 环境中，可使用项目现有构建方式运行，也可使用 qml/qmlscene 方式单独验证资源入口。

示例：

```bash
qml qrc:/designer/qml/app/HyPrototypeReviewApp.qml
```

或在构建后的应用中增加临时启动参数，由主程序加载该 QML 入口。

## 当前边界

- 这是审核入口，不是最终产品入口。
- 页面使用静态示例数据。
- 不接真实设备模型、点表、绑定动作、通信、报警、趋势和视频服务。
- 审核通过后，再将页面接入 Designer 工程模型树和 Runtime 实际入口。

## 审核重点

1. 是否符合确认原型的深色工业工具风格。
2. 是否明显区别于普通后台管理界面。
3. 是否体现模型驱动工业应用平台定位。
4. 设备模型、点表导入、绑定动作、Runtime 总览是否具备足够的信息密度。
5. 是否可以作为后续 1:1 复刻和业务接线的视觉基线。

## 后续接线建议

1. Designer 侧：将设备模型编辑器接入 `activeSidebarSection === "deviceModel"`。
2. Designer 侧：为点表导入和绑定动作编辑器增加工程树或顶部工具栏入口。
3. Runtime 侧：将 Runtime 总览原型转为可选模板或示例工程入口。
4. 完成真实数据接入后，保留该审核入口作为视觉回归测试入口。

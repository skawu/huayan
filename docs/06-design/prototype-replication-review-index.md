# Huayan 原型复刻审核索引

> 本文用于汇总 Designer / Runtime 原型复刻的阶段性交付，便于负责人按 PR 顺序审核。

## PR 顺序

1. #786：Designer 主框架复刻
2. #796：Designer 总览画布复刻
3. 本分支：剩余原型组件入库

## 本分支覆盖范围

本分支新增以下原型组件：

- `apps/designer/qml/components/DesignerDeviceModelPrototype.qml`
- `apps/designer/qml/components/DesignerPointImportPrototype.qml`
- `apps/designer/qml/components/DesignerBindingActionPrototype.qml`
- `apps/runtime/qml/app/HyRuntimeOverviewPrototype.qml`

并在 `resources.qrc` 中完成资源注册。

## 对应任务

- #789：设备模型编辑器复刻
- #790：点表导入与字段映射复刻
- #791：绑定与动作编辑器复刻
- #792：Runtime 总览界面复刻

## 审核重点

1. 原型组件的视觉结构是否与确认版原型方向一致。
2. 设备模型编辑器是否体现模型字段、命令、报警模板、趋势模板、通信映射和字段 Inspector。
3. 点表导入页面是否体现文件导入、字段识别、数据预览、字段映射、导入报告。
4. 绑定与动作编辑器是否体现对象层级、属性绑定、动作链编排、规则 Inspector、校验结果。
5. Runtime 总览是否体现顶部状态栏、左侧导航、中央 SCADA 画面、右侧设备详情/趋势/报警/视频、底部操作日志。

## 当前限制

- 本分支为静态高保真原型组件入库，不接真实通信、设备模型和运行数据。
- 本分支未完成所有入口菜单接线，后续可按产品验收结果决定接入左侧工程模型树、顶部菜单或示例工程入口。
- 当前环境通过 GitHub contents API 提交，未执行本地 Qt 构建。

## 后续建议

审核通过后，再拆分下一轮任务：

1. 将新增原型组件接入 Designer 工程模型树节点。
2. 将 Runtime 原型组件接入 Runtime 示例工程入口。
3. 将静态数据逐步替换为 ProjectDocument / DeviceModel / Runtime tag 数据。
4. 对照确认原型图片进行截图级差异验收。

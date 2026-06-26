# 原型复刻 PR 对照表

## 分阶段 PR

| PR | 作用 |
|---|---|
| #786 | Designer 主框架复刻 |
| #796 | Designer 总览画布复刻 |
| #797 | 设备模型、点表导入、绑定动作、Runtime 原型组件入库 |
| #799 | 原型复刻审核运行入口 |

## 整合审核 PR

建议使用最终分支 `feature/prototype-entry-793` 面向 `main` 创建整合 Draft PR，用于完整 CI 和整体验收。

## 审核路径

1. 先审分阶段 PR，确认每一步边界清楚。
2. 再审整合 Draft PR，确认完整构建和资源登记。
3. 最后运行 `HyPrototypeReviewApp.qml` 做视觉审核。

## 运行入口

```text
qrc:/designer/qml/app/HyPrototypeReviewApp.qml
```

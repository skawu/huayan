# Huayan 视觉基准图

本目录保存 Huayan Designer 与 Huayan Runtime 的视觉基准图，Designer 和 Runtime 分开维护。

## 目录结构

```
visual-baseline/
├── README.md
├── designer/
│   └── README.md
└── runtime/
    └── README.md
```

## 使用规则

- 视觉基准图仅用于人工对照审核，不允许作为整页背景贴图。
- 产品界面必须由 QML 组件构建，不得直接贴基准图。
- 后续每新增一个界面原型，应放入对应模块目录。
- 视觉修复 Issue 和 PR 必须引用对应基准图路径。

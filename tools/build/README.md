# Huayan 构建编排器

本目录承载 Huayan 唯一构建编排器的源码、配置、Schema 和自身测试。

公开入口固定为仓库根目录 `build.cmd`。本目录中的 Python 文件、配置文件和内部模块不是面向开发者或 Agent 的并列入口。

## 目录职责

```text
tools/build/
├── huayan_build.py
├── huayan_build/
├── config/
│   ├── build-system.json
│   ├── scopes/
│   └── pipelines/
├── schemas/
└── tests/
```

- `config/build-system.json`：版本约束、Kit 选择顺序、Recipe 组合和生成目录。
- `config/scopes/`：产品构建范围，不表达工具链或 Debug/Release。
- `config/pipelines/`：阶段顺序和质量门禁，不选择编译器。
- `schemas/`：上述配置的结构契约。
- `tests/`：构建编排器自身的单元测试和固定夹具。

## 本阶段状态

Issue #948 只冻结设计基线、配置结构与验收契约。`build.cmd`、Python 编排器实现和环境探针由后续 Atomic Task #949 完成。

正式规则见：

- `docs/zh-CN/05-软件设计/构建系统设计.md`
- `docs/zh-CN/07-开发指南/统一构建使用指南.md`
- `docs/zh-CN/11-版本发布/发布构建与制品验证规范.md`


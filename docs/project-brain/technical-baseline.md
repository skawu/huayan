# Huayan 技术基线

> 版本：V1.0
> 最后更新：2026-05-06

---

## 技术栈

| 层 | 技术 | 版本 |
|----|------|------|
| UI 框架 | Qt | 6.8.3 |
| UI 语言 | QML | Qt 6.8.3 |
| 编译器 | MinGW | 13.1.0 |
| 构建系统 | CMake + Ninja | CMake 3.25+ / Ninja 1.11+ |
| 后端语言 | C++ | C++17 |
| 脚本语言 | Python | 3.13+ |
| CI/CD | GitHub Actions | Ubuntu + Windows |

## 项目结构

```
huayan/
├── designer/          # SCADA Designer（设计器）
│   ├── qml/           # Designer QML 组件
│   └── src/           # Designer C++ 源码
├── runtime/           # SCADA Runtime（运行时）
│   ├── qml/           # Runtime QML 组件
│   └── src/           # Runtime C++ 源码
├── shared/            # 共享库
│   ├── core/          # 核心服务接口与实现
│   ├── qml/           # 共享 QML 组件
│   └── resources/     # 共享资源
├── schemas/           # JSON Schema 定义
├── examples/          # 示例项目
├── tests/             # 测试
│   ├── smoke/         # 冒烟测试
│   └── unit/          # 单元测试
├── tools/             # 工具脚本
│   ├── product/       # 产品流水线
│   └── validation/    # 验证工具
└── docs/              # 文档
    ├── architecture/  # 架构文档
    ├── developer/     # 开发者文档
    ├── design/        # 设计文档
    ├── user/          # 用户文档
    └── release/       # 发布文档
```

## 核心架构

```
┌─────────────────────────────────────────────┐
│              UI Layer (QML)                  │
│  Designer / Runtime / Shared Components     │
├─────────────────────────────────────────────┤
│           Service Layer (C++)                │
│  BindingEngine / ActionExecutor / Protocol   │
├─────────────────────────────────────────────┤
│            Data Layer                        │
│  DataBridge / History / Alarm / Tag          │
└─────────────────────────────────────────────┘
```

## 关键接口

- `IBindingEngine` - 数据绑定引擎接口
- `IActionExecutor` - 动作执行器接口
- `IProtocolAdapter` - 协议适配器接口
- `IAlarmService` - 报警服务接口
- `IHistoryService` - 历史数据服务接口

## 构建约束

- 唯一构建入口：`tools/product/Invoke-V1Build.ps1`
- 固定构建链：Qt 6.8.3 + MinGW 13.1.0 + Ninja + CMake
- 构建目录：顶层 `build/`
- 禁止：`cmake ..` / `make` / `nmake` / Visual Studio 生成器

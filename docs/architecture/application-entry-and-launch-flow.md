# 应用入口与启动链路

## 文档目的

本文档用于统一说明本项目当前的正式产品入口、开发验证入口，以及后续 QML 根目录迁移方向。

## 正式产品入口

### Designer

- C++ 入口：
  - [designer/src/designer_entry.cpp](/f:/workspace/scada/huayan/designer/src/designer_entry.cpp)
- 当前正式 QML 入口：
  - [src/DesignerShell.qml](/f:/workspace/scada/huayan/src/DesignerShell.qml)
- 当前正式启动链：
  - `designer/src/designer_entry.cpp -> qrc:/src/DesignerShell.qml`

### Runtime

- C++ 入口：
  - [runtime/src/main.cpp](/f:/workspace/scada/huayan/runtime/src/main.cpp)
- 当前正式 QML 入口：
  - [runtime/RuntimeShell.qml](/f:/workspace/scada/huayan/runtime/RuntimeShell.qml)
- 当前正式启动链：
  - `runtime/src/main.cpp -> qrc:/runtime/RuntimeShell.qml`

## 开发验证入口

以下路径只用于开发期 smoke-test，不属于正式产品启动链：

- `qml.exe src/DesignerShell.qml`
- `qml.exe runtime/RuntimeShell.qml`

这些路径的用途仅限于：

- 短时界面冒烟验证
- 本地 QML 改动后的快速回归
- PR 验证截图

## 正式入口与验证入口的边界

### 正式产品路径

- 会经过 C++ 应用初始化
- 会使用产品侧的上下文对象注册
- 会依赖 `qrc:/...` 打包入口
- 应作为功能正确性的主判断依据

### `qml.exe` 验证路径

- 只做 2 到 3 秒的短时 smoke-test
- 不等价于正式产品启动
- 不应用来代替正式入口设计
- 不应长时间挂起运行

## 当前统一口径

- 正式产品入口：
  - `designer/src/designer_entry.cpp -> qrc:/src/DesignerShell.qml`
  - `runtime/src/main.cpp -> qrc:/runtime/RuntimeShell.qml`
- `qml.exe` 直跑只用于 smoke-test
- `src/` 当前仍是临时性的 Designer 活跃 QML 根
- `designer/qml/` 是后续正式归属迁移方向

## 当前已落地迁移

- [designer/qml/components/DesignerInfoCard.qml](/f:/workspace/scada/huayan/designer/qml/components/DesignerInfoCard.qml)
- [designer/qml/components/DesignerPresetStatusCards.qml](/f:/workspace/scada/huayan/designer/qml/components/DesignerPresetStatusCards.qml)
- [runtime/components/RuntimeValidationStage.qml](/f:/workspace/scada/huayan/runtime/components/RuntimeValidationStage.qml)

这些文件说明项目已经开始把活跃小块从大 Shell / Scene 中逐步迁出。

## 后续迁移方向

- 继续把 Designer 自有小块迁到 `designer/qml/`
- 继续把 Runtime 场景辅助块从 `RuntimeProjectScene.qml` 迁到 `runtime/components/`
- 在保持当前正式入口稳定的前提下，再评估 `src/` 向 `designer/qml/` 的正式根迁移
# Source tree

src 只承载可复用的 Huayan 标准 C++ 平台能力，不拥有独立产品进程身份。目标边界以 [ADR-HY-006](../docs/zh-CN/04-系统架构/ADR/ADR-HY-006-源码目录与进程边界.md) 为准。

## 目标依赖层

- foundation：最低层通用基础。
- domain：领域模型与不变量，只依赖 foundation。
- application：用例、端口、命令、查询与流程协调。
- runtime：运行实例、调度、执行上下文和状态。
- gateways、protocols、storage：接入、协议和存储抽象。
- infrastructure、adapters：外部实现与边界转换。

依赖只允许由外向内。services 可以依赖 src，src 不得依赖 services；apps 通过应用端口或公开契约使用核心能力。

## Qt 边界

Qt 代码只允许位于 apps 或名称与职责明确的 Qt Adapter。src/application、src/domain、后台服务和其他内层不得链接 Qt、包含 Qt 头文件或暴露 Qt 类型。技术基线见 [ADR-HY-005](../docs/zh-CN/04-系统架构/ADR/ADR-HY-005-C++20与Qt技术基线.md)。

## 迁移目录

- src/common：transition，拆分为标准 C++ 基础能力和 Qt Adapter。
- src/contracts：transition，按所有权迁移到领域、应用或 schemas。
- src/iec61499：transition-specialized，保留专项语义并移除内层 Qt 耦合。
- src/platform、src/model 等目录逐项确认稳定层或目标迁移层。

迁移目录不是新代码的架构模板。移动实现前必须先建立稳定端口和回归测试。

# Source tree

src 只承载可复用的 Huayan 标准 C++ 平台能力，不拥有独立产品进程身份。目标边界以 [ADR-HY-006](../docs/zh-CN/04-系统架构/ADR/ADR-HY-006-源码目录与进程边界.md) 为准，机器治理表位于 `tools/architecture/boundaries.json`。

## 目标依赖层

- foundation：最低层通用基础。
- domain：领域模型与不变量，只依赖 foundation。
- application：用例、端口、命令、查询与流程协调。
- runtime：运行实例、调度、执行上下文和状态。
- gateways、protocols、storage：接入、协议和存储抽象。
- infrastructure、adapters：外部实现与边界转换。

依赖只允许由外向内。services 可以依赖 src，src 不得依赖 services；apps 通过应用端口或公开契约使用核心能力。

## Qt 边界

Qt 代码只允许位于 apps 或名称与职责明确的 Qt Adapter。src/application、src/domain、后台服务和其他内层不得链接 Qt、包含 Qt 头文件或暴露 Qt 类型。Qt Adapter 只做类型转换、宿主生命周期和 UI 接线，不拥有领域规则。技术基线见 [ADR-HY-005](../docs/zh-CN/04-系统架构/ADR/ADR-HY-005-C++20与Qt技术基线.md)。

## 过渡目录

以下目录只可维护现有迁移链，不得作为新代码模板。详细 Owner、允许/禁止依赖和退出条件以 ADR-HY-006 与机器治理表为准。

| 目录 | 当前形态 | 目标归属 | 迁移 Issue |
|---|---|---|---|
| src/common | HuayanShared；项目模型、后台能力与 Qt 元数据混合 | domain/application/runtime/infrastructure/显式 Qt Adapter/apps | #973、#1020～#1025、#975 |
| src/contracts | Binding、Action、Auth C++ 接口兜底层 | application 或显式 Qt Adapter；空占位删除 | #1021、#975、#1036 |
| src/iec61499 | huayan_iec61499_model | IEC 61499 的 domain/application/runtime/Qt Adapter 子层 | #976～#978 |
| src/storage/rustfs | Qt 化存储接口 | storage 与 infrastructure/storage | #959 |
| src/platform/common | hy_common；HyValue | foundation | #1033 |
| src/model/project-model | hy_project_model；HyProjectDocument/RuntimeSnapshot | domain/engineering、application/engineering、runtime | #973 |
| src/messaging | hy_messaging；EmbeddedBus | application/runtime 消息端口与 infrastructure 进程内实现 | #1034 |
| src/tags | hy_tags | domain/application/runtime 的 Tag 子层 | #1020 |
| src/binding | hy_binding | domain/application/runtime 的 Binding 子层 | #1021 |
| src/uibridge | HuayanUiBridge | src/adapters/qt 与 apps | #975 |

`src/SceneGraph` 不存在于当前受控源码树，也未参与 CMake；不得将历史计划中的名称当作现存目录或目标层。若未来确需新增，必须先通过 ADR 与 Atomic Task。

## 迁移规则

- 每个过渡目录必须在 `source_directory_governance` 中登记唯一 Owner、目标层、当前 target、依赖约束、迁移 Issue 和退出条件。
- `src/` 下新增 common、shared、contracts 类目录会被 CI 阻断，除非先完成治理登记。
- 跨进程和持久化契约只在 schemas 中维护机器事实；C++ 端口回归所属 application/domain。
- 目录移动必须同时迁移全部调用方、删除旧实现并提供测试证据；不允许目录改名、转发头或 target alias 冒充迁移完成。
- 迁移 PR 合并时必须同步删除已完成的治理项和 legacy exception，避免永久豁免。

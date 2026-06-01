# Standard C++ Backend Architecture Governance

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Issue: #638

本文定义 Huayan 标准 C++ 后台业务 / 领域运行时的分层、边界和执行判断规则。

本文不调整现有目录结构，不迁移代码，不新增业务模块；它只规定后续后台业务应如何沉淀，避免业务逻辑散落到 QML、Runtime Shell、临时脚本或 UI 胶水代码中。

---

## 1. 核心结论

Huayan 后续会有大量后台业务，并且这些后台业务应优先使用标准 C++ 开发。

标准 C++ 后台业务 / 领域运行时是一等主线，不是 Qt/QML 的附属胶水层。

```text
Huayan 主线 = Qt/QML 工程界面与运行壳 + 标准 C++ 后台业务 / 领域运行时 + CMake 工程体系
```

其中：

1. Qt/QML 负责交互、呈现、工程界面、工业可视化和 Runtime / Designer 外壳。
2. 标准 C++ 负责后台业务、领域模型、运行时核心、数据链路、协议适配、调度、工业逻辑和可测试服务。
3. CMake 负责工程组织、模块边界、构建规则和验证入口。

---

## 2. 推荐分层

标准 C++ 后台业务建议按以下分层理解。当前不要求立即改目录，但后续新模块和重构应朝这个方向收敛。

```text
QML / Designer / Runtime Shell
  ↓ only calls ViewModel / Facade / Application Service
Application / Use Case Layer
  ↓ orchestrates domain services and runtime services
Domain Layer
  ↓ owns business concepts, rules, invariants
Runtime Service Layer
  ↓ coordinates project runtime, scheduling, data flow
Data / Protocol Adapter Layer
  ↓ adapts external protocol, storage, tag, data source
Infrastructure Layer
  ↓ file, time, thread, logging, persistence, platform boundary
```

### 2.1 UI / Shell Layer

职责：

- QML 页面、控件、布局、交互状态。
- Designer / Runtime Shell 的外壳编排。
- 将用户操作转为命令、事件或调用 ViewModel / Facade。
- 呈现后台业务结果和运行状态。

禁止：

- 直接承载核心业务规则。
- 直接连接协议或数据源。
- 直接修改 ProjectDocument 深层结构。
- 在 QML 中堆叠复杂调度、策略、工业逻辑。

### 2.2 Application / Use Case Layer

职责：

- 承接 UI / Runtime Shell 的用例请求。
- 编排领域对象、Runtime 服务、数据源和协议适配器。
- 控制事务边界、执行顺序、错误处理和结果返回。
- 提供适合 QML / Runtime 调用的稳定接口。

要求：

- 接口应清晰、可测试、可 mock。
- 不应依赖具体 QML 组件。
- 不应把领域规则写成 UI 状态分支。

### 2.3 Domain Layer

职责：

- 领域模型。
- 业务规则。
- 工程对象约束。
- 运行规则、状态机、计算逻辑、校验逻辑。

要求：

- 尽量使用标准 C++ 类型和清晰接口。
- 可在无 QML 环境下测试。
- 只依赖抽象，不直接依赖 UI。

### 2.4 Runtime Service Layer

职责：

- Runtime 生命周期。
- ProjectDocument 到运行模型的装配。
- 数据链路、调度、绑定、动作、告警、脚本或规则执行的协调。
- Runtime First 价值承载。

要求：

- 不能被 Designer UI 逻辑反向污染。
- 不能让 QML 直接拥有运行时核心状态。
- 应保留可观测性、日志、错误传播和验证入口。

### 2.5 Data / Protocol Adapter Layer

职责：

- ProtocolAdapter。
- DataSourceNode。
- Tag / point / device 数据接入。
- 外部协议、存储、时序、消息、文件格式适配。

要求：

- QML 禁止直连协议。
- 协议接入必须进入 Runtime 数据链路。
- 外部数据需要经过边界对象进入领域或运行时服务。

### 2.6 Infrastructure Layer

职责：

- 文件系统。
- 时间、线程、任务队列。
- 日志。
- 本地配置。
- 持久化。
- 平台适配。

要求：

- 不承载业务规则。
- 通过接口被上层调用。
- 避免把平台细节泄漏到领域层。

---

## 3. 依赖方向

推荐依赖方向：

```text
UI / Shell -> Application -> Domain
Application -> Runtime Service
Runtime Service -> Data / Protocol Adapter
Adapters -> Infrastructure
```

禁止方向：

1. Domain 反向依赖 QML。
2. Domain 反向依赖 Designer 页面。
3. ProtocolAdapter 反向依赖 QML 组件。
4. Infrastructure 反向拥有业务规则。
5. Runtime 核心状态被 QML 直接写入。

允许通过抽象接口、事件、命令、DTO、ViewModel、Facade 进行边界连接。

---

## 4. 判断业务逻辑应放在哪里

### 4.1 应进入标准 C++ 后台层

满足任一条件，应优先进入标准 C++ 后台业务 / 领域运行时：

1. 规则会被多个页面、多个 Runtime 场景或多个工程复用。
2. 逻辑涉及 ProjectDocument、运行模型、绑定、动作、告警、协议、数据源或调度。
3. 逻辑需要单元测试、回归测试或长期演进。
4. 逻辑包含状态机、策略、计算、校验、权限、错误处理或恢复策略。
5. 逻辑影响 Runtime First 的产品价值。
6. 逻辑未来可能被命令行、服务、自动化、测试或其他 UI 复用。

### 4.2 可以留在 QML / UI 层

满足以下条件，才适合留在 QML / UI 层：

1. 只影响视觉呈现。
2. 只处理轻量交互状态。
3. 不涉及协议、数据源、ProjectDocument 深层写入或 Runtime 核心状态。
4. 不需要跨页面复用。
5. 不影响业务规则和运行逻辑。

### 4.3 必须拆分

如果一个 QML 逻辑同时包含界面交互和业务规则，应拆分：

```text
QML interaction
  -> ViewModel / Facade
  -> Application Service
  -> Domain / Runtime Service
```

---

## 5. 接口与测试要求

标准 C++ 后台业务模块应尽量满足：

1. 有清晰头文件边界。
2. 有明确输入输出类型。
3. 能在无 QML 环境下测试。
4. 能通过单元测试或小型 smoke 验证关键规则。
5. 有错误返回、日志或可观测性设计。
6. 不通过删除日志、断言、错误处理来掩盖失败。
7. 新增对外接口时应说明调用方、生命周期和线程边界。

---

## 6. 与 ProjectDocument 的关系

ProjectDocument 是工程事实源。

后台业务模块可以：

- 读取 ProjectDocument 映射出的稳定模型。
- 通过受控服务修改工程模型。
- 生成可验证的变更结果。

后台业务模块不得：

- 让 QML 绕过服务直接深层修改 ProjectDocument。
- 在 UI 层拼接工程事实。
- 将临时 UI 状态误写为工程事实。

---

## 7. 与 Runtime First 的关系

Runtime First 意味着 Runtime 承载最终产品价值。

标准 C++ 后台业务应服务 Runtime First：

1. Runtime 运行模型优先稳定。
2. Designer 负责编辑工程模型，但不应成为业务规则唯一落点。
3. Runtime 服务应能独立于 Designer 页面被验证。
4. 运行时错误、降级、恢复和日志要进入 C++ 服务边界。

---

## 8. 工具适配要求

后续 AI / Agent / CodeGraph / OpenCode / Oh-My-OpenAgent 相关任务必须遵守：

1. 发现业务逻辑堆叠在 QML 时，应提出拆分建议。
2. 发现协议或数据源直连 QML 时，应标记为架构风险。
3. 发现标准 C++ 后台业务缺少测试入口时，应补充验证计划。
4. 使用 CodeGraph 评估时，只能作为影响分析候选工具，不得替代源码阅读、构建、测试和 PR Review。
5. 工具输出必须回写 Issue / PR 或通过 PR 进入 canonical / canonical-draft 文档。

---

## 9. 后续演进建议

后续可按单独 Issue 逐步细化：

1. 标准 C++ 目录结构建议。
2. Runtime Service 接口规范。
3. ViewModel / Facade 到 QML 的暴露规范。
4. ProtocolAdapter / DataSourceNode 边界规范。
5. 后台业务单元测试模板。
6. CodeGraph 本地只读试点。

这些都是后续任务，不在本文自动生效为代码变更。

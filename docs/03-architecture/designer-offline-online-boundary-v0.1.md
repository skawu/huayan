# Designer Offline / Online 配置边界（V0.1）

> 状态：V0.1 架构基线补充  
> 关联：#416、#410  
> 范围：Designer Offline / Online 配置边界最小入口  
> 非范围：K3S、真实分离部署、完整 MQTT Broker 集成、直接设备控制、开发规范语义变更

## 1. 定位

Designer 是 Huayan 的工业应用工程 IDE，用于工程模型编辑、验证、交付准备和受控在线调试。Designer 不是 Runtime 前端，也不是现场设备控制端。

V0.1 以 #410 架构基线为前提，只建立 single-process embedded backend 下的最小闭环边界。Online Designer 可以描述在线配置入口和状态，但不实现真实在线部署、不接入完整 MQTT Broker，也不绕过 Runtime Backend 直接修改现场设备。

## 2. 模式边界

| 模式 | 主要职责 | 数据边界 | V0.1 入口形态 |
| --- | --- | --- | --- |
| Offline Designer | 离线创建工程、编辑页面、配置 tag、协议描述、DeploymentProfile、执行模型校验、生成交付包 | 本地 ProjectDocument、schema、mock/static 数据、离线校验结果 | 文档入口与后续 UI 状态入口定义 |
| Online Designer | 连接 Runtime Backend 或 Deployment API，查看状态、诊断、运行值，提交受控配置请求 | Backend API、Deployment API、受控通道、审计日志 | 仅声明受控入口和状态，不做真实部署 |

## 3. Offline Designer

Offline Designer 负责不依赖现场连接的工程设计能力：

- 创建和维护 ProjectDocument。
- 编辑页面、组件、bindingModels、actionModels、tag 和协议描述。
- 编辑 DeploymentProfile 的交付描述，例如 single-process embedded backend 目标、服务名称和资源路径。
- 执行 schema、引用关系、页面绑定、动作链和部署描述的本地校验。
- 使用 mock/static 数据做离线预览和最小验证。
- 生成可交付的工程包、校验报告和部署说明。

Offline Designer 不读取现场设备实时状态，不直接访问协议驱动，也不向 Runtime 执行控制命令。

## 4. Online Designer

Online Designer 只负责通过受控后端链路进行在线调试和配置请求：

- 连接 Runtime Backend 获取服务状态、版本、配置摘要和诊断信息。
- 通过 Backend API 查看 live tag value、quality、stale/offline 状态和运行诊断。
- 通过 Deployment API 或受控配置通道提交配置变更请求。
- 在后端校验、审计和回滚边界内触发配置 reload 或部署动作。
- 展示配置请求结果、失败原因和后端诊断。

Online Designer 不直接持有现场设备连接，不绕过 Runtime Backend 修改 tag 值，不直接操作 Modbus、MQTT、串口或其他现场协议链路。

## 5. 受控通道

| 场景 | 允许通道 | 禁止路径 |
| --- | --- | --- |
| 查看运行状态 | Runtime Backend status API | Designer 直连进程内部对象 |
| 查看 tag 实时值 | Backend live-data API 或受控本地通道 | QML 或 Designer 代码直连协议适配器 |
| 提交配置变更 | Deployment API / Backend config API | 直接写现场设备、直接改 Runtime 内存状态 |
| 触发 reload | Backend 审计后的 reload 请求 | Designer 本地脚本绕过 Backend 执行 |
| 查看诊断 | Backend diagnostics API | 直接读取未受控内部日志或设备通道 |

V0.1 的受控通道可以是 embedded backend 内的本地 API 或 mock/status 入口，但语义上必须归属 Backend / Deployment API，不允许把 Designer 变成设备控制面。

## 6. V0.1 最小入口

V0.1 只要求建立清晰边界和最小入口声明：

- 默认模式是 Offline Designer。
- Online Designer 入口是受控在线调试状态，不代表真实在线部署已完成。
- Online 状态至少能区分 disconnected、connected、diagnostics-only、config-requested、config-rejected。
- 配置变更必须进入 Backend / Deployment API 队列，由后端完成校验、审计和应用。
- PR 和后续实现必须声明未实现 K3S、真实分离部署、完整 MQTT Broker 集成和直接设备控制。

## 7. 验收检查

#416 相关变更需要满足：

- 明确区分 Offline Designer 与 Online Designer。
- Offline Designer 只承担离线工程模型、页面、协议描述和 DeploymentProfile 设计/验证。
- Online Designer 只通过 Backend / Deployment API / 受控通道获取状态、诊断和提交配置请求。
- 不新增 Designer 直连现场设备、协议适配器或 Runtime 控制闭环。
- 不声称 V0.1 已完成 K3S、真实分离部署或完整 MQTT Broker 集成。
- 不修改 `AGENTS.md`、`docs/05-ai-project-os/` 或 worker 协作规则语义。

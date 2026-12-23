# Changelog

> **版本状态提示 / Release status:** 本文件保留历史研发、构建标识及治理变更记录；条目标题不表示该版本已创建正式 GitHub Release 或已提供可安装制品。
> Historical development and build identifiers below are not a list of published product releases. Consult [GitHub Releases](https://github.com/skawu/huayan/releases), the [tags](https://github.com/skawu/huayan/tags), and the [release status and delivery criteria](docs/zh-CN/11-版本发布/README.md). Existing historical records are retained unchanged.

## v0.8.2.1 (2026-06-09) — AI 制度基础架构整合

### AI Project OS 制度完善
- AI OS 闭包策略修复：清理政策、归档政策、CN 文档入口对齐
- AI OS 目录索引重构：统一中英文目录索引、根入口读取路径对齐
- AI Project OS 重构图：PO Agent Profile / Base Worker Profile / Context Pack / Handoff Index 全部对齐 Governance Core Chain
- AI OS 根入口对齐：AGENTS 读取路径统一链式追溯（AGENTS → .agents → docs → Core → Profile → Policy）

### 工具适配器体系
- 工具适配器注册表建立：适配器策略 + 注册表元数据规范
- 工具适配器执行手册：适配器发现、激活、操作流程标准化
- CodeGraph 默认本地适配器注册：本地 CodeGraph 作为默认适配器
- 工具适配器策略完善：候选适配器准入策略、操作流程规范

### 本地 AI 工具部署
- 本地 AI 工具自初始化引导文档
- 本地 AI 工具环境检查脚本 + 自检命令
- 中英文 README 本地 AI 工具入口同步

### 技术文档
- 标准 C++ 后台架构治理文档索引化
- C++ 后台作为 Huayan 主线的定位文档化
- 行业方案 GBK 编码修复（coal-mining, food-beverage）

### 其他
- OMO 计划墓碑机制：损坏/非正典计划标记为非 canonical 来源
- 合并 14 个 docs/tools/fix 分支到 main（PO Proxy 授权执行）
- 清理 14 个本地 gone 分支、归档 4 个已完成计划文件

---

## v0.8.2.0 (2026-06-07) — 发布准备

### 依赖审核
- THIRD-PARTY-NOTICES.md 更新：新增 spdlog（MIT）、open62541（MPL-2.0）、Paho MQTT C/C++（EPL-2.0）、cpp-httplib（MIT）、Python 依赖表、Go 依赖表、Playwright（Apache-2.0）
- libmodbus 版本确认为 v3.1.10 / LGPL-2.1-or-later
- 许可证合规性检查：无 GPL-only 或 Commercial-only 依赖

### 向后兼容性验证
- V0.1 单进程模式 `.hy` 文件可被 V0.2+ 引擎读取
- V0.1 构建路径不变（`cmake -B build`）
- 现有 QML 原型兼容

---

## v0.8.1.0 (2026-06-07) — 全面测试与文档

### 测试完善
- 各服务单元测试和集成测试补充

### 文档完善
- AI Project OS 制度主流文档化
- 本地 AI 工具部署与 Agent 自初始化入口
- 中英文文档同步翻译（17 个 EN 翻译文件）

---

## v0.8.0.0 (2026-06-07) — 可观测性

### 结构化日志
- spdlog 集成：运行时、网关、各微服务统一日志

### 健康端点
- 各微服务暴露 /health 端点
- 健康检查 + 就绪检查配置

### 基本告警
- 基于日志级别的告警规则
- 告警通知到 MQTT Topic

---

## v0.7.2.0 (2026-06-07) — 外部系统集成

### MES 集成
- services/integration/mes/ — MES 对接服务
- 数据集写入与同步
- Docker Compose 集成

---

## v0.7.1.0 (2026-06-07) — 模型市场

### 发布/下载
- services/marketplace/ — 模型市场服务
- 模型元数据管理
- 模型文件上传/下载 API
- 基于文件系统的存储后端

---

## v0.7.0.0 (2026-06-07) — AI 服务

### Python AI 服务
- Python FastAPI 服务框架搭建
- AI 服务基础 API 端点
- Docker Compose 编排集成

---

## v0.6.1.0 (2026-06-07) — 审计日志

### 审计日志
- 审计日志收集与查询
- 用户操作跟踪

---

## v0.6.0.0 (2026-06-07) — 用户服务

### Go 用户服务
- Go/Gin 用户服务框架搭建
- 用户 CRUD API
- RBAC 基础权限模型
- JWT 认证

---

## v0.5.3.0 (2026-06-07) — 历史数据与诊断

### 历史数据
- Python/TDengine 数据服务
- 历史数据查询 API

### 诊断
- 诊断面板
- 报警历史记录

---

## v0.5.2.0 (2026-06-07) — 设备控制

### 设备控制
- 控制指令发送
- 设备状态反馈
- 报警管理

---

## v0.5.1.0 (2026-06-07) — 工业显示

### 工业显示
- 运行时仪表板显示
- 实时数据可视化
- 趋势图组件

---

## v0.5.0.0 (2026-06-07) — 工业部署

### Docker Compose 编排
- docker-compose.yml 包含所有微服务
- Mosquitto MQTT Broker
- PostgreSQL 数据库
- TDengine 时序数据库

---

## v0.4.3.0 (2026-06-07) — Designer 在线模式

### Designer 在线模式
- Designer 连接到微服务后端
- 实时 Tag 数据订阅
- 在线设备状态更新

---

## v0.4.2.0 (2026-06-07) — 工程管理服务

### Go 工程管理服务
- Go/Chi 服务框架
- 工程 CRUD API
- PostgreSQL 持久化
- Docker Compose 集成

---

## v0.4.1.0 (2026-06-07) — MQTT 总线与协议网关

### MQTT 通信总线
- Sparkplug B 协议契约（NBIRTH/NDATA/DBIRTH/DDATA/DEATH）
- MQTT 5.0 Request/Response 支持

### Modbus TCP 网关（C, libmodbus）
- 设备扫描与数据采集
- 读写 holding/input registers
- Sparkplug B 发布

### OPC UA 网关（C, open62541）
- 命名空间浏览
- 监控项订阅
- Sparkplug B 发布

---

## v0.4.0.0 (2026-06-07) — 实时数据服务

### C++20 实时数据服务
- TagManager：Tag 注册/注销/查询（10,000 Tag < 10ms）
- DataCache：环形缓冲区（10,000 Tag/s 写入）
- Forwarder：MQTT 转发引擎
- 单线程事件循环架构
- 独立 CMake target `huayan_realtime_service`

---

## v0.3.2.0 (2026-06-07) — 工程管理

### 工程管理
- 新建/打开/保存/导出工程
- 版本元数据
- 支持 .hy 格式

### 多页面管理
- 页面创建/删除/重命名
- 标签页导航
- 页面配置

---

## v0.3.1.0 (2026-06-07) — 画布与组件库

### 专业画布
- FB 拖拽放置
- EventConnection/DataConnection 连接线绘制
- 撤销/重做（10 步）
- 对齐网格

### 组件库面板
- BasicFB/CompositeFB/SIFB 分组
- 搜索过滤
- 属性编辑
- 组件预览

---

## v0.3.0.0 (2026-06-12) — Designer 模型接线

### Designer 设备模型编辑接线
- DeviceModelEditorController：树选择事件路由（itemType 2→FBNetwork, 3→FB 类型信息）
- `selectedFBTypeInfo`/`selectedFBNetworkData` Q_PROPERTY + update 方法
- HyDesignerWindow 侧边栏：新增 deviceModel（"设备模型"）、fbEditor（"FB 编辑器"）Section
- HyFBPropertyPanel TabBar：事件入/事件出/数据入/数据出四 Tab + StackLayout 绑定
- HyWorkspacePane：树选择事件 → HyFBPropertyPanel + HyFBCanvasItem 联动
- HyFBCanvasItem.loadFromData() QML 函数：动态加载 FB 网络视图
- 新增设备按钮（硬编码 "NewDevice" 占位）

---

## v0.2.2.0 (2026-06-07) — 模型验证器

### FB 网络验证器
- 连接类型匹配检查
- 输入未连接警告
- 输出悬空检查
- 循环依赖检测
- CompositeFB 端口暴露检查
- SIFB 配置检查
- CLI 工具 `huayan_model_validator`

---

## v0.2.1.0 (2026-06-07) — 基础块库

### AI/AO/DI/DO/PID 功能块
- AIBlock：模拟量输入（range/scaling/filter）
- AOBlock：模拟量输出（range/output_type）
- DIBlock：数字量输入（debounce/invert）
- DOBlock：数字量输出（invert/initial_state）
- PIDBlock：PID 控制器（Kp/Ki/Kd/setpoint/limits）
- 每个 FB 含单元测试

### RustFS 对象存储接口
- RustFSClient 抽象接口（put/get/delete/list）
- LocalFileSystemRustFS 本地文件系统实现
- 明确角色定义：纯资产 BLoB 存储

---

## v0.2.0.0 (2026-06-07) — IEC 61499 功能块框架

### FB 类型系统
- FBType 枚举：BASIC / COMPOSITE / SERVICE_INTERFACE
- FunctionBlock 基类接口
- BasicFunctionBlock（ECCResource）
- CompositeFunctionBlock（children_）
- ServiceInterfaceFunctionBlock（ProtocolAdapter 桥接）
- DeviceModel：Device → Resource → FBNetwork 三层结构

### EC State Machine
- ECState/ECTransition/ECAction 数据结构
- 纯事件驱动执行引擎
- 守卫条件支持
- ECC 算法执行虚函数

### FBNetwork 与序列化
- FBNetwork 容器（FB 实例 + 连接管理）
- EventConnection/DataConnection
- JSON 序列化/反序列化（与 .hy 格式对齐）
- Round-trip 验证

### ServiceInterfaceFB
- SIFB 注册工厂模式
- MQTTInputSIFB / MQTTOutputSIFB / InternalAdapterSIFB 模板
- CMake target `huayan_iec61499_sifb`

---

## v0.1.0.0 (2026-06-07) — 初始发布

- Qt 6.8.3 C++20 单进程应用
- 工业方案框架：三层架构（行业层/平台能力层/场景方案层）
- 12 行业业务方案文档
- 19 个多页 QML 原型
- 16 套 Mock 数据
- 15 个行业深潜文档
- 行业业务方案与 QML 原型
- AI Project OS 制度体系
- CI/CD 流水线
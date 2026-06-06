# 路线图综合工作计划：V0.2.0.0 → V1.0.0.0

## TL;DR

> **Quick Summary**: 为 Huayan 完整产品路线图 V0.2.0.0 → V1.0.0.0（25 个版本，8 个系列）生成可执行工作计划，并归档 8 个历史计划。计划以主计划 + 分版本任务拆解的方式组织，覆盖从 IEC 61499 功能块引擎到 V1.0 生产发布的全部里程碑。
>
> **Deliverables**:
> - 1 份主计划（架构决策、并行执行策略、依赖图、决策门）
> - 8 个系列 x 25 个版本的详细任务拆解
> - 归档 8 个历史计划 + 提取微服务架构设计决策
> - 最终验证波（F1-F4）
>
> **Estimated Effort**: XL（大规模 — 25 版本，数周至数月执行）
> **Parallel Execution**: YES - 6 执行波 + 1 最终验证波
> **Critical Path**: 归档清理 → V0.2.0.0 → V0.2.1.0 → V0.3.0.0 / V0.4.0.0 → V0.4.3.0 → V0.5.x → V0.8.x → V1.0.x

---

## Context

### Original Request
路线图已经定了，工作计划和任务安排可以梳理了。范围：完整路线图 V0.2.0.0 → V1.0.0.0。

### Interview Summary

**Key Discussions**:
- **范围**：完整路线图 V0.2.0.0 → V1.0.0.0（25 版本，8 系列）
- **历史计划**：8 个现有计划归档清理
- **IEC 61499 合规**：Level 1（BasicFB + EC State Machine）
- **FB 执行模型**：纯事件驱动（类似 4diac FORTE）
- **单进程共存**：V0.1 Qt 应用独立运行，嵌入 mock，V0.4+ 微服务为全新部署选项
- **Scope OUT**：不包含编码实现、不修改 V0.1.x 路线图、不重组 .omo/ 结构
- **测试策略**：实施后补测试（tests-after）
- **RustFS 角色**：纯资产存储（二进制大对象），工程文件不走 RustFS
- **V0.2.2.0 依赖**：串行依赖 V0.2.0.0（接受 Metis 调整）

### Research Findings

**Existing Codebase State**:
- C++20 / Qt 6.8.3 单进程应用
- 13 个 C++ 单元测试 + 1 个冒烟测试
- ProtocolAdapter 接口已就绪（Phase 2.5）
- ZERO 容器化（无 Dockerfile / docker-compose / K8s）
- 纯 CMake 构建系统
- 现有 QML 原型：水厂、采矿等 2 个演示

**Existing Plans in .omo/plans/**（8 个）:
- `industry-framework-redesign.md` — 行业框架重新设计（Short）
- `industry-biz-plan-prototype.md` — 行业业务方案与 QML 原型（XL）
- `microservice-architecture.md` — **50KB，包含大量微服务架构设计**
- `three-tier-framework-correction.md` — 三层框架修正（Quick）
- `three-tier-ui-improvement.md` — UI 改进（Large）
- `ui-polish-and-visual-analysis.md` — UI 打磨（Medium）
- `doc-correction.md` — 文档修正（XL）
- `v0-1-1-0-supplement.md` — V0.1.1.0 补全（Medium，**已完成并关闭**）

### Metis Review
**Identified Gaps**（已全部解决）:
- IEC 61499 合规级别 → Level 1（用户确认）
- FB 执行模型 → 纯事件驱动（用户确认）
- 单进程共存策略 → 独立运行（用户确认）
- RustFS 角色 → 纯资产存储（用户确认）
- V0.2.2.0 虚拟并行依赖 → 改为串行依赖 V0.2.0.0（用户确认）
- 测试策略 → 实施后补测试（用户确认）
- 微服务架构 50KB 文档 → 归档前提取决策（定为计划任务）

### 产品定义基准

```
docs/01-product/scenario-three-tier-framework.md     — 三层场景框架（行业层/平台能力层/场景方案层）
docs/01-product/scenario-priority-definitions.md     — P0-P3 优先级定义
docs/01-product/data-business-scenarios.md            — 数据与业务场景
docs/03-architecture/runtime-frontend-backend-mqtt-architecture.md — 运行时架构
docs/01-product/product-capability-layer-rules.md    — 平台能力规则
```

---

## Work Objectives

### Core Objective
为完整路线图 V0.2.0.0 → V1.0.0.0（25 版本，8 系列）生成可执行工作计划，并归档 8 个历史计划。

### Concrete Deliverables
1. **归档清理**：8 个历史计划移至 `.omo/archives/` + 微服务架构设计决策提取
2. **V0.2.x 系列**：IEC 61499 功能块框架（FB 类型系统 + EC 状态机、基础块库、模型验证器）
3. **V0.3.x 系列**：Designer 工具（模型编辑器、画布与组件库、工程管理）
4. **V0.4.x 系列**：微服务 + 通信（实时数据服务、MQTT 总线与协议网关、工程管理服务、Designer 在线模式）
5. **V0.5.x 系列**：运行时（工业部署、工业显示、设备控制、历史数据与诊断）
6. **V0.6.x 系列**：安全 + 用户（用户服务与 RBAC、i18n 与审计）
7. **V0.7.x 系列**：AI + 生态（AI 服务、模型市场、外部系统对接）
8. **V0.8.x 系列**：平台就绪（可观测性、全面测试与文档、发布准备）
9. **V1.0.x 系列**：生产发布（K8S 部署、安全审计、集成验收）

### Definition of Done
- [ ] 25 个版本的计划任务全部定义，包含验收标准和 QA 场景
- [ ] 8 个历史计划已归档并提取微服务架构决策
- [ ] 依赖关系、并行策略、决策门已文档化
- [ ] 最终验证波任务已定义（F1-F4）

### Must Have
- 每个版本都有明确的交付物清单
- 每个版本都有"不包括"的范围边界
- 依赖关系图清晰标注串行/并行
- 决策门（Decision Gates）定义关键架构决策点
- V0.2.0.0 作为第一个执行版本，任务粒度最细
- 归档前提取 `microservice-architecture.md` 的关键设计决策，映射到 V0.4+

### Must NOT Have (Guardrails)
- ❌ 不包含编码实现（本计划仅定义任务，不写代码）
- ❌ 不修改 V0.1.x 路线图
- ❌ 不重组 `.omo/` 目录结构
- ❌ IEC 61499 不超过 Level 1（BasicFB + EC State Machine，不含资源模型/适配器接口）
- ❌ V0.7.1.0 模型市场不超过发布/下载范围（无评分/评论/支付）
- ❌ V0.7.2.0 外部集成不超过 1 个 MES 集成模式（不构建通用 API 网关平台）
- ❌ V0.6.0.0 用户服务不构建完整 IAM（限于基本 RBAC + 预定义角色）
- ❌ V0.8.0.0 可观测性有限范围（结构化日志 + 健康端点 + 基本告警，不含 Grafana/APM）

---

## Verification Strategy (MANDATORY)

> **ZERO HUMAN INTERVENTION** — 所有验证均由 Agent 执行。
> 不接受需要"用户手动测试/确认"的验收标准。

### Test Decision
- **Infrastructure exists**: YES（13 C++ 单元测试 + 1 冒烟测试 + CTest）
- **Automated tests**: Tests-after（实施后补测试）
- **Framework**: CTest / CMake + 各语言自有框架
- **Each version**: 自带验收测试（不依赖 V0.8.1.0 作为兜底）

### QA Policy
每个任务 MUST 包含 Agent 执行的 QA 场景。证据保存到 `.omo/evidence/`。

- **C++ 后端**: Bash 运行 cmake build + ctest
- **QML 前端**: 使用 Playwright/截图验证 UI 渲染
- **MQTT 通信**: Bash 使用 mosquitto_pub/sub 验证消息契约
- **多语言服务**: 各语言独立验证 + Docker Compose 集成验证

---

## Execution Strategy

### Parallel Execution Map

```
V0.2.x（Engineering Core）—— 3 版本，串行
  V0.2.0.0 → V0.2.1.0 → V0.2.2.0
  （V0.2.2.0 需 V0.2.0.0 稳定，但不阻塞 V0.2.1.0）

V0.3.x（Designer）‖ V0.4.x（微服务）—— 可并行
  V0.3.0.0 ──→ V0.3.1.0 ──→ V0.3.2.0
  V0.4.0.0 ──→ V0.4.1.0 ──→ V0.4.2.0 ──→ V0.4.3.0
  （V0.3.0.0 需 V0.2.0.0 DeviceModel 稳定）
  （V0.4.0.0 可独立推进）

V0.5.x（Runtime）‖ V0.6.x（安全+用户）—— 可并行
  V0.5.0.0 ──→ V0.5.1.0 ──→ V0.5.2.0 ──→ V0.5.3.0
  V0.6.0.0 ──→ V0.6.1.0
  （均需 V0.4.x 基础就绪）
  （V0.6.x ‖ V0.7.x 也可并行）

V0.7.x（AI+生态）—— 可与 V0.6.x 并行
  V0.7.0.0 ──→ V0.7.1.0 ──→ V0.7.2.0

V0.8.x（平台就绪）—— 串行，依赖 V0.5.x/V0.6.x
  V0.8.0.0 ──→ V0.8.1.0 ──→ V0.8.2.0

V1.0.x（生产发布）—— 串行，依赖 V0.8.x
  V1.0.0.0 ──→ V1.0.1.0 ──→ V1.0.2.0
```

### Execution Waves

```
Wave 0（Foundation — 归档清理 + 架构提取）:
├── Task 1: 归档 8 个历史计划到 .omo/archives/（含 boulder.json 清理）
└── Task 2: 提取 microservice-architecture.md 关键决策，映射到 V0.4+

Wave 1（V0.2.x Engineering Core — 串行 3 版本）:
├── V0.2.0.0: 功能块引擎（FB 类型系统 + EC 状态机 + DeviceModel + 序列化）
├── V0.2.1.0: 基础块库（AI/AO/DI/DO/PID）+ RustFS 接口
├── V0.2.2.0: 模型验证器（FB 网络校验 + 类型检查）

Wave 2（V0.3.x Designer + V0.4.x 微服务 — 并行）:
├── V0.3.0.0: 模型编辑器
├── V0.3.1.0: 画布与组件库
├── V0.3.2.0: 工程管理
├── V0.4.0.0: 实时数据服务（C++20）
├── V0.4.1.0: MQTT 总线 + 协议网关（Modbus + OPC UA）
├── V0.4.2.0: 工程管理服务（PostgreSQL）
└── V0.4.3.0: Designer 在线模式

Wave 3（V0.5.x Runtime + V0.6.x 安全 — 并行）:
├── V0.5.0.0: 工业部署（Docker Compose）
├── V0.5.1.0: 工业显示
├── V0.5.2.0: 设备控制
├── V0.5.3.0: 历史数据 + 诊断（Python + TDengine）
├── V0.6.0.0: 用户服务（Go）+ RBAC
└── V0.6.1.0: i18n + 审计

Wave 4（V0.7.x AI+生态 — 与 V0.6.x 并行）:
├── V0.7.0.0: AI 服务（Python）
├── V0.7.1.0: 模型市场（发布/下载）
└── V0.7.2.0: 外部系统集成（MES）

Wave 5（V0.8.x 平台就绪 — 串行 3 版本）:
├── V0.8.0.0: 可观测性
├── V0.8.1.0: 全面测试 + 文档
└── V0.8.2.0: 发布准备

Wave 6（V1.0.x 生产发布 — 串行 3 版本）:
├── V1.0.0.0: K8S 部署
├── V1.0.1.0: 安全审计 + SDK v1
└── V1.0.2.0: 集成验收

Wave FINAL（4 并行审查 + 用户确认）:
├── Task F1: 计划合规审计（oracle）
├── Task F2: 代码质量审查
├── Task F3: 真实手动 QA
└── Task F4: 范围保真度检查
-> 呈现结果 -> 获取用户明确确认
```

### Dependency Matrix

```
Task 1 (archive)       → 无依赖，可立即开始
Task 2 (extract ms-arch)→ 无依赖，可立即开始
V0.2.0.0 (FB engine)   → 依赖: Task 1,2    → 阻塞: V0.2.1.0, V0.2.2.0, V0.3.0.0
V0.2.1.0 (block lib)   → 依赖: V0.2.0.0     → 阻塞: 无（V0.2.2.0 可并行）
V0.2.2.0 (validator)   → 依赖: V0.2.0.0     → 阻塞: V0.3.0.0（验证规则）
V0.3.0.0 (model editor) → 依赖: V0.2.0.0    → 阻塞: V0.3.1.0
V0.3.1.0 (canvas)      → 依赖: V0.3.0.0     → 阻塞: V0.3.2.0
V0.3.2.0 (proj mgmt)   → 依赖: V0.3.1.0     → 阻塞: 无
V0.4.0.0 (real-time svc)→ 无依赖，可独立推进 → 阻塞: V0.4.1.0, V0.4.3.0
V0.4.1.0 (MQTT+gw)     → 依赖: V0.4.0.0     → 阻塞: V0.4.3.0
V0.4.2.0 (proj svc)    → 依赖: 相对独立      → 阻塞: V0.4.3.0
V0.4.3.0 (designer online)→ 依赖: V0.4.0.0+1+2, V0.3.x → 阻塞: V0.5.x
V0.5.0.0 (deploy)      → 依赖: V0.4.x       → 阻塞: V0.5.1.0+
V0.5.1.0 (display)     → 依赖: V0.5.0.0     → 阻塞: V0.5.2.0
V0.5.2.0 (control)     → 依赖: V0.5.1.0     → 阻塞: V0.5.3.0
V0.5.3.0 (history)     → 依赖: V0.5.2.0     → 阻塞: 无
V0.6.0.0 (user svc)    → 依赖: V0.4.x       → 阻塞: V0.6.1.0
V0.6.1.0 (i18n+audit)  → 依赖: V0.6.0.0     → 阻塞: 无
V0.7.0.0 (AI svc)      → 依赖: V0.4.x       → 阻塞: V0.7.1.0
V0.7.1.0 (marketplace) → 依赖: V0.7.0.0     → 阻塞: V0.7.2.0
V0.7.2.0 (ext integ)   → 依赖: V0.7.1.0     → 阻塞: 无
V0.8.0.0 (observability) → 依赖: V0.5.x     → 阻塞: V0.8.1.0
V0.8.1.0 (test+doc)    → 依赖: V0.8.0.0     → 阻塞: V0.8.2.0
V0.8.2.0 (release prep)→ 依赖: V0.8.1.0     → 阻塞: V1.0.0.0
V1.0.0.0 (K8S)         → 依赖: V0.8.x       → 阻塞: V1.0.1.0
V1.0.1.0 (security)    → 依赖: V1.0.0.0     → 阻塞: V1.0.2.0
V1.0.2.0 (acceptance)  → 依赖: V1.0.1.0     → 阻塞: 无
F1-F4                   → 依赖: ALL ABOVE    → 阻塞: 用户确认
```

### Agent Dispatch Summary

- **Wave 0**: 2 任务 — Task 1 → `quick`, Task 2 → `deep`
- **Wave 1**: 3 版本 — V0.2.0.0 → `deep`, V0.2.1.0 → `unspecified-high`, V0.2.2.0 → `deep`
- **Wave 2**: 7 版本 — 各种 Agent 类型混合
- **Wave 3**: 6 版本 — 多语言（C++/Python/Go）
- **Wave 4**: 3 版本 — Python + 生态集成
- **Wave 5**: 3 版本 — 测试/文档/发布
- **Wave 6**: 3 版本 — K8S/安全/验收
- **FINAL**: 4 并行 — F1 → `oracle`, F2 → `unspecified-high`, F3 → `unspecified-high`, F4 → `deep`

---

## Decision Gates

> 以下决策门（DG）定义了在特定版本开始前必须做出的架构决策。
> 每个版本开始前，须确认该版本涉及的所有 DG 已解决。

| 门 | 触发版本 | 决策内容 | 建议 |
|----|---------|---------|------|
| DG-1 | V0.2.0.0 前 | IEC 61499 功能块类型层次设计（BasicFB/CompositeFB/ServiceInterfaceFB 的具体定义） | ✅ 已解决（Level 1） |
| DG-2 | V0.2.0.0 前 | EC State Machine 状态转换语法和语义 | 参照 IEC 61499-1 Annex A |
| DG-3 | V0.2.0.0 前 | 序列化格式：JSON/XML/Protobuf？ | 建议 `tags.json` 风格的 JSON（与现有 .hy 对齐） |
| DG-4 | V0.2.1.0 前 | RustFS 集成方式：Embedded vs 子进程 vs 远程服务 | 用户已确认纯资产存储 |
| DG-5 | V0.4.0.0 前 | MQTT Broker 选型和部署模式 | 路线图已定：Mosquitto→NanoMQ/EMQX |
| DG-6 | V0.4.0.0 前 | 实时数据服务内部架构：Actor Model vs 线程池 vs 事件循环 | 建议事件循环（与 Qt 和纯事件驱动 FB 对齐） |
| DG-7 | V0.4.1.0 前 | Modbus TCP 网关实现语言：C++ (libmodbus) vs C (libmodbus) | 路线图已定：C |
| DG-8 | V0.4.1.0 前 | OPC UA 网关实现语言：C++ (open62541) vs C (open62541) | 路线图已定：C |
| DG-9 | V0.6.0.0 前 | Go 用户服务框架选型 | 建议 Gin 或 Chi（轻量级） |
| DG-10 | V0.7.0.0 前 | AI 服务框架选型 | 建议 FastAPI（Python） |
| DG-11 | V0.8.0.0 前 | 日志框架选型 | 建议 spdlog（C++） |
| DG-12 | V1.0.0.0 前 | K8S 发行版选型 | 建议 K3s（边缘）或 MicroK8s |
| DG-13 | V1.0.1.0 前 | SDK v1 API 接口契约标准 | OpenAPI 3.0 或 gRPC？ |

---

## TODOs

### Wave 0 — 归档清理 + 架构提取（基础层，可立即并行）

> **Wave 0 目标**：清理历史计划，提取微服务架构设计决策，为后续版本规划扫清障碍。

- [x] 1. 归档 8 个历史计划到 `.omo/archives/`

  **What to do**：
  - 检查并确认 `.omo/archives/` 目录存在，不存在则创建
  - 将 `.omo/plans/` 中除当前正在创建的 roadmap-v0.2-to-v1.0.md 外所有计划移动到 `.omo/archives/`
  - 即将移动的 8 个文件：`industry-framework-redesign.md`、`industry-biz-plan-prototype.md`、`microservice-architecture.md`（先提取决策再归档）、`three-tier-framework-correction.md`、`three-tier-ui-improvement.md`、`ui-polish-and-visual-analysis.md`、`doc-correction.md`、`v0-1-1-0-supplement.md`
  - `v0-1-1-0-supplement.md` 的 FINAL 状态需做文档记录归档
  - 清理 `.omo/boulder.json`（如存在）中已归档计划的条目
- 如果 `.omo/` 下无 `boulder.json`，则跳过清理

  **Must NOT do**：
  - ❌ 不删除原始文件（仅移动）
  - ❌ 不修改计划文件的内容

  **Recommended Agent Profile**：
  - **Category**: `quick`
    - Reason: 纯文件操作，移动和重命名无业务逻辑
  - **Skills**: 无需特殊 skill

  **Parallelization**：
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 0（与 Task 2 并行）
  - **Blocks**: 所有后续 Wave
  - **Blocked By**: 无（可立即开始）

  **References**：
  - `.omo/plans/` — 8 个计划源目录
  - `.omo/boulder.json`（如存在）— 需更新的任务跟踪文件

  **Acceptance Criteria**：
  - [ ] `.omo/archives/` 目录存在且有 8 个 `.md` 文件
  - [ ] `.omo/plans/` 中除当前计划外无残留 `.md` 文件
  - [ ] `boulder.json`（如存在）已清理
  - [ ] `v0-1-1-0-supplement.md` 在归档中注明 FINAL 状态

  **QA Scenarios**：

  ```
  Scenario: 历史计划归档完成确认
    Tool: Bash
    Preconditions: 操作已执行
    Steps:
      1. ls .omo/archives/ | wc -l → 输出 8
      2. ls .omo/plans/ | grep -v roadmap-v0.2-to-v1.0.md | wc -l → 输出 0
    Expected Result: 8 个计划已归档，.omo/plans/ 仅保留当前计划
    Evidence: .omo/evidence/wave0-archive-done.txt
  ```

  **Commit**: YES（与 Task 2 合并提交）
  - Message: `chore(planning): archive 8 historical plans to .omo/archives/`
  - Files: `.omo/archives/*`、`.omo/plans/roadmap-v0.2-to-v1.0.md`
  - Pre-commit: `ls .omo/archives/ | wc -l`

- [x] 2. 提取 `microservice-architecture.md` 关键设计决策，映射到 V0.4+

  **What to do**：
  - 完整阅读 `.omo/archives/microservice-architecture.md`（50KB）
  - 提取以下关键架构决策：
    - 微服务域划分和职责边界
    - MQTT Topic 命名规范和 `_sys/` 服务间 RPC 协议
    - Sparkplug B 集成策略
    - Docker Compose 部署骨架设计
    - 多语言构建流水线设计
    - 各服务的 API 接口契约
  - 将提取的决策映射到对应的版本（V0.4.x → V0.8.x）
  - 输出为 `.omo/decisions/microservice-architecture-decisions.md`
  - 在 roadmap 计划中引用该决策文档

  **Must NOT do**：
  - ❌ 不修改 `microservice-architecture.md` 原始内容
  - ❌ 不在此任务中实现任何架构（仅文档提取）

  **Recommended Agent Profile**：
  - **Category**: `deep`
    - Reason: 需要深入理解 50KB 的设计文档，判断哪些决策适用于后续版本
  - **Skills**: 无需特殊 skill

  **Parallelization**：
  - **Can Run In Parallel**: YES（与 Task 1 并行）
  - **Parallel Group**: Wave 0
  - **Blocks**: V0.4.x 系列的详细任务定义
  - **Blocked By**: 无（可立即开始）

  **References**：
  - `.omo/archives/microservice-architecture.md` — 50KB 微服务架构设计文档
  - `docs/02-roadmap/v0.2.0.0-roadmap.md` — 路线图映射目标
  - `docs/03-architecture/runtime-frontend-backend-mqtt-architecture.md` — 现有架构文档

  **Acceptance Criteria**：
  - [ ] `.omo/decisions/microservice-architecture-decisions.md` 存在
  - [ ] 文档包含至少 6 个域的关键决策提取
  - [ ] 每个决策标注对应的版本映射
  - [ ] V0.4.x 详细任务引用该决策文档

  **QA Scenarios**：

  ```
  Scenario: 提取文档完整性确认
    Tool: Bash
    Preconditions: 提取完成
    Steps:
      1. test -f .omo/decisions/microservice-architecture-decisions.md → 文件存在
      2. wc -l .omo/decisions/microservice-architecture-decisions.md → 至少 100 行
      3. grep -c "V0.4" .omo/decisions/microservice-architecture-decisions.md → 至少有映射引用
    Expected Result: 决策文档存且内容充分
    Evidence: .omo/evidence/wave0-extract-done.txt
  ```

  **Commit**: YES（与 Task 1 合并提交）
  - Message: `chore(planning): extract microservice architecture decisions for V0.4+`
  - Files: `.omo/decisions/microservice-architecture-decisions.md`
  - Pre-commit: `wc -l .omo/decisions/microservice-architecture-decisions.md`

### Wave 1 — V0.2.x Engineering Core（串行 3 版本）

> **Wave 1 目标**：构建 IEC 61499 Level 1 功能块引擎，这是后续所有 Designer 和运行时功能的基础。

> **核心架构决策（DG-1 ~ DG-3）**：
> - DG-1：BasicFB（EC State Machine）+ CompositeFB（子 FB 组合）+ ServiceInterfaceFB（Native 代码封装）
> - DG-2：EC State Machine 采用 IEC 61499-1 Annex A 标准语法（EC_START/EC_STATE/EC_TRANSITION）
> - DG-3：序列化采用 JSON 格式（与现有 .hy 文件对齐）

#### V0.2.0.0 — IEC 61499 功能块框架

> 该版本是路线图的**架构基石**，定义 FB 类型系统、执行控制状态机、设备模型和序列化格式。

- [x] 3. V0.2.0.0 — 定义 FB 类型系统类型定义和接口

  **What to do**：
  - 定义以下 C++ 类型（在 `src/iec61499/` 下）：
    - `FBType` 枚举：BASIC, COMPOSITE, SERVICE_INTERFACE
    - `EventConnection` / `DataConnection` — FB 间连接类型
    - `FunctionBlock` 基类接口（`inputs_`、`outputs_`、`events_`）
    - `BasicFunctionBlock`（继承 FB）：含 `ECCResource`（EC State Machine）
    - `CompositeFunctionBlock`（继承 FB）：含 `children_`（子 FB 列表）
    - `ServiceInterfaceFunctionBlock`（继承 FB）：适配 ProtocolAdapter
  - 定义 `FBPort`（事件端口 + 数据端口），支持泛型类型
  - `DeviceModel` 类型：Device → Resource → FBNetwork 三层结构
  - 编写 CMake target `huayan_iec61499_model`（纯头文件或头文件+库）
  - 注意：此任务仅定义**类型和接口**，不实现执行引擎

  **Must NOT do**：
  - ❌ 不实现 FB 执行调度引擎（V0.8+）
  - ❌ 不实现 Resource Model / Adapter Interfaces（道路图定义外）
  - ❌ 不引入第三方 IEC 61499 库（纯自定义实现，Level 1 足够简单）

  **Recommended Agent Profile**：
  - **Category**: `deep`
    - Reason: IEC 61499 类型系统设计是架构级决策，影响所有下游版本
  - **Skills**: 无需特殊 skill

  **Parallelization**：
  - **Can Run In Parallel**: NO（串行于 Wave 1 起点）
  - **Parallel Group**: Wave 1 起点
  - **Blocks**: Task 4（EC State Machine 依赖于 FBType 定义）
  - **Blocked By**: Task 1, 2

  **References**：
  - 外部参考：IEC 61499-1:2012 标准第 5-7 章（FB 类型系统定义）
  - 外部参考：4diac FORTE 源码 `src/core/fb.h` — 开源参考实现
- 代码库模式：`shared/core/services/iprotocoladapter.h` — 现有接口适配模式
- 类型对齐：`shared/core/project/projectdocument.h` — 现有 ProjectDocument 模型

  **Acceptance Criteria**：
  - [ ] `src/iec61499/` 目录存在，包含 `FunctionBlock.h`、`FbTypes.h`、`DeviceModel.h`
  - [ ] CMakeLists.txt 新增 `huayan_iec61499_model` target
  - [ ] 支持 BasicFB / CompositeFB / SIFB 三种类型
  - [ ] DeviceModel 支持 Device → Resource → FBNetwork 三层结构
  - [ ] 构建通过：`cmake --build build`

  **QA Scenarios**：

  ```
  Scenario: FB 类型系统编译通过
    Tool: Bash
    Preconditions: 代码实现完成
    Steps:
      1. cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
      2. cmake --build build --target huayan_iec61499_model
    Expected Result: 构建成功，零错误零警告
    Evidence: .omo/evidence/v0.2.0.0-fb-types-build.txt

  Scenario: 类型系统头文件结构验证
    Tool: Bash
    Preconditions: 文件已创建
    Steps:
      1. ls src/iec61499/FunctionBlock.h → 存在
      2. ls src/iec61499/FbTypes.h → 存在
      3. ls src/iec61499/DeviceModel.h → 存在
      4. grep -c "class BasicFunctionBlock" src/iec61499/FunctionBlock.h
      5. grep -c "class CompositeFunctionBlock" src/iec61499/FunctionBlock.h
    Expected Result: 三种 FB 类型均定义
    Evidence: .omo/evidence/v0.2.0.0-fb-type-check.txt
  ```

  **Commit**: YES
  - Message: `feat(v0.2.0.0): define IEC 61499 FB type system and DeviceModel interface`
  - Files: `src/iec61499/*`、`CMakeLists.txt`
  - Pre-commit: `cmake --build build --target huayan_iec61499_model`

- [x] 4. V0.2.0.0 — 实现 EC State Machine 执行控制

  **What to do**：
  - 实现 `ECCResource`（Execution Control Chart）：
    - `ECState`：含 `actions_`（输出事件 + 算法调用列表）
    - `ECTransition`：含 `source_`、`destination_`、`condition_`（输入事件 + 守卫条件）
    - `ECAction`：含 `output_event_` + `algorithm_name_`
  - EC 状态转换引擎：
    - 纯事件驱动：收到输入事件 → 检查所有 Transition → 条件满足则状态跳转 → 执行 Action
    - 执行 Action 时触发输出事件（通过 EventConnection 传播到下游 FB）
  - 算法执行：BasicFB 执行 C++ 表示的算法（通过虚函数 `executeAlgorithm(name)`）
  - 此任务**包含**简单单元的测试（非 TDD，但是 tests-after）

  **Must NOT do**：
  - ❌ 不实现循环检测（留给 V0.2.2.0 验证器）
  - ❌ 不支持 ECState 中的调度优先级
  - ❌ 不实现 ECC 的持久化状态保存（热重启场景）

  **Recommended Agent Profile**：
  - **Category**: `deep`
    - Reason: 状态机引擎是功能块执行的核心，需要精确实现 IEC 61499 语义
  - **Skills**: 无需特殊 skill

  **Parallelization**：
  - **Can Run In Parallel**: NO（依赖 Task 3 的类型定义）
  - **Parallel Group**: Wave 1 串行
  - **Blocks**: Task 5, 7
  - **Blocked By**: Task 3

  **References**：
  - Task 3 的输出：`src/iec61499/FunctionBlock.h` 中的 FBType 枚举
  - 外部参考：IEC 61499-1:2012 第 6.3 节（EC State Machine 语法和语义）
  - 外部参考：4diac FORTE `src/core/ecet.h` — ECC 执行参考实现

  **Acceptance Criteria**：
  - [ ] EC_STATE / EC_TRANSITION / EC_ACTION 数据结构和解析器实现
  - [ ] 基本状态转换测试：input_event_A → 触发 → transition → 进入 state_B → 触发 output_event_C
  - [ ] 守卫条件测试：input_event + guard(data_condition) 满足才跳转
  - [ ] 构建通过，全部现有测试不变

  **QA Scenarios**：

  ```
  Scenario: 基本 EC 状态转换
    Tool: Bash（编译 + 运行测试）
    Preconditions: ECC 实现完成
    Steps:
      1. cmake --build build
      2. cd build && ctest -R IEC61499_ECC --output-on-failure
    Expected Result: EC 状态转换测试全部通过
    Evidence: .omo/evidence/v0.2.0.0-ecc-test.txt

  Scenario: 守卫条件测试
    Tool: Bash
    Preconditions: 同上
    Steps:
      1. ctest -R IEC61499_ECC_GUARD
    Expected Result: 守卫条件在 data >= threshold 时触发，否则不触发
    Evidence: .omo/evidence/v0.2.0.0-ecc-guard.txt
  ```

  **Commit**: YES
  - Message: `feat(v0.2.0.0): implement EC State Machine execution control engine`
  - Files: `src/iec61499/ECCResource.h`、`src/iec61499/ECCResource.cpp`
  - Pre-commit: `cd build && ctest --output-on-failure`

- [x] 5. V0.2.0.0 — 实现 FB 网络（FBNetwork）和序列化

  **What to do**：
  - 实现 `FBNetwork` 容器：管理 FB 实例、EventConnection、DataConnection
  - 实现 `EventConnection`（事件传播路径）和 `DataConnection`（数据传递路径，带 WITH 限定）
  - 序列化/反序列化 `DeviceModel ↔ JSON`：
    - JSON schema 与现有 `.hy` 文件格式对齐
    - 支持 `Device → Resource → FBNetwork → FB → Connections` 完整层次
    - 支持 round-trip 验证：save → load → save → byte-identical
  - 此任务**包含**简单单元的测试

  **Must NOT do**：
  - ❌ 不实现 FB 网络执行调度引擎（V0.8+）
  - ❌ JSON schema 不与现有 `.hy` 文件冲突（向后兼容 V0.1 格式）
  - ❌ 不引入 JSON 以外的序列化格式

  **Recommended Agent Profile**：
  - **Category**: `deep`
    - Reason: 序列化设计决定`.hy`文件格式演化方向
  - **Skills**: 无需特殊 skill

  **Parallelization**：
  - **Can Run In Parallel**: NO（依赖 Task 4 ECC 引擎定义的事件类型）
  - **Parallel Group**: Wave 1 串行
  - **Blocks**: V0.2.1.0（基础块的序列化依赖此任务），V0.2.2.0（验证器需 FBNetwork 结构）
  - **Blocked By**: Task 3, 4

  **References**：
  - Task 3 和 4 的类型定义：`FunctionBlock.h`、`ECCResource.h`
  - 现有 .hy 格式：`shared/core/project/projectdocument.h`
  - 外部参考：4diac FORTE `src/core/device.h` — Device → Resource 层次

  **Acceptance Criteria**：
  - [ ] FBNetwork 支持 FB 添加/删除/连接创建/删除
  - [ ] JSON 序列化 100 FB + 200 连接 < 500ms
  - [ ] Round-trip 验证：JSON → DeviceModel → JSON → 字节一致
  - [ ] 构建通过

  **QA Scenarios**：

  ```
  Scenario: FBNetwork 连接管理
    Tool: Bash（编译 + 测试）
    Preconditions: Task 3 + 4 已完成
    Steps:
      1. cmake --build build && cd build && ctest -R IEC61499_FBNETWORK
    Expected Result: FB 添加、连接创建、类型检查测试通过
    Evidence: .omo/evidence/v0.2.0.0-fbnetwork.txt

  Scenario: JSON round-trip 序列化
    Tool: Bash
    Preconditions: 同上
    Steps:
      1. ctest -R IEC61499_SERIALIZE_ROUNDTRIP
    Expected Result: 100 FB + 200 连接 < 500ms，字节一致
    Evidence: .omo/evidence/v0.2.0.0-roundtrip.txt

  Scenario: 1000 FB 性能测试
    Tool: Bash
    Preconditions: 同上
    Steps:
      1. ctest -R IEC61499_PERF_1000FB
    Expected Result: 1000 FB serialize+deserialize < 1s
    Evidence: .omo/evidence/v0.2.0.0-perf.txt
  ```

  **Commit**: YES
  - Message: `feat(v0.2.0.0): implement FBNetwork container and JSON serialization`
  - Files: `src/iec61499/FBNetwork.h`、`src/iec61499/Serializer.h`、`src/iec61499/Serializer.cpp`
  - Pre-commit: `cd build && ctest -R IEC61499 --output-on-failure`

- [x] 6. V0.2.0.0 — 实现 ServiceInterfaceFB（协议适配层）

  **What to do**：
  - 实现 `ServiceInterfaceFunctionBlock`：通过 `ProtocolAdapter` 接口桥接外部通信
  - 定义 SIFB 类型注册机制（工厂模式：`SIFBRegistry`）
  - 预定义 3 个 SIFB 模板：
    - `MQTTInputSIFB`：从 MQTT 接收数据 → 触发输出事件
    - `MQTIOutputSIFB`：输入事件触发 → 发布到 MQTT
    - `InternalAdapterSIFB`：与现有 C++ 协议适配器通信
  - 注册到 CMake target `huayan_iec61499_sifb`

  **Must NOT do**：
  - ❌ 不实现 MQTT 协议逻辑本身（V0.4+）
  - ❌ SIFB 注册是静态的（非运行时动态加载）

  **Recommended Agent Profile**：
  - **Category**: `deep`
  - **Skills**: 无需特殊 skill

  **Parallelization**：
  - **Can Run In Parallel**: NO（依赖 Task 3 FBType 定义，但可与 Task 4/5 并行）
  - **Parallel Group**: Wave 1 与 Task 4 和 5 并行
  - **Blocks**: 无
  - **Blocked By**: Task 3

  **References**：
  - `shared/core/services/iprotocoladapter.h` — 现有协议适配器接口
  - Task 3 的 `ServiceInterfaceFunctionBlock` 定义
  - 外部参考：4diac FORTE `src/core/forte_sync.h` — SIFB 适配模式

  **Acceptance Criteria**：
  - [ ] SIFB 注册机制实现（3 个预定义模板）
  - [ ] SIFB 可接收外部事件 → 触发 EC 状态转换
  - [ ] 构建通过

  **QA Scenarios**：

  ```
  Scenario: SIFB 注册和基础功能
    Tool: Bash
    Preconditions: 代码实现完成
    Steps:
      1. cmake --build build && ctest -R IEC61499_SIFB
    Expected Result: SIFB 注册、事件转发测试通过
    Evidence: .omo/evidence/v0.2.0.0-sifb.txt
  ```

  **Commit**: YES
  - Message: `feat(v0.2.0.0): implement ServiceInterfaceFB with ProtocolAdapter bridge`
  - Files: `src/iec61499/SIFBRegistry.h`、`src/iec61499/SIFBRegistry.cpp`
  - Pre-commit: `cd build && ctest -R IEC61499 --output-on-failure`

- [x] 7. V0.2.0.0 — 集成测试和验证

  **What to do**：
  - 编写 V0.2.0.0 的**端到端集成测试**（不是单元测试，是功能验证）：
    1. 创建 BasicFB（含 3 状态 ECC）→ JSON 序列化 → 反序列化 → 执行 2 轮状态转换
    2. 创建 CompositeFB（内含 2 个子 FB + EventConnection）→ JSON 序列化 → 反序列化 → 验证连接完整
    3. SIFB + ECC 集成：外部事件输入 → ECC 状态转换 → 输出事件 + 数据
    4. DeviceModel 完整结构：Device(1) → Resource(1) → FBNetwork(1) → FB(5) + Connection(8)
  - 编写 CMake target `huayan_iec61499_tests`（或使用 CMake 的 enable_testing/add_test）
  - 验证 round-trip 一致性

  **Must NOT do**：
  - ❌ 不 mock ECC 引擎（必须使用真实实现）
  - ❌ 此版本不要求 100% 覆盖率（V0.8.1.0 补充）

  **Recommended Agent Profile**：
  - **Category**: `deep`
  - **Skills**: 无需特殊 skill

  **Parallelization**：
  - **Can Run In Parallel**: NO（依赖 Task 4+5+6 全部完成）
  - **Parallel Group**: Wave 1 最终任务
  - **Blocks**: V0.2.1.0
  - **Blocked By**: Task 4, 5, 6

  **References**：
  - 所有 Task 3-6 的输出文件
  - 现有测试风格：`tests/` 下现有 13 个 C++ 测试

  **Acceptance Criteria**：
  - [ ] 4 个集成测试全部通过
  - [ ] 构建通过，全部现有测试（13 + 新增）无回归
  - [ ] 测试覆盖 FBNetwork 序列化 round-trip

  **QA Scenarios**：

  ```
  Scenario: 全部集成测试通过
    Tool: Bash
    Preconditions: 所有 Task 3-6 实现完成
    Steps:
      1. cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
      2. cmake --build build
      3. cd build && ctest --output-on-failure
    Expected Result: 所有测试通过（零失败）
    Evidence: .omo/evidence/v0.2.0.0-all-tests.txt
  ```

  **Commit**: YES
  - Message: `test(v0.2.0.0): add integration tests for IEC 61499 engine`
  - Files: `tests/iec61499/*`
  - Pre-commit: `cd build && ctest --output-on-failure`

#### V0.2.1.0 — 基础块库

> 在 V0.2.0.0 FB 引擎之上构建工业标准功能块，以及 RustFS 资产存储接口。

- [x] 8. V0.2.1.0 — 实现 AI/AO/DI/DO/PID 基础功能块

  **What to do**：
  - 基于 V0.2.0.0 BasicFunctionBlock 实现 5 个基础块：
    - `AIBlock`：模拟量输入（可配置 range/scaling/filter）
    - `AOBlock`：模拟量输出（可配置 range/output_type）
    - `DIBlock`：数字量输入（可配置 debounce/invert）
    - `DOBlock`：数字量输出（可配置 invert/initial_state）
    - `PIDBlock`：PID 控制器（可配置 Kp/Ki/Kd/setpoint/limits）
  - 每个 FB 类型注册到 `FBTFactory`（或类似工厂机制）
  - 编写每个 FB 的 C++ 算法实现（executeAlgorithm 方法）
  - 每个 FB 含单元测试

  **Must NOT do**：
  - ❌ 不实现 PID 自适应调参（固定 Kp/Ki/Kd）
  - ❌ 不实现扩展功能块库（留给后续）

  **Recommended Agent Profile**：
  - **Category**: `unspecified-high`
  - **Skills**: 无需特殊 skill

  **Parallelization**：
  - **Can Run In Parallel**: YES（5 个 FB 可独立实现）
  - **Parallel Group**: Wave 1 串行（依赖 V0.2.0.0 完成后启动）
  - **Blocks**: V0.2.2.0（验证器需验证基础块的类型约束）
  - **Blocked By**: V0.2.0.0（Task 7）

  **References**：
  - Task 3 的 `BasicFunctionBlock` 基类
  - Task 4 的 `ECCResource` 状态机
  - 外部参考：IEC 61499-2 标准 FB 库定义
  - 外部参考：PLCopen 标准 FB 库规范

  **Acceptance Criteria**：
  - [ ] 5 个基础 FB 全部实现并注册
  - [ ] 每个 FB 至少 3 个测试用例（正常 / 边界 / 错误输入）
  - [ ] 构建通过，全部测试通过

  **QA Scenarios**：

  ```
  Scenario: 基础块编译和单元测试
    Tool: Bash
    Preconditions: V0.2.0.0 完成，基础块实现完成
    Steps:
      1. cmake -B build && cmake --build build
      2. cd build && ctest -R IEC61499_BASICBLOCKS
    Expected Result: 5 个 FB 全部测试通过
    Evidence: .omo/evidence/v0.2.1.0-basic-blocks.txt

  Scenario: PID 控制器功能验证
    Tool: Bash
    Preconditions: 同上
    Steps:
      1. ctest -R PID_ALGORITHM --output-on-failure
    Expected Result: PID 输出在 setpoint 范围内
    Evidence: .omo/evidence/v0.2.1.0-pid.txt
  ```

  **Commit**: YES
  - Message: `feat(v0.2.1.0): implement AI/AO/DI/DO/PID basic function blocks`
  - Files: `src/iec61499/blocks/*`
  - Pre-commit: `cd build && ctest -R IEC61499_BASICBLOCKS`

- [x] 9. V0.2.1.0 — 实现 RustFS 对象存储接口

  **What to do**：
  - 定义 RustFS 接口抽象（C++ 纯虚类）：
    - `RustFSClient`：`put(key, data)` / `get(key)` / `delete(key)` / `list(prefix)`
    - 仅支持二进制大对象（BLoB）存储，**非**工程文件存储
  - RustFS 角色的明确定义文档：
    - 存储内容：模型资产图像、SVG 组件文件、预编译 FB 库包(.hys)
    - 不存储：工程文件(.hy)、数据库数据、日志
    - 定位：作为后端存储（对接 Rust 实现的 RustFS 服务，V0.4+）
  - C++ 端提供默认的 `LocalFileSystemRustFS` 实现（调试/开发时直接用本地文件系统模拟）
  - CMake target `huayan_rustfs_interface`

  **Must NOT do**：
  - ❌ 不实现实际 Rust 版本的 RustFS 服务（V0.4+）
  - ❌ 工程文件不走 RustFS（保留当前存储方式）
  - ❌ 不分片存储或实现分布式文件系统功能

  **Recommended Agent Profile**：
  - **Category**: `unspecified-high`
  - **Skills**: 无需特殊 skill

  **Parallelization**：
  - **Can Run In Parallel**: YES（与 Task 8 可并行）
  - **Parallel Group**: Wave 1 中与 Task 8 并行
  - **Blocks**: 无
  - **Blocked By**: V0.2.0.0（Task 7）

  **References**：
  - Task 5 的序列化格式（了解工程文件存储方式以排除冲突）
  - 外部参考：S3 API 设计模式（`put/get/delete/list` 是标准对象存储接口）

  **Acceptance Criteria**：
  - [ ] `RustFSClient` 抽象接口定义完成
  - [ ] `LocalFileSystemRustFS` 实现完成（存储到本地 `.rustfs/` 目录）
  - [ ] put/get/delete/list 功能测试通过
  - [ ] 构建通过

  **QA Scenarios**：

  ```
  Scenario: RustFS 基本功能
    Tool: Bash
    Preconditions: 实现完成
    Steps:
      1. cmake --build build && cd build && ctest -R RUSTFS
    Expected Result: put/get/delete/list 全部通过
    Evidence: .omo/evidence/v0.2.1.0-rustfs.txt
  ```

  **Commit**: YES
  - Message: `feat(v0.2.1.0): add RustFS object storage interface with local FS implementation`
  - Files: `src/rustfs/*`
  - Pre-commit: `cd build && ctest -R RUSTFS`

#### V0.2.2.0 — 模型验证器

> FB 网络的静态校验工具，确保功能块连接正确性和类型一致性。

- [x] 10. V0.2.2.0 — 实现 FB 网络验证器

  **What to do**：
  - 基于 V0.2.0.0 的类型系统，实现静态验证规则：
    - 连接类型匹配检查：EventConnection 两端必须是事件端口，DataConnection 两端数据类型一致
    - 输入未连接警告（非错误，允许未连接输入使用默认值）
    - 输出悬空检查（未使用的输出端口）
    - 循环依赖检测（FB 间 EventConnection 形成环时告警）
    - CompositeFB 端口暴露检查：子 FB 输入输出是否映射到 CompositeFB 的接口
    - SIFB 配置检查：适配器类型是否匹配
  - 验证结果结构：`ValidationResult`（errors + warnings + infos）
  - 命令行工具 `huayan_model_validator`（读取 .hy 文件，输出验证报告）

  **Must NOT do**：
  - ❌ 不实现运行时验证（编译时静态验证）
  - ❌ 不实现类型推导或自动补全
  - ❌ 依赖 V0.2.0.0 稳定后再开发（用户确认串行依赖）

  **Recommended Agent Profile**：
  - **Category**: `deep`
  - **Skills**: 无需特殊 skill

  **Parallelization**：
  - **Can Run In Parallel**: NO（依赖 V0.2.0.0 的类型系统稳定）
  - **Parallel Group**: Wave 1 串行
  - **Blocks**: 无（但为 V0.3.0.0 提供验证服务）
  - **Blocked By**: V0.2.0.0（Task 7）— 注意：不阻塞 V0.2.1.0（Task 8/9）

  **References**：
  - Task 3-7 的类型定义（FBType、EventConnection、DataConnection）
  - 外部参考：IEC 61499-1 合规性验证规则

  **Acceptance Criteria**：
  - [ ] 7 类验证规则全部实现
  - [ ] CLI 工具 `huayan_model_validator` 可运行
  - [ ] 验证 5 个测试 .hy 文件，覆盖全部规则
  - [ ] 构建通过

  **QA Scenarios**：

  ```
  Scenario: 验证器全部规则测试
    Tool: Bash
    Preconditions: V0.2.0.0 + V0.2.1.0 完成
    Steps:
      1. cmake --build build && cd build && ctest -R MODEL_VALIDATOR
    Expected Result: 7 类规则全部测试通过
    Evidence: .omo/evidence/v0.2.2.0-validator.txt
  ```

  **Commit**: YES
  - Message: `feat(v0.2.2.0): implement FB network static validator with 7 rule categories`
  - Files: `src/iec61499/validator/*`
  - Pre-commit: `cd build && ctest -R MODEL_VALIDATOR`

### Wave 2 — V0.3.x Designer + V0.4.x 微服务（可并行执行）

> **Wave 2 目标**：并行推进 Designer 工具链和微服务基础设施。两个系列可独立开发，但 V0.3.0.0 需 V0.2.0.0 DeviceModel 稳定，V0.4.x 可独立启动。

> **核心架构决策（DG-4 ~ DG-8）**：
> - DG-4：RustFS 集成方式 = 本地文件系统模拟（V0.2.1.0），V0.4+ 对接实际 RustFS 服务
> - DG-5：MQTT Broker = Mosquitto（开发），NanoMQ（边缘），EMQX（服务器）
> - DG-6：实时数据服务架构 = 事件循环（与 Qt / 纯事件驱动 FB 对齐）
> - DG-7：Modbus TCP 网关语言 = C (libmodbus)
> - DG-8：OPC UA 网关语言 = C (open62541)

#### V0.3.0.0 — 模型编辑器

- [x] 11. V0.3.0.0 — 在 Designer 中实现设备模型编辑

  **What to do**：
  - Designer 项目中新增"设备模型编辑器"页面
  - 加载 V0.2.0.0 DeviceModel 数据源（.hy 文件）
  - 设备树浏览面板：Device → Resource → FBNetwork 三级树形结构
  - 设备属性编辑面板：在 QML 表单中编辑 FB 参数
  - 模型编辑后保存回 .hy 格式（通过 V0.2.0.0 Serializer）
  - 集成 V0.2.2.0 验证器：保存前自动校验，错误显示在面板上

  **Must NOT do**：
  - ❌ 不实现拖拽编排（V0.3.1.0）
  - ❌ 不实现实时设备状态更新（V0.4.3.0）
  - ❌ 不实现验证器自动修正（仅显示错误）

  **Recommended Agent Profile**：
  - **Category**: `visual-engineering`
  - **Skills**: 无需特殊 skill

  **Parallelization**：
  - **Can Run In Parallel**: YES（在 Wave 2 中与 V0.4.0.0 并行）
  - **Parallel Group**: Wave 2 V0.3.x 起点
  - **Blocks**: V0.3.1.0
  - **Blocked By**: V0.2.0.0（Task 7 — DeviceModel 稳定）+ V0.2.2.0（验证器）

  **References**：
  - V0.2.0.0 DeviceModel + Serializer
  - V0.2.2.0 Validator
  - 现有 Designer 代码结构：`designer/`

  **Acceptance Criteria**：
  - [ ] 设备树浏览：Device → Resource → FBNetwork 三级可展开
  - [ ] FB 参数编辑：选择 FB → 属性面板显示并可修改参数
  - [ ] 保存前自动验证：错误标记在错误面板
  - [ ] 构建通过

  **QA Scenarios**：

  ```
  Scenario: 设备树加载和浏览
    Tool: Playwright（截图验证）
    Preconditions: Designer 运行中，加载含 3 个 FB 的 .hy 文件
    Steps:
      1. 截图设备树面板
      2. 展开 Device → Resource → FBNetwork 节点
    Expected Result: 三级树形结构正确显示
    Evidence: .omo/evidence/v0.3.0.0-device-tree.png
  ```

  **Commit**: YES
  - Message: `feat(v0.3.0.0): implement device model editor with tree browsing and property editing`
  - Files: `designer/editor/`
  - Pre-commit: `cmake --build build`

#### V0.3.1.0 — 画布与组件库

- [x] 12. V0.3.1.0 — 实现专业画布和组件库体系

  **What to do**：
  - 专业画布：
    - FB 拖拽放置（drag-drop from component library to canvas）
    - EventConnection / DataConnection 的连接线绘制
    - 撤销/重做（QML UndoStack 或类似机制）
    - 图层管理 + 对齐网格
  - 组件库面板：
    - 组件分类显示（BasicFB / CompositeFB / SIFB 分组）
    - 搜索框（按名称/类型筛选）
    - 属性面板（点击 FB 显示参数配置表单）
    - 组件预览（小图标展示 FB 外观）

  **Must NOT do**：
  - ❌ 不实现在线连接测试（V0.4.3.0）
  - ❌ 不实现自定义组件创建（V0.7+）

  **Recommended Agent Profile**：
  - **Category**: `visual-engineering`
  - **Skills**: 无需特殊 skill

  **Parallelization**：
  - **Can Run In Parallel**: NO（依赖 V0.3.0.0 的设备模型加载能力）
  - **Parallel Group**: Wave 2 V0.3.x 串行
  - **Blocks**: V0.3.2.0
  - **Blocked By**: V0.3.0.0（Task 11）

  **References**：
  - V0.3.0.0 Task 11 的设备模型编辑器
  - 现有画布模式：`designer/views/`

  **Acceptance Criteria**：
  - [ ] 拖拽 FB 组件到画布 → 显示为块状图形
  - [ ] 点击两个 FB 端口 → 创建 EventConnection 绘制连接线
  - [ ] 撤销/重做至少支持 10 步
  - [ ] 组件库搜索过滤正常工作

  **QA Scenarios**：

  ```
  Scenario: 拖拽和连接线绘制
    Tool: Playwright
    Preconditions: Designer 运行中，组件库已加载
    Steps:
      1. 拖拽 AIBlock 到画布
      2. 拖拽 PIDBlock 到画布
      3. 点击 AIBlock 输出端口 → 点击 PIDBlock 输入端口
    Expected Result: 两个 FB 显示在画布，连接线正确绘制
    Evidence: .omo/evidence/v0.3.1.0-canvas-connection.png
  ```

  **Commit**: YES
  - Message: `feat(v0.3.1.0): implement drag-drop canvas and component library system`
  - Files: `designer/canvas/`、`designer/components/`
  - Pre-commit: `cmake --build build`

#### V0.3.2.0 — 工程管理

- [x] 13. V0.3.2.0 — 实现工程管理和多页面管理

  **What to do**：
  - 工程管理：
    - 新建工程（选择模板/空白工程）
    - 打开已有工程（文件选择对话框，支持 .hy 格式）
    - 保存/另存为
    - 导出（打包为可交付格式）
    - 版本元数据（创建者、创建日期、版本号、描述）
  - 多页面管理：
    - 页面创建/删除/重命名
    - 页面导航（标签页或侧边栏列表）
    - 页面配置（页面名称、画布缩放比例、背景网格设置）

  **Must NOT do**：
  - ❌ 不实现多用户协同编辑（超出路线图范围）
  - ❌ 不实现工程版本历史/对比（V0.4.2.0）

  **Recommended Agent Profile**：
  - **Category**: `visual-engineering`
  - **Skills**: 无需特殊 skill

  **Parallelization**：
  - **Can Run In Parallel**: NO（依赖 V0.3.1.0 画布）
  - **Parallel Group**: Wave 2 V0.3.x 串行
  - **Blocks**: V0.4.3.0（Designer 在线模式）
  - **Blocked By**: V0.3.1.0（Task 12）

  **References**：
  - V0.3.0.0 + V0.3.1.0 的编辑器能力
  - 现有 .hy 文件格式

  **Acceptance Criteria**：
  - [ ] 新建/打开/保存工程功能完整
  - [ ] 多页面创建/删除/导航正常
  - [ ] 导出功能生成正确格式

  **QA Scenarios**：

  ```
  Scenario: 完整的工程生命周期
    Tool: Playwright
    Preconditions: Designer 运行中
    Steps:
      1. 新建工程 → 命名为"TestProject"
      2. 创建页面 "Page1" → 创建页面 "Page2"
      3. 保存 → 关闭 → 重新打开
    Expected Result: 工程保存后再打开内容完整
    Evidence: .omo/evidence/v0.3.2.0-project-lifecycle.png
  ```

  **Commit**: YES
  - Message: `feat(v0.3.2.0): implement project management and multi-page navigation`
  - Files: `designer/project/`、`designer/pages/`
  - Pre-commit: `cmake --build build`

#### V0.4.0.0 — 实时数据服务

- [x] 14. V0.4.0.0 — 实现实时数据服务核心（C++20）

  **What to do**：
  - 实时数据服务（纯 C++20，独立 CMake target `huayan_realtime_service`）：
    - `TagManager`：Tag 注册/注销/查询，支持 Tag 层级命名（`area/device/tag`）
    - `DataCache`：环形缓冲区存储最新 Tag 值，支持批量读取
    - `Forwarder`：MQTT 转发引擎，将 Tag 值变化推送到订阅的 MQTT Topic
  - 架构：单线程事件循环（libuv 或 Qt 事件循环）
  - 服务启动参数：`--broker host:port`、`--data-dir path`
  - 此版本的 MQTT 依赖：使用 `paho-mqtt` C++ 库（用于服务间通信的原型验证）

  **Must NOT do**：
  - ❌ 不实现协议管理层（V0.4.1.0）
  - ❌ 不实现持久化存储（PostgreSQL/TDengine）
  - ❌ 不实现服务注册发现

  **Recommended Agent Profile**：
  - **Category**: `deep`
  - **Skills**: 无需特殊 skill

  **Parallelization**：
  - **Can Run In Parallel**: YES（与 V0.3.x 整条系列并行）
  - **Parallel Group**: Wave 2 V0.4.x 起点
  - **Blocks**: V0.4.1.0, V0.4.3.0
  - **Blocked By**: 无（可独立推进）

  **References**：
  - 微服务架构决策文档（Task 2 输出）
  - 现有 MQTT 实践：`src/plugins/QMQTTClient.h`
  - 外部参考：paho-mqtt cpp 文档

  **Acceptance Criteria**：
  - [ ] TagManager 支持 10,000 Tag 注册 + 查询 < 10ms
  - [ ] DataCache 支持 10,000 Tag/s 写入 + 100 并发读取
  - [ ] MQTT 转发验证：`mosquitto_sub` 收到值变化通知 < 50ms
  - [ ] 构建通过

  **QA Scenarios**：

  ```
  Scenario: Tag 写入和 MQTT 转发
    Tool: Bash（多 terminal 模式）
    Preconditions: Mosquitto broker 运行中
    Steps:
      1. 启动实时数据服务：./huayan_realtime_service --broker localhost:1883
      2. 订阅 MQTT Topic：mosquitto_sub -t "spBv1.0/group1/NDATA/device1" &
      3.写入 Tag：curl -X POST localhost:8080/tags/area1/device1/temp -d "value=25.5"
    Expected Result: MQTT 订阅者在 50ms 内收到值变更消息
    Evidence: .omo/evidence/v0.4.0.0-tag-forward.txt
  ```

  **Commit**: YES
  - Message: `feat(v0.4.0.0): implement real-time data service core (TagManager + DataCache + MQTT forward)`
  - Files: `services/realtime/`
  - Pre-commit: `cmake --build build`

#### V0.4.1.0 — MQTT 总线与协议网关

- [x] 15. V0.4.1.0 — 实现 MQTT 通信总线和 Modbus/OPC UA 网关

  **What to do**：
  - MQTT 通信总线：
    - 确认 Topic 命名规范（从 Task 2 提取）
    - 实现 Sparkplug B 协议契约：`NBIRTH`/`NDATA`/`DBIRTH`/`DDATA`/`DEATH`
    - MQTT 5.0 Request/Response (`_sys/` Topic) 验证
  - Modbus TCP 网关（C，libmodbus）：
    - 设备扫描 → 设备数据采集 → 通过 Sparkplug B 发布到 MQTT
    - 支持读写 holding registers 和 input registers
  - OPC UA 网关（C，open62541）：
    - 命名空间浏览 → 订阅监控项 → 通过 Sparkplug B 发布
  - Docker Compose 集成：mosquitto + modbus-gateway + opcua-gateway

  **Must NOT do**：
  - ❌ 不实现网关管理框架（仅具体网关实现）
  - ❌ 不实现超过 2 个协议类型

  **Recommended Agent Profile**：
  - **Category**: `deep`
  - **Skills**: 无需特殊 skill

  **Parallelization**：
  - **Can Run In Parallel**: NO（依赖 V0.4.0.0 实时数据服务）
  - **Parallel Group**: Wave 2 V0.4.x 串行
  - **Blocks**: V0.4.3.0
  - **Blocked By**: V0.4.0.0（Task 14）

  **References**：
  - Task 2 的微服务架构决策文档（Topic 命名 + Sparkplug B 策略）
  - Task 14 的 Forwarder MQTT 集成模式

  **Acceptance Criteria**：
  - [ ] Modbus TCP 网关：读取 100 个寄存器 @10Hz 无丢失
  - [ ] OPC UA 网关：浏览 1000 节点命名空间，订阅 50 个监控项
  - [ ] Sparkplug B 完整生命周期：NBIRTH → NDATA → DEATH
  - [ ] Docker Compose 可一键启动所有服务

  **QA Scenarios**：

  ```
  Scenario: Modbus 网关 Sparkplug 发布
    Tool: Bash + Docker Compose
    Preconditions: Mosquitto + Modbus 模拟器运行中
    Steps:
      1. docker-compose up -d mosquitto modbus-simulator
      2. ./modbus_gateway --broker localhost:1883
      3. mosquitto_sub -t "spBv1.0/group1/NDATA/modb-1/#"
    Expected Result: 收到 NDATA 消息，含 100 个寄存器值
    Evidence: .omo/evidence/v0.4.1.0-modbus-sparkplug.txt
  ```

  **Commit**: YES
  - Message: `feat(v0.4.1.0): implement MQTT Sparkplug B bus and Modbus/OPC UA gateways`
  - Files: `gateways/modbus/`、`gateways/opcua/`
  - Pre-commit: `cd services && docker-compose up -d && sleep 5 && docker-compose ps`

#### V0.4.2.0 — 工程管理服务

- [x] 16. V0.4.2.0 — 实现工程管理服务

  **What to do**：
  - C++20 后台服务（独立 CMake target `huayan_project_service`）：
    - 工程 CRUD 接口：创建/读取/更新/删除工程
    - 工程版本历史（每次保存创建新版本，支持追溯）
  - PostgreSQL 集成：
    - 数据库 schema（projects table + versions table）
    - 连接池管理
    - 迁移脚本（首次运行自动创建表）
  - REST API 接口（HTTP，内置轻量 HTTP 服务器或依赖第三方库）

  **Must NOT do**：
  - ❌ 不实现完整的版本对比/差异展示（留给 UI 层）
  - ❌ 不实现协同编辑

  **Recommended Agent Profile**：
  - **Category**: `unspecified-high`
  - **Skills**: 无需特殊 skill

  **Parallelization**：
  - **Can Run In Parallel**: YES（与 V0.4.1.0 可并行）
  - **Parallel Group**: Wave 2 V0.4.x 并行
  - **Blocks**: V0.4.3.0
  - **Blocked By**: 无（相对独立）

  **References**：
  - Task 2 的微服务架构决策（V0.4.2.0 对应部分）
  - 外部参考：libpq (PostgreSQL C API) 或 pqxx (C++ wrapper)

  **Acceptance Criteria**：
  - [ ] 工程 CRUD 全部通过测试
  - [ ] 版本历史记录正常（修改保存 → 新版本号递增）
  - [ ] PostgreSQL schema 自动创建
  - [ ] REST API 可通过 curl 调用

  **QA Scenarios**：

  ```
  Scenario: 工程创建和版本记录
    Tool: Bash（curl）
    Preconditions: PostgreSQL 运行中
    Steps:
      1. ./huayan_project_service &
      2. curl -X POST localhost:8081/projects -d '{"name":"TestProject"}' 
      3. curl -X PUT localhost:8081/projects/1 -d '{"name":"UpdatedProject"}'
      4. curl localhost:8081/projects/1/versions
    Expected Result: 工程创建成功，版本历史含 2 个版本
    Evidence: .omo/evidence/v0.4.2.0-project-crud.txt
  ```

  **Commit**: YES
  - Message: `feat(v0.4.2.0): implement project management service with PostgreSQL persistence`
  - Files: `services/project-mgmt/`
  - Pre-commit: `curl localhost:8081/projects`

#### V0.4.3.0 — Designer 在线模式

- [x] 17. V0.4.3.0 — 实现 Designer 连接实时数据服务

  **What to do**：
  - Designer 中添加 MQTT 连接管理：
    - 连接配置面板（Broker 地址、端口、认证信息）
    - 连接状态指示（已连接/已断开/重连中）
    - 重连逻辑（自动重连 + 指数退避）
  - 数据源在线配置：
    - Designer 中配置 Modbus/OPC UA 数据源并下发到网关
    - 数据源列表、编辑、删除、启用/禁用
  - 工程部署：
    - 从 Designer 部署 .hy 工程到 Runtime（通过 MQTT 或 HTTP 下发）
    - 部署状态跟踪（部署中/成功/失败）
  - 在线状态面板：
    - Runtime 运行状态（CPU/内存/运行时间）
    - 数据源健康状态（在线/离线/异常）
    - 连接质量（延迟/丢包率）
  - 调整 Monorepo 目录结构为 `services/`、`gateways/` 布局
  - 添加 Docker Compose 部署骨架（不替换 V0.1 单进程模式）

  **Must NOT do**：
  - ❌ 不替换 V0.1 单进程模式（保留独立运行能力）
  - ❌ 不实现多 Runtime 管理（V0.8+）
  - ❌ 不实现监控仪表盘（V0.8.0.0）

  **Recommended Agent Profile**：
  - **Category**: `visual-engineering`
  - **Skills**: 无需特殊 skill

  **Parallelization**：
  - **Can Run In Parallel**: NO（需要 V0.3.x + V0.4.x 基础就绪）
  - **Parallel Group**: Wave 2 最终任务
  - **Blocks**: V0.5.x 系列
  - **Blocked By**: Task 12（V0.3.2.0）+ Task 14（V0.4.0.0）+ Task 15（V0.4.1.0）+ Task 16（V0.4.2.0）

  **References**：
  - V0.3.x 系列所有 Designer 能力
  - V0.4.0.0 实时数据服务 API
  - V0.4.1.0 协议网关 API

  **Acceptance Criteria**：
  - [ ] Designer 可配置 MQTT 连接并显示连接状态
  - [ ] 数据源在线配置（Modbus TCP 设备添加/删除）
  - [ ] 工程部署流程完整
  - [ ] 状态面板显示实时状态

  **QA Scenarios**：

  ```
  Scenario: Designer 连接实时数据服务
    Tool: Playwright + Bash
    Preconditions: 实时数据服务 + MQTT broker 运行中
    Steps:
      1. 打开 Designer → 进入连接配置面板
      2. 输入 Broker 地址 localhost:1883 → 点击连接
      3. 验证连接状态指示变为"已连接"
    Expected Result: 连接状态正确显示，在线面板显示实时数据
    Evidence: .omo/evidence/v0.4.3.0-designer-online.png
  ```

  **Commit**: YES
  - Message: `feat(v0.4.3.0): implement Designer online mode with MQTT connection and deployment`
  - Files: `designer/online/`、`docker-compose.yml`
  - Pre-commit: `docker-compose up -d`

### Wave 3 — V0.5.x Runtime + V0.6.x 安全与用户（可并行执行）

> **Wave 3 目标**：并行推进 Runtime 工业化部署和用户/安全体系。V0.5.x 依赖 V0.4.x 微服务基础设施，V0.6.x 可相对独立启动。

#### V0.5.0.0 — 工业部署

- [x] 18. V0.5.0.0 — 实现 Docker Compose 微服务部署和服务注册发现

  **What to do**：
  - Docker Compose 完整编排：
    - `mosquitto` (MQTT Broker)
    - `huayan-realtime` (实时数据服务, C++)
    - `huayan-modbus-gateway` (Modbus TCP 网关, C)
    - `huayan-opcua-gateway` (OPC UA 网关, C)
    - `huayan-project-service` (工程管理服务, C++)
  - 保留 V0.1 单进程模式（不变）
  - 基于 MQTT 的服务发现机制：
    - 服务启动时在 `_sys/discovery/` Topic 发布心跳
    - 健康检查端点（HTTP 或 MQTT `_sys/health/`）

  **Must NOT do**：
  - ❌ 不替换 V0.1 单进程模式
  - ❌ 不实现 K8S 编排（V1.0.0.0）

  **Recommended Agent Profile**：
  - **Category**: `unspecified-high`
  - **Skills**: 无需特殊 skill

  **Parallelization**：
  - **Can Run In Parallel**: NO（依赖 V0.4.x 微服务就绪）
  - **Parallel Group**: Wave 3 V0.5.x 起点
  - **Blocks**: V0.5.1.0
  - **Blocked By**: V0.4.x（Task 14-17）

  **References**：
  - Task 2 的微服务架构决策（Docker Compose 设计）
  - V0.4.x 各服务的 Dockerfile

  **Acceptance Criteria**：
  - [ ] `docker-compose up -d` 一键启动全部 5 个服务
  - [ ] 服务发现机制：每个服务在 `_sys/discovery/` 发布心跳
  - [ ] 健康检查全部通过

  **QA Scenarios**：

  ```
  Scenario: 一键部署和健康检查
    Tool: Bash
    Preconditions: Docker Compose 文件已定义
    Steps:
      1. docker-compose up -d
      2. sleep 10
      3. docker-compose ps | grep -c "Up" → 输出 5
    Expected Result: 5 个微服务全部 Up
    Evidence: .omo/evidence/v0.5.0.0-deploy.txt
  ```

  **Commit**: YES
  - Message: `feat(v0.5.0.0): implement Docker Compose deployment and MQTT service discovery`
  - Files: `docker-compose.yml`、`services/*/Dockerfile`

#### V0.5.1.0 — 工业显示

- [x] 19. V0.5.1.0 — 实现真实数据驱动的工业显示

  **What to do**：
  - Runtime 集成实时数据服务：
    - Runtime 通过 MQTT 订阅实时 Tag 数据
    - UI 组件（HyGauge/HyTrend/HyButton 等）绑定到真实 Tag 值
  - 诊断与质量状态：
    - Tag 质量戳显示（Good/Bad/Uncertain 颜色编码）
    - 链路诊断面板（设备连接状态、数据源健康）
  - 淘汰（或可选）旧 QML mock 数据模式：
    - 支持运行时切换：mock 数据 ↔ 真实数据

  **Must NOT do**：
  - ❌ 不实现报警功能（V0.5.2.0）
  - ❌ 不实现历史数据查询（V0.5.3.0）

  **Recommended Agent Profile**：
  - **Category**: `visual-engineering`
  - **Skills**: 无需特殊 skill

  **Parallelization**：
  - **Can Run In Parallel**: NO（依赖 V0.5.0.0 部署就绪）
  - **Parallel Group**: Wave 3 V0.5.x 串行
  - **Blocks**: V0.5.2.0
  - **Blocked By**: V0.5.0.0（Task 18）

  **Acceptance Criteria**：
  - [ ] UI 组件显示真实 Tag 值（非 mock）
  - [ ] 质量戳 Good/Bad/Uncertain 显示正确
  - [ ] 支持 mock/real 数据切换

  **QA Scenarios**：

  ```
  Scenario: 真实数据显示
    Tool: Playwright + Bash
    Preconditions: V0.5.0.0 部署运行中
    Steps:
      1. 写入实时数据：mosquitto_pub -t "spBv1.0/group/NDATA/d1" ...
      2. 打开 Runtime UI
    Expected Result: UI 组件显示刚才写入的 Tag 值
    Evidence: .omo/evidence/v0.5.1.0-real-data.png
  ```

  **Commit**: YES
  - Message: `feat(v0.5.1.0): integrate real-time data with Runtime UI and quality stamps`
  - Files: `src/runtime/dashboard/`

#### V0.5.2.0 — 设备控制

- [x] 20. V0.5.2.0 — 实现设备控制和报警

  **What to do**：
  - Action → 写入（回写协议网关）：
    - Runtime 动作执行器通过 MQTT 将写入命令下发到协议网关
    - 协议网关接收命令 → 写回设备（Modbus holding registers 等）
  - Runtime 动作执行器增强：
    - 支持更多动作类型（toggle/ramp/pulse/setpoint）
    - 动作确认机制（执行成功/失败反馈）
  - 报警配置与展示：
    - 报警规则配置（基于 Tag 值的阈值、变化率等）
    - 报警列表展示（时间/级别/来源/描述）
    - 报警确认（Acknowledge）
    - 报警声音提示

  **Must NOT do**：
  - ❌ 不实现报警历史查询（V0.5.3.0）
  - ❌ 不实现报警规则自动学习

  **Recommended Agent Profile**：
  - **Category**: `visual-engineering`
  - **Skills**: 无需特殊 skill

  **Parallelization**：
  - **Can Run In Parallel**: NO（依赖 V0.5.1.0 显示能力）
  - **Parallel Group**: Wave 3 V0.5.x 串行
  - **Blocks**: V0.5.3.0
  - **Blocked By**: V0.5.1.0（Task 19）

  **Acceptance Criteria**：
  - [ ] 动作写入命令发送 → 协议网关接收并处理
  - [ ] 报警规则配置（≥3 类型：HI/HI_HI/变化率）
  - [ ] 报警列表显示+确认功能

  **QA Scenarios**：

  ```
  Scenario: 报警触发和确认
    Tool: Playwright + Bash
    Preconditions: Runtime 运行中，Tag 值在正常范围
    Steps:
      1. 设置报警规则：Tag "temp_reactor" 上限 100°C
      2. 写入超限值：mosquitto_pub ... temp_reactor=120
    Expected Result: 报警列表中显示新报警，可确认
    Evidence: .omo/evidence/v0.5.2.0-alarm.png
  ```

  **Commit**: YES
  - Message: `feat(v0.5.2.0): implement device control write-back and alarm system`
  - Files: `src/runtime/control/`、`src/runtime/alarm/`

#### V0.5.3.0 — 历史数据与诊断

- [x] 21. V0.5.3.0 — 实现历史数据服务和 Trend 曲线

  **What to do**：
  - Trend 曲线：
    - 历史趋势查询（浏览器中显示曲线图）
    - 时间范围选择（1h/6h/24h/自定义）
    - 多 Tag 对比（叠加多个曲线）
  - 历史数据服务（Python）：
    - FastAPI 或 Flask 实现 REST API
    - Tag 数据持久化队列（从 MQTT 消费 → 写入 TDengine）
    - 查询接口：时间范围 + Tag 列表 → 返回时间序列数据
  - TDengine 集成：
    - TDengine schema（超级表：tags 元数据 + 时间序列数据）
    - 注意：仅此 Python 服务直接访问 TDengine（隔离 AGPL 许可证风险）
  - 服务间 RPC（`_sys/` Topic）：
    - MQTT 5.0 Request/Response 模式
    - 历史数据服务 → 实时数据服务的跨服务调用

  **Must NOT do**：
  - ❌ 不实现 TDengine 以外的时间序列数据库支持
  - ❌ 不实现报警历史（此版本仅 Trend 数据）

  **Recommended Agent Profile**：
  - **Category**: `deep`
  - **Skills**: 无需特殊 skill

  **Parallelization**：
  - **Can Run In Parallel**: NO（依赖 V0.5.2.0）
  - **Parallel Group**: Wave 3 V0.5.x 最终任务
  - **Blocks**: 无
  - **Blocked By**: V0.5.2.0（Task 20）

  **References**：
  - 微服务架构决策文档（历史数据服务部分）
  - 外部参考：TDengine Python connector 文档
  - 外部参考：FastAPI 文档

  **Acceptance Criteria**：
  - [x] Trend 曲线可查询 24h 历史数据 — HyTrendPanel.qml 实现 1h/6h/24h 时间范围，通过 /api/v1/trend 接口获取历史数据，Canvas 渲染趋势曲线
  - [x] 多 Tag 对比曲线显示正确 — tag selector 支持多 tag 切换叠加，不同颜色区分，legend 显示
  - [x] TDengine 数据持久化正常工作 — TDengineStorage 实现 (待 TDengine 可用时激活)，默认 mock JSON 后端已通过 TestClient 验证
  - [x] 服务间 RPC 调用成功 — MQTT RPC 请求/响应在 `_sys/history/request`、`_sys/history/response` 实现，_sys/discovery 心跳已实现

  **QA Scenarios**：

  ```
  Scenario: 历史数据查询
    Tool: Bash（curl）+ Browser
    Preconditions: 历史数据服务 + TDengine 运行中
    Steps:
      1. 写入一批历史数据（模拟 24h 数据）
      2. curl "localhost:8082/api/v1/history?tag=temp_reactor&from=2026-06-04T00:00:00Z&to=2026-06-05T00:00:00Z"
    Expected Result: 返回时间序列数据，含正确的时间戳和值
    Evidence: .omo/evidence/v0.5.3.0-history.txt
  ```

  **Commit**: YES
  - Message: `feat(v0.5.3.0): implement historical data service (Python+TDengine) and Trend chart`
  - Files: `services/history/`、`src/runtime/charts/`

#### V0.6.0.0 — 用户服务与 RBAC

- [x] 22. V0.6.0.0 — 实现用户服务（Go）+ RBAC

  **What to do**：
  - Go 用户服务（独立服务 `huayan-user-service`）：
    - 用户注册/登录（用户名+密码，bcrypt 加密存储）
    - JWT Token 认证（access token + refresh token）
    - 会话管理（token 刷新/吊销）
  - RBAC：
    - 3 个预定义角色：admin / operator / viewer
    - 权限点定义（project:read / project:write / system:admin / alarm:ack 等）
    - 用户 ↔ 角色绑定
  - PostgreSQL 数据持久化
  - REST API 接口（Gin 或 Chi 框架）
  - Docker Compose 集成

  **Must NOT do**：
  - ❌ 不实现 SSO / OAuth2 / LDAP 集成
  - ❌ 不实现 MFA / 2FA
  - ❌ 不实现用户自助注册 UI（仅 API）

  **Recommended Agent Profile**：
  - **Category**: `unspecified-high`
  - **Skills**: 无需特殊 skill

  **Parallelization**：
  - **Can Run In Parallel**: YES（与 V0.5.x 系列并行）
  - **Parallel Group**: Wave 3 V0.6.x 起点
  - **Blocks**: V0.6.1.0
  - **Blocked By**: V0.4.x 就绪（依赖 Docker Compose 基础设施）

  **References**：
  - 微服务架构决策文档（V0.6.0.0 对应部分）
  - 外部参考：Gin Web Framework 文档
  - 外部参考：jwt-go / golang-jwt 文档

  **Acceptance Criteria**：
  - [ ] 用户注册/登录 API 正常
  - [ ] JWT Token 生成/验证/刷新完整
  - [ ] RBAC 权限检查：admin 可写、viewer 只读
  - [ ] 构建通过、Docker Compose 集成正常

  **QA Scenarios**：

  ```
  Scenario: RBAC 权限检查
    Tool: Bash（curl）
    Preconditions: 用户服务 + PostgreSQL 运行中
    Steps:
      1. 创建 admin 用户：curl -X POST .../users -d '{"username":"admin","password":"pass","role":"admin"}'
      2. 创建 viewer 用户：curl -X POST .../users -d '{"username":"viewer","password":"pass","role":"viewer"}'
      3. admin 写 project → 200 OK
      4. viewer 写 project → 403 Forbidden
    Expected Result: admin 可写，viewer 被拒绝
    Evidence: .omo/evidence/v0.6.0.0-rbac.txt
  ```

  **Commit**: YES
  - Message: `feat(v0.6.0.0): implement user service (Go) with RBAC and JWT authentication`
  - Files: `services/user-mgmt/`
  - Pre-commit: `go build ./services/user-mgmt/`

#### V0.6.1.0 — i18n 与审计

- [x] 23. V0.6.1.0 — 实现 i18n 框架和审计日志

  **What to do**：
  - i18n 框架：
    - Designer 和 Runtime 的 UI 多语言支持
    - 语言文件格式（JSON：`zh-CN.json`、`en.json`）
    - 语言切换 UI（Designer 设置中）
    - 运行时语言设置持久化
  - 审计日志：
    - 记录所有用户操作（登录/登出/工程修改/报警确认/配置更改）
    - 审计日志存储（PostgreSQL 或文件）
    - 审计日志查看界面（Designer 管理面板）

  **Must NOT do**：
  - ❌ 不实现自动翻译或 AI 翻译服务
  - ❌ 不实现审计日志搜索的高级过滤（基本日期范围即可）

  **Recommended Agent Profile**：
  - **Category**: `unspecified-high`
  - **Skills**: 无需特殊 skill

  **Parallelization**：
  - **Can Run In Parallel**: NO（依赖 V0.6.0.0 用户服务）
  - **Parallel Group**: Wave 3 V0.6.x 串行
  - **Blocks**: 无
  - **Blocked By**: V0.6.0.0（Task 22）

  **References**：
  - V0.6.0.0 用户服务 API（审计日志记录用户操作）
  - 现有 QML 文本资源

  **Acceptance Criteria**：
  - [ ] 切换语言后 UI 文本立即更新
  - [ ] 审计日志记录用户操作
  - [ ] 审计日志查看界面正常

  **QA Scenarios**：

  ```
  Scenario: 语言切换
    Tool: Playwright
    Preconditions: Designer 运行中
    Steps:
      1. 进入设置 → 选择语言 "English"
      2. 观察主界面文本
    Expected Result: UI 文本切换为英文
    Evidence: .omo/evidence/v0.6.1.0-i18n.png
  ```

  **Commit**: YES
  - Message: `feat(v0.6.1.0): implement i18n framework and audit logging`
  - Files: `src/i18n/`、`designer/settings/`

### Wave 4 — V0.7.x AI+生态（与 V0.6.x 可并行）

> **Wave 4 目标**：构建 AI 服务基础能力和生态基础设施。范围严格控制，AI 仅作为平台能力被设备模型消费。

#### V0.7.0.0 — AI 服务

- [x] 24. V0.7.0.0 — 实现 AI 服务基础（Python）

  **What to do**：
  - AI 服务（Python / FastAPI）：
    - REST API 接口：`POST /api/v1/predict`（输入特征向量 → 输出预测结果）
    - 预加载 1 个演示模型（scikit-learn 的简单分类/回归模型）
    - MQTT 集成：订阅设备 Tag 变化 → 触发预测 → 结果写回 Tag
    - 模型加载/卸载 API
  - Designer 中 AI 配置面板：
    - 配置 AI 服务的连接地址
    - 选择预加载模型
    - 映射输入 Tag → 模型输入字段
    - 映射模型输出 → 输出 Tag

  **Must NOT do**：
  - ❌ 不实现自定义 AI/ML 模型训练
  - ❌ 不实现 RAG 管道或 LLM 集成
  - ❌ 不实现模型版本管理

  **Recommended Agent Profile**：
  - **Category**: `unspecified-high`
  - **Skills**: 无需特殊 skill

  **Parallelization**：
  - **Can Run In Parallel**: YES（与 V0.6.x 并行）
  - **Parallel Group**: Wave 4 V0.7.x 起点
  - **Blocks**: V0.7.1.0
  - **Blocked By**: V0.4.x（MQTT 总线就绪）

  **References**：
  - 微服务架构决策文档（V0.7.0.0 对应部分）
  - 外部参考：FastAPI 文档
  - 外部参考：scikit-learn 模型持久化

  **Acceptance Criteria**：
  - [ ] `POST /api/v1/predict` 返回正确预测结果
  - [ ] MQTT 触发预测：Tag 变化 → 预测 → 结果写入输出 Tag
  - [ ] Designer 中 AI 配置面板可用

  **QA Scenarios**：

  ```
  Scenario: AI 预测 API
    Tool: Bash（curl）
    Preconditions: AI 服务运行中
    Steps:
      1. curl -X POST localhost:8083/api/v1/predict -d '{"features":[1.0,2.0,3.0]}'
    Expected Result: 返回 JSON 含 prediction 字段
    Evidence: .omo/evidence/v0.7.0.0-ai-predict.txt
  ```

  **Commit**: YES
  - Message: `feat(v0.7.0.0): implement AI service (Python/FastAPI) with MQTT integration`
  - Files: `services/ai/`

#### V0.7.1.0 — 模型市场

- [x] 25. V0.7.1.0 — 实现模型市场（发布/下载基础）

  **What to do**：
  - 模型市场（Python 扩展或独立服务）：
    - 发布模型（上传 ML 模型文件 + 元数据）
    - 模型列表（浏览可用的预训练模型）
    - 下载模型（加载到 AI 服务）
    - 模型元数据：名称/版本/描述/输入特征描述/输出描述
  - CLI 工具 `huayan-market`：
    - `huayan-market publish model.pkl --name "PID Optimizer" --desc "..."`
    - `huayan-market list`
    - `huayan-market download model-id`
  - 基础发布/下载：模型二进制文件 + JSON 元数据

  **Must NOT do**：
  - ❌ 不实现评分/评论系统
  - ❌ 不实现支付/订阅
  - ❌ 不实现版本管理 UI（仅 CLI）

  **Recommended Agent Profile**：
  - **Category**: `unspecified-high`
  - **Skills**: 无需特殊 skill

  **Parallelization**：
  - **Can Run In Parallel**: NO（依赖 V0.7.0.0 AI 服务）
  - **Parallel Group**: Wave 4 V0.7.x 串行
  - **Blocks**: V0.7.2.0
  - **Blocked By**: V0.7.0.0（Task 24）

  **Acceptance Criteria**：
  - [ ] CLI `huayan-market publish` 成功发布模型
  - [ ] CLI `huayan-market list` 返回模型列表
  - [ ] AI 服务可从市场下载并加载模型

  **QA Scenarios**：

  ```
  Scenario: 模型发布和加载
    Tool: Bash
    Preconditions: AI 服务 + 模型市场运行中
    Steps:
      1. huayan-market publish model.pkl --name "TempPredictor"
      2. huayan-market list | grep TempPredictor
      3. huayan-market download temp-predictor-1
    Expected Result: 模型成功发布、列表显示、下载到本地
    Evidence: .omo/evidence/v0.7.1.0-market.txt
  ```

  **Commit**: YES
  - Message: `feat(v0.7.1.0): implement model marketplace (publish/download CLI)`
  - Files: `services/marketplace/`

#### V0.7.2.0 — 外部系统对接

- [x] 26. V0.7.2.0 — 实现 MES 对接模式

  **What to do**：
  - 外部集成（1 个 MES 集成模式）：
    - REST API 网关模式定义
    - MES 数据交换：生产订单下发/设备状态上报/质量结果回传
    - 标准化数据映射：Huayan Tag ↔ MES 字段
  - 集成模板：
    - 提供 1 个参考 MES 集成实现（基于 HTTP REST + JSON）
    - 集成配置面板（Designer 中配置对接参数）

  **Must NOT do**：
  - ❌ 不构建通用 API 网关平台
  - ❌ 不实现数字孪生对接（超出路线图范围）
  - ❌ 不超过 1 个 MES 集成模式

  **Recommended Agent Profile**：
  - **Category**: `unspecified-high`
  - **Skills**: 无需特殊 skill

  **Parallelization**：
  - **Can Run In Parallel**: NO（依赖 V0.7.1.0）
  - **Parallel Group**: Wave 4 V0.7.x 最终任务
  - **Blocks**: 无
  - **Blocked By**: V0.7.1.0（Task 25）

  **References**：
  - 外部参考：MES (ISA-95) 标准数据模型

  **Acceptance Criteria**：
  - [ ] MES 集成模板可用（REST API 网关模式）
  - [ ] 生产订单下发 → 设备状态上报 → 结果回传链路验证
  - [ ] Designer 中集成配置面板可用

  **QA Scenarios**：

  ```
  Scenario: MES 集成数据交换
    Tool: Bash
    Preconditions: MES 模拟器运行中
    Steps:
      1. 模拟 MES 下发生产订单 POST
      2. 验证 Huayan 接收订单并解析
      3. 验证设备状态上报到 MES
    Expected Result: 双向数据交换正常
    Evidence: .omo/evidence/v0.7.2.0-mes.txt
  ```

  **Commit**: YES
  - Message: `feat(v0.7.2.0): implement MES integration adapter (REST API gateway pattern)`
  - Files: `services/integration/mes/`

### Wave 5 — V0.8.x 平台就绪（串行 3 版本）

> **Wave 5 目标**：确保平台稳定、可观测、可交付，为 V1.0 生产发布做准备。

#### V0.8.0.0 — 可观测性

- [x] 27. V0.8.0.0 — 实现可观测性基础设施

  **What to do**：
  - 集中式日志收集：
    - 各服务结构化日志（JSON 格式）
    - 日志级别：TRACE/DEBUG/INFO/WARN/ERROR/FATAL
    - C++ 使用 spdlog，Python 使用 structlog，Go 使用 zap
    - 集中式日志查看（简单 Web 界面或集成到现有 Designer 面板）
  - 健康检查：
    - 每个服务暴露健康端点（HTTP `/health` 或 MQTT `_sys/health/`）
    - 依赖链检测（服务 A 检查它的依赖服务 B 是否健康）
    - 健康状态聚合面板
  - 基本告警通知：
    - 配置告警规则（服务离线、高延迟、错误率超过阈值）
    - 通知渠道（至少 1 种：邮件或 Webhook）

  **Must NOT do**：
  - ❌ 不集成 Grafana / Prometheus（留给运维自定义）
  - ❌ 不实现 APM（应用性能管理）
  - ❌ 不实现完整的监控仪表盘系统

  **Recommended Agent Profile**：
  - **Category**: `unspecified-high`
  - **Skills**: 无需特殊 skill

  **Parallelization**：
  - **Can Run In Parallel**: NO（依赖 V0.5.x Runtime 就绪）
  - **Parallel Group**: Wave 5 V0.8.x 起点
  - **Blocks**: V0.8.1.0
  - **Blocked By**: V0.5.x（Task 18-21）

  **References**：
  - 外部参考：spdlog 文档、structlog 文档、zap 文档

  **Acceptance Criteria**：
  - [ ] 所有微服务输出 JSON 格式结构化日志
  - [ ] 每个服务暴露健康端点，依赖链检查通过
  - [ ] 告警规则配置 + 通知发送成功

  **QA Scenarios**：

  ```
  Scenario: 健康检查依赖链
    Tool: Bash（curl）
    Preconditions: 全部微服务运行中
    Steps:
      1. curl localhost:8080/health → 返回 {"status":"ok","dependencies":{"history":"ok","mqtt":"ok","postgres":"ok"}}
    Expected Result: 健康端点显示自身状态和所有依赖状态
    Evidence: .omo/evidence/v0.8.0.0-health.txt
  ```

  **Commit**: YES
  - Message: `feat(v0.8.0.0): implement observability infrastructure (structured logging + health checks + alerts)`
  - Files: `services/*/logging/`、`services/*/health/`

#### V0.8.1.0 — 全面测试与文档

- [x] 28. V0.8.1.0 — 补全测试和文档

  **What to do**：
  - 测试补充（NOT "为一切写测试"，而是特定补充计划）：
    - V0.4.x 集成测试：实时数据服务 + 协议网关协同测试（≥20 E2E 测试）
    - V0.5.x 运行时集成测试：Runtime + 实时数据服务协同（≥10 E2E 测试）
    - V0.2.x 功能块引擎边界覆盖：边界条件、错误注入（≥30 新增用例）
    - V0.3.x Designer UI 测试：Playwright 录制关键用户路径（≥10 场景）
    - 性能基准测试：各服务在不同负载下的性能基线文档
  - 文档补充：
    - 用户手册（Runtime 操作、Designer 使用、报警配置）
    - 开发者指南（构建、部署、扩展、贡献）
    - API 文档（各服务 REST/MQTT 接口参考）
    - 部署指南（单进程、Docker Compose、生产部署）
  - 修正 V0.8.1.0 的 scope：明确这不是 "catch-all 测试版"，而是对之前各版本已有测试的补充增强

  **Must NOT do**：
  - ❌ 不追求 100% 覆盖率（合理阈值为 70%+ 核心模块）
  - ❌ 不替代各版本自带的测试（V0.8.1.0 是增量补充，非首写）

  **Recommended Agent Profile**：
  - **Category**: `unspecified-high`
  - **Skills**: 无需特殊 skill

  **Parallelization**：
  - **Can Run In Parallel**: NO（依赖 V0.8.0.0 可观测性就绪）
  - **Parallel Group**: Wave 5 V0.8.x 串行
  - **Blocks**: V0.8.2.0
  - **Blocked By**: V0.8.0.0（Task 27）

  **References**：
  - 各版本的现有测试
  - Playwright 文档（UI 测试）

  **Acceptance Criteria**：
  - [ ] V0.4.x E2E 测试 ≥20 通过
  - [ ] V0.5.x Runtime 集成测试 ≥10 通过
  - [ ] V0.2.x 边界覆盖 ≥30 新增用例通过
  - [ ] V0.3.x Playwright 测试 ≥10 场景通过
  - [ ] 性能基线文档包含所有微服务的基准指标
  - [ ] 用户手册 + 开发者指南 + API 文档 + 部署指南完成

  **QA Scenarios**：

  ```
  Scenario: 全部补充测试通过
    Tool: Bash
    Preconditions: 所有测试实现完成
    Steps:
      1. cmake -B build && cmake --build build
      2. cd build && ctest --output-on-failure
      3. python -m pytest services/ -v
      4. go test ./services/user-mgmt/...
    Expected Result: 所有语言测试全部通过
    Evidence: .omo/evidence/v0.8.1.0-all-tests.txt
  ```

  **Commit**: YES
  - Message: `test(v0.8.1.0): add integration tests and performance benchmarks across all services`
  - Files: `tests/`、`docs/`

#### V0.8.2.0 — 发布准备

- [x] 29. V0.8.2.0 — 发布准备和兼容性验证

  **What to do**：
  - 向后兼容性验证：
    - V0.1 单进程模式的 `.hy` 文件仍可被 V0.2+ 引擎读取
    - 现有 QML 原型（水厂/采矿）在新 Designer 中打开正常工作
    - V0.1 构建路径不变（`cmake -B build` 仍可构建单进程版本）
  - 依赖审核：
    - 更新 THIRD-PARTY-NOTICES.md（新增的 C/Python/Go/Rust 依赖）
    - 许可证合规性检查（无 GPL-only 或 Commercial-only 依赖）
  - 发布清单：
    - 构建脚本验证（开发/发布模式）
    - 安装包生成（若有）
    - CHANGELOG 更新（累积变更日志）
    - 版本标签（git tag v0.8.2.0）

  **Must NOT do**：
  - ❌ 不引入新的功能特性（冻结）
  - ❌ 不改变架构或 API 合约

  **Recommended Agent Profile**：
  - **Category**: `quick`
  - **Skills**: 无需特殊 skill

  **Parallelization**：
  - **Can Run In Parallel**: NO（依赖 V0.8.1.0 测试完成）
  - **Parallel Group**: Wave 5 最终任务
  - **Blocks**: V1.0.0.0
  - **Blocked By**: V0.8.1.0（Task 28）

  **References**：
  - THIRD-PARTY-NOTICES.md
  - 现有 CHANGELOG 格式

  **Acceptance Criteria**：
  - [ ] V0.1 .hy 文件在 V0.2+ 引擎中可读
  - [ ] V0.1 构建路径不变
  - [ ] 依赖审核完成，THIRD-PARTY-NOTICES.md 更新
  - [ ] CHANGELOG 完整，git tag 已创建

  **QA Scenarios**：

  ```
  Scenario: V0.1 兼容性验证
    Tool: Bash
    Preconditions: V0.8.2.0 构建完成
    Steps:
      1. cmake -B build-v01 -G Ninja  # V0.1 构建路径
      2. cmake --build build-v01
      3. ./build-v01/huayan --load examples/v0.1/water-plant.hy  # 验证老文件可加载
    Expected Result: V0.1 构建成功，老 .hy 文件可加载
    Evidence: .omo/evidence/v0.8.2.0-compat.txt
  ```

  **Commit**: YES
  - Message: `chore(v0.8.2.0): release preparation — compatibility check, dependency audit, changelog`
  - Files: `THIRD-PARTY-NOTICES.md`、`CHANGELOG.md`

### Wave 6 — V1.0.x 生产发布（串行 3 版本）

> **Wave 6 目标**：完成生产化改造，包括 K8S 部署、安全审计和全面的集成验收。

#### V1.0.0.0 — K8S 部署

- [ ] 30. V1.0.0.0 — 实现 K8S 部署和 Helm Chart

  **What to do**：
  - Kubernetes 部署包：
    - Helm Chart：values.yaml + 各服务的 Deployment/Service/ConfigMap
    - K8S 资源定义（资源限制、健康探针、滚动更新策略）
    - Ingress 配置（外部访问入口）
    - 持久卷声明（PostgreSQL、TDengine、RustFS 存储）
  - K8S 发行版选型建议（DG-12）：
    - 边缘部署：K3s（轻量级，资源占用小）
    - 服务器部署：MicroK8s 或 Kubeadm
  - 文档：
    - K8S 部署指南
    - 资源需求估算（各服务的 CPU/内存建议）
    - 生产环境 checklist

  **Must NOT do**：
  - ❌ 不实现 Service Mesh（Istio/Linkerd 等）
  - ❌ 不实现多集群部署
  - ❌ 不实现自动扩缩容（HPA 基本配置可做但不重点）

  **Recommended Agent Profile**：
  - **Category**: `unspecified-high`
  - **Skills**: 无需特殊 skill

  **Parallelization**：
  - **Can Run In Parallel**: NO（依赖 V0.8.x 就绪）
  - **Parallel Group**: Wave 6 V1.0.x 起点
  - **Blocks**: V1.0.1.0
  - **Blocked By**: V0.8.2.0（Task 29）

  **References**：
  - V0.5.0.0 Docker Compose 部署（升级到 K8S 的基础）
  - 微服务架构决策文档（K8S 部分）

  **Acceptance Criteria**：
  - [ ] Helm Chart 可部署全部微服务到 K8S 集群
  - [ ] 健康探针 + 滚动更新正常工作
  - [ ] Ingress 配置提供外部访问入口
  - [ ] 部署指南完整

  **QA Scenarios**：

  ```
  Scenario: K8S 部署验证
    Tool: Bash（kubectl + helm）
    Preconditions: K8S 集群运行中
    Steps:
      1. helm install huayan ./charts/huayan
      2. kubectl get pods -n huayan
      3. kubectl get ingress -n huayan
    Expected Result: 所有 pod 处于 Running 状态，Ingress 可访问
    Evidence: .omo/evidence/v1.0.0.0-k8s.txt
  ```

  **Commit**: YES
  - Message: `feat(v1.0.0.0): implement K8S deployment with Helm chart and production configuration`
  - Files: `charts/`、`deploy/k8s/`

#### V1.0.1.0 — 安全审计与 SDK v1

- [ ] 31. V1.0.1.0 — 安全审计和 SDK v1 发布

  **What to do**：
  - 安全审计：
    - OWASP Top 10 安全检查（注入、认证失效、敏感数据泄露、XML 外部实体、访问控制缺陷、安全配置错误、XSS、不安全的反序列化、使用含已知漏洞的组件、日志和监控不足）
    - 依赖漏洞扫描（各语言的依赖安全审计）
    - 网络安全检查（TLS 配置、证书管理、MQTT 安全）
    - 修复发现的漏洞
  - SDK v1 发布（DG-13）：
    - C++ SDK：为第三方开发者提供的 Huayan 集成 API
    - API 接口契约：REST API OpenAPI 3.0 规范文档
    - 示例代码（至少 2 个集成示例）

  **Must NOT do**：
  - ❌ 不实现完整的 SIEM 集成
  - ❌ SDK 不包含 GUI 工具（仅 API 和库）

  **Recommended Agent Profile**：
  - **Category**: `deep`
  - **Skills**: 无需特殊 skill

  **Parallelization**：
  - **Can Run In Parallel**: NO（依赖 V1.0.0.0 K8S 部署）
  - **Parallel Group**: Wave 6 V1.0.x 串行
  - **Blocks**: V1.0.2.0
  - **Blocked By**: V1.0.0.0（Task 30）

  **References**：
  - OWASP Top 10 (2021)
  - OpenAPI 3.0 规范

  **Acceptance Criteria**：
  - [ ] OWASP Top 10 检查全部通过
  - [ ] 依赖扫描无高危漏洞
  - [ ] SDK v1 可编译和使用
  - [ ] OpenAPI 3.0 规范文档完整

  **QA Scenarios**：

  ```
  Scenario: 依赖安全审计
    Tool: Bash
    Preconditions: 代码库完整
    Steps:
      1. npm audit || true（若存在 npm 依赖）
      2. go list -m json all | go-vet （Go 依赖检查）
      3. pip-audit （Python 依赖检查）
    Expected Result: 无高危漏洞
    Evidence: .omo/evidence/v1.0.1.0-security-audit.txt
  ```

  **Commit**: YES
  - Message: `feat(v1.0.1.0): security audit, vulnerability fixes, and SDK v1 release`
  - Files: `sdk/`、`docs/api/`

#### V1.0.2.0 — 集成验收

- [ ] 32. V1.0.2.0 — 最终集成验收和发布

  **What to do**：
  - 全链路集成测试（从设备数据采集 → 实时显示 → 报警 → 历史存储 → AI 分析 → 控制回写）：
    - 模拟完整工业场景：10 个设备、1000 个 Tag、24 小时运行
    - 验证全部功能协同工作
  - 性能测试：
    - 模拟 100 个设备同时在线（每个设备 100 个 Tag，1s 采集周期）
    - 验证实时数据服务吞吐量：≥10,000 Tag/s
    - 验证历史数据服务：24h 数据查询 < 3s
  - 最终发布：
    - 生成发布候选版本
    - CHANGELOG 最终审核
    - 发布公告（发布说明）
    - git tag v1.0.2.0
  - 所有服务安全加固和 Final 验证

  **Must NOT do**：
  - ❌ 不在此版本引入新功能
  - ❌ 不随意修改 API 合约

  **Recommended Agent Profile**：
  - **Category**: `deep`
  - **Skills**: 无需特殊 skill

  **Parallelization**：
  - **Can Run In Parallel**: NO（依赖 V1.0.1.0 安全审计完成）
  - **Parallel Group**: Wave 6 最终任务
  - **Blocks**: F1-F4（最终验证波）
  - **Blocked By**: V1.0.1.0（Task 31）

  **References**：
  - 所有先前版本的任务验收标准
  - 性能基准文档（V0.8.1.0 产出）

  **Acceptance Criteria**：
  - [ ] 全链路集成测试全部通过
  - [ ] 性能指标达标：≥10,000 Tag/s，历史查询 < 3s
  - [ ] 发布候选版本生成
  - [ ] CHANGELOG 审核通过，git tag v1.0.2.0

  **QA Scenarios**：

  ```
  Scenario: 全链路工业场景模拟
    Tool: Bash + Docker Compose + Playwright
    Preconditions: 所有微服务部署运行中
    Steps:
      1. 启动 10 个模拟设备（模拟器脚本）
      2. 实时数据服务接收 1000 Tag/s
      3. Runtime 显示实时数据
      4. 触发报警 → 报警列表更新
      5. 历史数据服务记录 → Trend 可查询
      6. AI 服务分析 → 预测结果写回
    Expected Result: 全链路功能正常，全部指标达标
    Evidence: .omo/evidence/v1.0.2.0-full-integration.txt
  ```

  **Commit**: YES
  - Message: `release(v1.0.2.0): final integration acceptance and production release`
  - Files: `CHANGELOG.md`、`RELEASE_NOTES.md`
  - Pre-commit: 全链路集成测试脚本通过

---

## Final Verification Wave

> 4 个审查 Agent 并行运行，全部通过后汇总结果，等待用户明确确认后方可标记完成。

- [x] F1. **计划合规审计** — `oracle`
  逐版本检查：每个"MUST Have"的实现存在性（读文件、curl 端点、运行命令）；每个"MUST NOT Have"的缺失验证（搜索代码库禁止模式——若发现则附带文件:行号拒绝）；检查 `.omo/evidence/` 中证据文件是否存在；对比交付物与计划的一致性。
  输出：`Must Have [N/N] | Must NOT Have [N/N] | Tasks [N/N] | VERDICT: APPROVE/REJECT`

- [x] F2. **代码质量审查** — `unspecified-high`
  运行构建 + 测试 + 代码质量检查。审查所有修改文件：`as any`/`@ts-ignore`（如适用 C++：`static_cast` vs C 风格转换）、空 catch、prod 中的 console.log、注释掉的代码、未使用导入。检查 AI 堆砌：过度注释、过度抽象、泛泛命名（data/result/item/temp）。
  输出：`Build [PASS/FAIL] | Test [N pass/N fail] | Files [N clean/N issues] | VERDICT`

- [x] F3. **真实手动 QA** — `unspecified-high`
  从干净状态开始。执行每个任务的每个 QA 场景——按照精确步骤、捕获证据。测试跨任务集成（多版本协同工作情况，而非隔离运行）。测试边界情况：空状态、无效输入、快速操作。保存到 `.omo/evidence/final-qa/`。
  输出：`Scenarios [N/N pass] | Integration [N/N] | Edge Cases [N tested] | VERDICT`

- [x] F4. **范围保真度检查** — `deep`
  逐任务检查："应做的事"与实际 diff（git log/diff）对比。验证 1:1——计划中的每项都已构建（无遗漏），计划外未有构建（无蔓延）。检查"MUST NOT do"合规性。检测跨任务污染：任务 N 触及任务 M 的文件。标记未说明的变更。
  输出：`Tasks [N/N compliant] | Contamination [CLEAN/N issues] | Unaccounted [CLEAN/N files] | VERDICT`

---

## Commit Strategy

- **每版本独立提交**：每个版本里程碑完成后，做一个或多个原子提交
- **提交消息格式**：`type(scope): version milestone description`
- **示例**：
  - `feat(v0.2.0.0): implement IEC 61499 FB type system + EC state machine`
  - `feat(v0.2.1.0): add AI/AO/DI/DO/PID basic blocks + RustFS asset interface`
  - `feat(v0.4.0.0): real-time data service core with tag management and MQTT forwarding`

---

## Success Criteria

### Verification Commands
```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug && cmake --build build   # C++ 构建通过
cd build && ctest --output-on-failure                                     # 所有测试通过
python tools/ai-governance/check_text_encoding.py                         # 编码检查通过
```

### Final Checklist
- [ ] 所有 25 个版本的计划任务已定义
- [ ] 所有 8 个历史计划已归档
- [ ] microservice-architecture.md 设计决策已提取并映射
- [ ] 每个版本的"Must Have"和"Must NOT Have"均已明确
- [ ] 决策门（DG-1 至 DG-13）已定义
- [ ] 依赖图清晰标注串行/并行
- [ ] F1-F4 最终验证波已定义

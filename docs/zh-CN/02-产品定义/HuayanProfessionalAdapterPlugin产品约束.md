---
doc_id: HY-PROD-ADAPTER-001
title: Huayan Professional Adapter/Plugin 产品约束
locale: zh-CN
document_type: adapter-plugin-product-constraint
source_role: canonical
normative_level: normative
generation_mode: manual
lifecycle_code: in-review
lifecycle: 评审中
implementation_scope: target
document_revision: "0.1"
product_baseline: V1.1.0.0
owner: product-owner
reviewers:
  - architecture-owner
  - ux-owner
  - qa-owner
  - release-owner
approver: project-owner
approved_on: null
effective_on: null
last_reviewed: 2026-09-04
review_due: 2027-03-04
classification: internal
retention_class: product-lifecycle
source_doc_id: HY-PROD-ASSET-001
source_commit: null
supersedes: []
trace_links:
  - "#2540"
  - "#2538"
  - "#2539"
  - "#2541"
  - "#2542"
  - "#2543"
generated_from: null
---

# Huayan Professional Adapter/Plugin 产品约束

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-PROD-ADAPTER-001 | 0.1 | 评审中 | V1.1.0.0 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 产品负责人 | 项目负责人 | — | 2026-09-04 |
<!-- DOC-CONTROL:END -->

## 目的

把各行业高频专业系统接入需求转化为 **vendor-neutral 的产品契约 Backlog**，先冻结 `Task` / `Result` / `Context` / `Capability` / `SourceReference` 语义与验收夹具，再由架构与工程侧决定具体 Adapter / Plugin 的实现方式。

本文是 `#2540`《Huayan 专业系统 Adapter/Plugin 契约 Backlog》的正式落库载体，承接 `#2538` 技术映射与 V1.3.4 Feature 基线（`#2523`–`#2527`）。

本文**只冻结产品契约与优先级**，**不决定架构实现方式**（由架构负责人负责），**不复制专业算法**，**不写入任何供应商字段到 Core**。

## 适用范围

- 覆盖 Tier A（第一商业核心，6 类完整产品契约）、Tier B（Track B / 邻近扩张，5 类标准 profile）、Tier C（行业进入时，4 类进入模板）。
- 覆盖每类契约的强制产品定义项、专业事实七要素、状态语义、失败与降级行为、Designer 配置面与验收夹具。
- 覆盖煤 / 水 / 港三商业样板所需的 Adapter 矩阵。
- 不覆盖：具体协议实现、供应商 SDK、专业算法本身、安全控制系统的最终许可判定。

## 目标读者

- 产品负责人：据此维护接入优先级与契约边界。
- 架构与开发负责人：据此实现 Adapter / Plugin，并据验收夹具自证。
- 行业方案与交付人员：据此判断某专业系统接入的形态与边界。
- 质量与发布负责人：据此构造接入验收与降级验证。

## 1. 通用契约模型

所有 Adapter / Plugin 一律遵循同一产品契约模型，不因专业系统类型而发明第二套语义。

### 1.1 契约要素

| 要素 | 语义 |
|---|---|
| `ProfessionalCapabilityDescriptor` | 专业系统对外声明的能力描述（vendor-neutral） |
| Context envelope | 请求 / 结果携带的运行上下文信封 |
| Task request / response | 任务请求与响应 profile |
| Result / Recommendation / Diagnosis | 结果、建议与诊断 profile |
| `SourceReference` | 结果来源引用，携带七要素 |
| Correlation | 跨系统关联标识 |
| Idempotency | 幂等键与重复请求处理 |
| Late result | 迟到结果的处理语义 |
| Raw payload reference | 原始载荷引用与可追溯性 |

### 1.2 专业事实七要素（G-D3）

所有引入的专业事实一律作为 `ExternalAuthoritativeFactReference` 存在，必须保留：

```text
source / authority / version / time / quality / context / evidence
```

**Huayan 不成为外部专业事实的第二权威**，不把外部结果改写为 Huayan 自有事实。

### 1.3 结果状态语义

| 状态 | 语义 |
|---|---|
| `Accepted` | 专业系统已接受请求并给出有效结果 |
| `Rejected` | 专业系统明确拒绝，须记录原因 |
| `Unknown` | 结果语义不明确，不得当作成功或失败 |
| `Unavailable` | 专业系统不可用，须进入降级路径 |
| `Stale` | 结果已过期，不得作为有效执行依据 |

**硬规则**：**不把协议 ACK 当业务成功**。传输层确认不等于业务结果成立。

## 2. 每类契约的强制产品定义项（14 项）

| # | 定义项 |
|---|---|
| 1 | provider / system identity & authority |
| 2 | 支持的 `ProfessionalCapabilityDescriptor` |
| 3 | Context envelope profiles |
| 4 | Task request / response profiles |
| 5 | Result / Recommendation / Diagnosis profiles |
| 6 | source id / version / effective time / observed time / quality / freshness |
| 7 | `Accepted` / `Rejected` / `Unknown` / `Unavailable` / `Stale` 语义 |
| 8 | correlation / idempotency / late-result 行为 |
| 9 | raw payload reference 与可追溯性 |
| 10 | Designer mapping / configuration surface |
| 11 | Runtime failure / degraded behavior |
| 12 | vendor-specific mapping 保留在 Adapter / Plugin |
| 13 | 至少一个目标行业场景的验收夹具 |
| 14 | 不可越界的专业权威声明 |

## 3. Tier A — 第一商业核心（6 类完整契约）

| # | 契约 | 承载专业事实 | 主要服务样板 | Designer 配置面要点 | 不可越界 |
|---|---|---|---|---|---|
| 1 | PLC/DCS/专控 Gateway | 现场运行状态、方式、报警与执行结果 | A1 / A2 / A3 | 点位与运行对象映射、方式字典、读写权限与许可边界 | 硬实时控制、联锁与保护、最终执行命令 |
| 2 | PHM/EAM | 设备健康诊断、剩余寿命与检修建议 | A1 / A2 / A3 | 设备对象映射、诊断结果映射、`HealthRiskCase` 触发规则 | 设备控制、检修执行系统本身 |
| 3 | GIS/定位/动态区域 | 位置、区域、路径与移动资源时空事实 | A1 / B1 | 运行区域映射、移动资源绑定、动态成员关系（G-D1） | 定位解算、路径规划与导航算法 |
| 4 | 水力 / 水动力 / 网络模型 | 水力、水质与管网模型结果与调度建议 | A2 | 模型节点与管网对象映射、结果类型映射、新鲜度阈值 | 水力与水质计算本身 |
| 5 | TOS/ECS | 港口作业计划、作业指令与设备执行结果 | A3 | 船 / 车 / 垛位 / 作业线映射、作业结果映射 | TOS 计划核心、ECS 设备控制、堆场与路径优化 |
| 6 | QMS/LIMS | 质量检验结果、批次判定与偏差结论 | A2 / A3 / B5 | 批次与检验项映射、判定结果映射、`QualityDeviationCase` 触发 | 质量判定专业权威与法定检验 |

### 3.2 Tier A 六类契约完整实例化（14 项强制定义）

按 #2540 要求的 14 项强制定义维度，对 Tier A 6 类契约逐一实例化。凡需跨文档溯源的维度以权威交叉引用标注（通用契约模型见 §1；五态语义见 §1.3；Runtime 降级见 §8）。

| # | 契约 | ① provider/system identity & authority | ② ProfessionalCapabilityDescriptor | ③ Context envelope | ④ Task request/response | ⑤ Result/Recommendation/Diagnosis | ⑥ source/version/time/quality/freshness | ⑦ 五态语义 | ⑧ correlation/idempotency/late-result | ⑨ raw payload reference | ⑩ Designer mapping | ⑪ Runtime degraded | ⑫ vendor mapping 保留 | ⑬ 验收夹具 | ⑭ 不可越界权威 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | PLC/DCS/专控 Gateway | 现场 PLC/DCS 与专控系统（vendor-neutral 接入） | 现场运行状态、方式、报警与执行结果读取/回写 | 运行域/设备/点位上下文信封 | 运行方式/执行指令请求与响应 | 状态/方式/报警/执行结果；Recommendation=运行建议 | source/version/effective/observed/quality/freshness 七要素 | Accepted/Rejected/Unknown/Unavailable/Stale（§1.3） | correlation + idempotency + late-result 关联 | 原始载荷引用与可追溯 | 点位与运行对象映射、方式字典、读写权限与许可边界 | Unavailable→降级；Stale→不采信；七要素缺失 fail-closed（§8） | vendor 点位表/协议驱动保留在 Adapter/Plugin | A1/A2/A3 场景：主运停机 DowntimeCase、调度闭环、七要素验收 | 硬实时控制/联锁/保护/最终执行命令不得由 Huayan 签发 |
| 2 | PHM/EAM | 设备健康与检修管理系统 | 设备健康诊断、剩余寿命与检修建议 | 设备/部位/检修窗口上下文 | 诊断请求、检修任务请求 | 诊断结果、健康评级、检修建议；Diagnosis=根因提示 | 诊断时间戳/版本/质量/新鲜度 | 五态语义（§1.3） | correlation + idempotency | 诊断原始报文引用 | 设备对象映射、诊断结果映射、HealthRiskCase 触发规则 | Unavailable→进入 HealthRiskCase 降级；Stale→重算 | vendor 健康模型保留在 Adapter | A1/A2/A3：设备健康触发 HealthRiskCase、检修窗口冲突协调 | 设备控制/检修执行系统本身不替代 |
| 3 | GIS/定位/动态区域 | GIS 与定位系统 | 位置、区域、路径与移动资源时空事实 | 运行域/区域/路径/资源上下文（G-D1） | 位置/区域/路径查询请求 | 位置、区域归属、路径、时空占用；Recommendation=路径建议 | 时空戳/版本/质量 | 五态语义 | correlation + idempotency | 原始定位报文引用 | 运行区域映射、移动资源绑定、动态成员关系 | 定位解算失败→Unavailable 降级；不采信过期位置 | vendor 定位解算保留在 Adapter | A1/A2/A3：辅助运输/动态区域/多码头资源 | 定位解算/路径规划/导航算法不复制进 Huayan |
| 4 | 水力/水动力/网络模型 | 水力/水动力/水量调度模型系统 | 水力、水质与管网模型结果与调度建议 | 管网/厂站/分区/水源上下文 | 水量/水力/水质计算请求 | 水力/水质结果、调度建议；Recommendation=调度方案 | source/version/effective/observed/quality/freshness | 五态语义 | correlation + idempotency | 模型输入/输出引用 | 模型节点与管网对象映射、结果类型映射、新鲜度阈值 | Unavailable→降级；Stale→不采信；七要素缺失 fail-closed | vendor 模型保留在 Adapter | A2：联排联调/厂站网/跨区域调水验收 | 水力与水质计算本身不复制进 Huayan |
| 5 | TOS/ECS | 港口 TOS 与 ECS 系统 | 港口作业计划、作业指令与设备执行结果 | 船/车/泊位/作业线/垛位上下文 | 作业计划/作业指令请求 | 作业计划、作业结果、设备执行结果；Recommendation=作业建议 | 作业时间戳/版本/质量 | 五态语义 | correlation + idempotency | 原始作业报文引用 | 船/车/垛位/作业线映射、作业结果映射 | Unavailable→降级；Stale→不采信 | vendor TOS/ECS 驱动保留在 Adapter | A3：作业协同/流程切换/计划实绩验收 | TOS 计划核心/ECS 设备控制/堆场路径优化不复制 |
| 6 | QMS/LIMS | 质量检验与实验室信息系统 | 质量检验结果、批次判定与偏差结论 | 批次/检验项/货种上下文 | 检验/判定请求 | 质量结果、批次判定、偏差结论；Diagnosis=偏差根因 | 检验时间戳/版本/质量 | 五态语义 | correlation + idempotency | 检验原始记录引用 | 批次与检验项映射、判定结果映射 | Unavailable→降级；Stale→不采信 | vendor 检验规则保留在 Adapter | A2/A3：水质/质量偏差 QualityDeviationCase 验收 | 质量判定专业权威与法定检验不替代 |

**契约一致性**：上表 6 类 Tier-A 契约均遵循 §1 通用契约模型与 §1.2 七要素；不把协议 ACK 当业务成功；安全/控制系统最终许可保持外部 Authority（§7）。

### 3.1 验收夹具要求

每个 Tier A 契约必须提供**至少一个目标行业场景**的验收夹具，并覆盖：

1. 正常请求与有效结果；
2. `Rejected` 与原因留痕；
3. `Unavailable` 时的 Runtime 降级路径；
4. `Stale` 结果不得作为执行依据；
5. 迟到结果的关联与追溯；
6. 七要素完整性校验。

## 4. Tier B — Track B / 邻近扩张（5 类标准 profile）

Tier B 不重复 Tier A 的完整契约，只冻结**标准 profile**：能力描述、上下文信封、结果 profile、七要素与降级行为沿用第 1 节通用模型，行业差异以 profile 参数表达。

| # | 契约 | 服务场景 | profile 要点 |
|---|---|---|---|
| 7 | FMS/WMS/WCS/RCS | 非煤矿山移动采运、离散制造线边物流、集装箱与仓储 | 移动资源任务、场位与容器任务、设备执行结果 |
| 8 | EMS/Microgrid/BMS | 工业综合公辅、园区多站点 | 能流供给与需求、优化建议、储能状态 |
| 9 | MES/MOM/APS | 离散制造 | 工单 / 工序进度、排产扰动结果、实绩回传 |
| 10 | Safety/Environment/CEMS | 煤矿、港口、环保 | 安全与环境监测结果、排放结论、合规告警 |
| 11 | Digital stockyard / weighing / metering | 港口干散货、砂石骨料 | 垛位与库存视图、计量与批次结果 |

## 5. Tier C — 行业进入时（4 类进入模板）

Tier C 只提供**进入模板**：进入条件、最小能力集、权威边界与退出条件，不冻结完整契约。

| # | 契约 | 关联 Expansion 簇 | 进入条件 |
|---|---|---|---|
| 12 | 管输 / 热网模型 | 油气 / 燃气 / 供热（#9） | 存在上层运行协同与多站点需求 |
| 13 | 水文 / 气象 / 防洪模型 | 水务 / 水利（#2）、环保（#13） | 存在联排联调与防洪排涝场景 |
| 14 | 矿山安全 / 边坡 / 爆破计划专业系统 | 非煤矿山（#4） | 存在露天边坡与爆破计划协同需求 |
| 15 | 监管 / 联单平台 | 环保 / 资源循环（#13） | 存在合规台账与转移联单协同需求 |

**进入模板硬约束**：监管与合规权威**不得由 Huayan 承担**；Huayan 只保留引用、追溯与协同。

## 6. 三商业样板 Adapter 矩阵

| 样板 | 必需 Tier A 契约 | 可选 Tier B / C | 专业事实权威 |
|---|---|---|---|
| A1 煤矿生产运行与调度中心 | PLC/DCS 专控 Gateway、PHM/EAM、GIS/定位/动态区域 | FMS/WMS（辅助运输）、Safety/Environment/CEMS | 安全监控与专业灾害系统、PLC/专控、瓦斯与水害专业判断 |
| A2 水务厂站网联合运行与调度 | PLC/DCS、水力 / 水动力 / 网络模型、QMS/LIMS、GIS | 水文 / 气象 / 防洪模型（Tier C）、PHM/EAM | 水力与水质模型、法定水质监测、闸泵控制 |
| A3 港口干散货生产运行协同 | TOS/ECS、PLC/DCS、QMS/LIMS | Digital stockyard / 计量（Tier B）、PHM/EAM、GIS | TOS 计划核心、ECS 设备控制、质量判定 |

**矩阵规则**：样板不得因缺少某个 Adapter 而把专业算法复制进 Huayan；缺能力一律记为 **Adapter Gap**（见 `HY-PROD-INDMAP-001` 第 8 节）。

## 7. 护栏

1. **不把供应商字段写入 Core**：vendor-specific mapping 一律保留在 Adapter / Plugin。
2. **不复制专业算法**：Huayan 只引用结果与建议。
3. **不把协议 ACK 当业务成功**：传输确认不等于业务结果。
4. **不让 Huayan 成为外部专业事实的第二权威**：七要素必须保留并可追溯。
5. **安全 / 控制系统的最终许可保持外部 Authority**：Huayan 不签发最终控制许可。
6. **架构实现方式由架构负责人负责**：本文只冻结产品契约与优先级。
7. **不因单专业系统扩 Core**：接入差异一律由 Adapter / Plugin 承接。

## 8. Runtime 失败与降级行为

| 情形 | Runtime 行为 |
|---|---|
| 专业系统不可用（`Unavailable`） | 进入降级路径，标记受影响事实为不可用，不静默使用旧结果 |
| 结果过期（`Stale`） | 标记过期，不得作为有效执行依据，触发人工确认或重算 |
| 结果语义不明（`Unknown`） | 按未知处理，不得推断为成功 |
| 被拒绝（`Rejected`） | 记录原因与证据，回到人工或规则处置 |
| 迟到结果（late result） | 按 correlation 关联到原请求，保留原始载荷引用，不覆盖已有结论 |
| 七要素缺失 | fail-closed，结果不得进入 Huayan 事实链 |

## 约束与限制

- 本文只冻结产品契约与优先级，不决定架构实现方式。
- 本文不定义协议实现、供应商 SDK 与专业算法。
- 本文不创建或修改产品版本、功能需求或 Feature 实体。
- Tier B 只到 profile 级，Tier C 只到进入模板级，不得据此宣称已具备完整接入能力。
- 本文不恢复或引入 SCADA/HMI 定位；Huayan 仍是模型驱动工业应用平台。

## 相关文档与追踪

- `#2540`：Huayan 专业系统 Adapter/Plugin 契约 Backlog（本文主 Authority）。
- `#2538`：目标行业逐场景技术特征→产品映射。
- `#2539`：跨行业与行业 Asset 产品化 Backlog。
- `#2541` / `#2542` / `#2543`：煤 / 水 / 港 Solution Product DDG 的专业系统边界需求。
- `#2523`–`#2527`：V1.3.4 Feature 基线（Adapter 契约上溯）。
- [V1.1 行业资产与可复制交付基线](V1.1行业资产与可复制交付基线.md)（`HY-PROD-ASSET-001`）第 6 节 Adapter / Plugin 契约基线。
- [Huayan 行业 Asset 产品基线](Huayan行业Asset产品基线.md)（`HY-PROD-ASSET-002`）。
- [目标行业场景与 Huayan 产品能力映射](目标行业场景与Huayan产品能力映射.md)（`HY-PROD-INDMAP-001`）。
- [V1.1 产品详细设计基线](V1.1产品详细设计基线.md)（`HY-PROD-DESIGN-001`）G-D3 专业事实所有权。

## 修订记录

| 版本 | 日期 | 修订内容 | 修订人 |
|---|---|---|---|
| 0.1 | 2026-09-04 | 首次落库：通用契约模型与七要素、结果五态语义、每类契约 14 项强制定义、Tier A 6 类完整契约与验收夹具要求、Tier B 5 类标准 profile、Tier C 4 类进入模板、煤/水/港三商业样板 Adapter 矩阵、7 条护栏、Runtime 失败与降级行为表。Authority 溯源 `#2540`、`#2538`、`#2539`、`#2541`–`#2543`、`#2523`–`#2527`。 | 产品负责人 |

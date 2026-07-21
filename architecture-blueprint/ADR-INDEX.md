# Huayan 架构决策索引（ADR Index）

> 本文取代 2026-07-21 v0.1 提案中的 ADR 编号；v0.1 的 5 条已并入/重编号为 ADR-007~012。
> 状态图例：Accepted（开发实践中已共识）｜Proposed（提议，待 Owner Gate 正式化）｜Superseded（被替代）
> 说明：前任架构师明确"无法确认 canonical 文档最终内容、不主张自己是最终拍板者"。因此凡标注 Accepted 的，含义是**开发实践中已达成共识并执行**，其"写入 canonical 文档 + Owner Gate 裁决"仍是对应的开放动作（见每个 ADR 的 Formalization 备注）。

---

## A 组：已共识、待正式化（Ratified — de-facto Accepted）

这些约束已在日常开发（PR 修复、Skeleton 约定、红线）中形成共识，本索引把它们**显性化**为 ADR，优先经 Owner Gate 落库。

| ADR | 标题 | 状态 | 来源 |
|---|---|---|---|
| ADR-001 | DDD + Clean 分层 | Accepted | 前任交接 §1.1.A |
| ADR-002 | Runtime First（Runtime 边缘侧独立，不做超级微服务） | Accepted | 前任交接 §1.3 / §4 / §5 |
| ADR-003 | Repository 规范（validateId / 防路径逃逸 / 不跨服务私存） | Accepted | 前任交接 §1.1.E/F |
| ADR-004 | 配置契约（config/default.json + print-config 全字段） | Accepted | 前任交接 §1.1.C |
| ADR-005 | Service Skeleton 规范 | Accepted | 前任交接 §1.1.B / §5 过渡 |
| ADR-006 | Protocol Adapter 规范（统一 Adapter，不混 application） | Accepted（倾向） | 前任交接 §2 / §6.③ |
| ADR-011 | 数据目录统一 /userdata/huayan | Accepted | 前任交接 §1.1.D |

## B 组：提案（Proposed — 待裁决）

在我 v0.1 提案基础上，结合前任交接的"倾向"收敛而成。

| ADR | 标题 | 状态 | 与交接的关系 |
|---|---|---|---|
| ADR-007 | Runtime 插件机制（ABI / Plugin / Factory，非脚本热加载） | Proposed | 交接 §3 插件体系倾向 |
| ADR-008 | 领域事件总线（轻量 Domain/Application Event，非 Kafka/Rabbit/NATS） | Proposed | 交接 §3 内部事件总线倾向 |
| ADR-009 | 模块化单体 + 服务就绪 seam（Runtime 首个硬 seam） | Proposed | 综合交接 §1.1.B/§3 多进程 + v0.1 ADR-001 |
| ADR-010 | CQRS-lite 范围克制（仅高查询压力服务，不全局） | Proposed | 交接 §3 CQRS 倾向（修正 v0.1 全局化写法） |
| ADR-012 | 跨 seam 可观测性基线 | Proposed | v0.1 ADR-005 |

---

## 依赖与演进关系

```text
ADR-001 分层 ──► ADR-003 Repository（落于 infrastructure）
            └──► ADR-005 Skeleton（每个服务结构）
            └──► ADR-006 Protocol Adapter（落于 protocols/）

ADR-002 Runtime First ──► ADR-009 seam（Runtime 是首个独立进程）
                       └──► ADR-007 Runtime 插件机制

ADR-004 配置契约 + ADR-011 数据目录 ──► 被 ADR-005 Skeleton 引用

ADR-008 事件总线 ──► ADR-010 CQRS-lite 读模型投影来源
ADR-009 seam + ADR-007 插件 ──► ADR-012 可观测性（跨进程/插件定位）
```

## 接手后的第一优先项（前任建议，已采纳）

1. **不要继续拆架构**，先把 A 组（已共识）经 Owner Gate 正式化——这是多人协作与后续演进的地基。
2. 新服务开发流程固定为：Skeleton → Repository → Config → Health → PrintConfig → Tests → 业务（ADR-005）。
3. 任何新架构讨论，先对照本索引确认是否已有 ADR 覆盖，避免重复发明。

## 仍需 Owner Gate / 前任未确认项

- canonical 文档（`technical-architecture.md` 等）最终内容需由 Owner 核签，本索引不替代。
- ADR-006/007/008 在交接中标注为"倾向"，需 Owner Gate 从"倾向"提升为"决策"。
- 事件总线、插件机制的选型细节（ABI 形态、沙箱策略）尚未定稿，见对应 ADR 的 Open 小节。

# 产品路线图 B1 详细分析

> **状态**: 初步分析 | **日期**: 2026-06-10 | **范围**: RFC #655 + RFC #654 + 现有路线图体系

---

## TL;DR

**核心发现**：Huayan 已有详细的 V0.2→V2.0 版本路线图、AI 能力路线图和五年战略框架（RFC #655），但存在 5 个缺口：

1. **版本-时间映射缺失**：路线图有版本序列无时间节点，RFC 有时间框架无版本映射
2. **2028-2029 断层**：RFC 五年框架的 2028（视频融合）/2029（行业规模化）在版本路线图无对应节点
3. **工业基础能力节点缺失**：Historian、Alarm、RBAC 等基础工业平台能力无时间承诺
4. **运行时 AI 助手未规划**：RFC 讨论过但未反映在任何路线图
5. **生态建设路径缺失**：V1.0+ 生态战略无细化

---

## 1. 现有路线图体系

### 1.1 文档清单

| 文档 | 范围 | 状态 | 行数 |
|---|---|---|---|
| `docs/01-strategy/v0.2.0.0-roadmap.md` | V0.1.1→V0.8.x | canonical | ~300 |
| `docs/01-strategy/v1.0.0.0-roadmap.md` | V1.0.0.0→V1.x.x.x+ | canonical-draft | ~200 |
| `docs/01-strategy/ai-capability-roadmap.md` | AI 从辅助到独立 Service | canonical-draft | ~120 |
| `docs/01-strategy/product-strategy.md` | V0.2.0→V2.0+ 战略框架 | canonical | ~400 |
| `docs/01-strategy/video-fusion-strategy.md` | 视频与控制融合 | canonical-draft | ~150 |
| RFC #655（Issue #655） | 五年产品框架（2026-2030） | discussion | ~80 comments |
| RFC #654（Issue #654） | 产品战略讨论 | discussion | ~50 comments |

### 1.2 版本路线图时间线

```
V0.1.1 ─→ V0.2.x ─→ V0.3.x ─→ V0.4.x ─→ V0.5.x ─→ V0.6.x ─→ V0.7.x ─→ V0.8.x ─→ V1.0.x
 2026H1    2026H2     2027Q1     2027Q2     2027Q3     2027Q4     2028H1     2028H2     2029+
```

### 1.3 V1.0+ 时间线

```
V1.0.0.0 ─→ V1.0.1.0 ─→ V1.0.2.0 ─→ V1.x.x.x+
  K8S       安全/SDK    集成验收    生态增强
  2029+      2030        2031        2032+
```

### 1.4 RFC #655 五年框架

```
2026 ─→ 2027 ─→ 2028 ─→ 2029 ─→ 2030
平台    工控    视频融合  行业方案  生态
```

---

## 2. 缺口分析

### GAP-1: 版本 ↔ 时间映射缺失

| 问题 | 影响 | 严重度 |
|---|---|---|
| 路线图有版本无月份（如 V0.3.x 只有「2027Q1」无具体月份） | 无法制定季度 OKR | 🟡 MEDIUM |
| RFC 有时间框架无版本对应（如「2028 视频融合」= 哪个版本？） | 战略与执行脱节 | 🔴 HIGH |
| 无里程碑标记（没有「M1 可演示原型」「M2 Beta」「M3 GA」） | 无法衡量进度 | 🟡 MEDIUM |

**建议**：在 v0.2.0.0-roadmap.md 中为每个版本添加：
- 目标月和里程碑（M1/M2/M3）
- 对应的 RFC 五年框架年份
- 关键可交付物 checklist

### GAP-2: 2028-2029 断层

RFC #655 的「2028 视频与控制融合」在 v0.2.0.0-roadmap.md 中无对应。虽然有独立的 video-fusion-strategy.md，但：

- 没有指定哪个版本承载此能力（V0.7.x? V0.8.x?）
- video-fusion-strategy.md 自身的路线图不明确
- 「2029 行业解决方案规模化」在 v1.0.0.0-roadmap.md 中只有笼统描述

**建议**：
- 在 v0.2.0.0-roadmap.md 中添加 V0.7.x「视频融合基础能力」、V0.8.x「视频融合生产化」
- 在 v1.0.0.0-roadmap.md 中细化 V1.0.x「行业方案规模化」为具体行业包

### GAP-3: 工业基础能力节点缺失

RFC #654 讨论的基础平台能力无路线图时间节点：

| 能力 | RFC 讨论 | 路线图存在？ | 影响 |
|---|---|---|---|
| Historian（历史数据服务） | ✅ #654 深入讨论 | ❌ 无版本节点 | 工业平台核心能力缺失 |
| Alarm（报警服务） | ✅ #654 提到 | ❌ 无版本节点 | 已存在 AlarmState 模型但路线图无时间 |
| RBAC（权限管理） | ✅ #654 提到 | ❌ 无版本节点 | 多租户/企业级必要前提 |
| ProtocolAdapter 扩展 | ❌ 未讨论 | ⚠️ 隐含在 V0.4.x | 应显式说明 |
| TrendService | ⚠️ 略提 | ⚠️ 隐含 | 应显式说明 |

**建议**：
- 在 v0.2.0.0-roadmap.md 中为每项能力指定版本节点
- 例如：V0.3.x RBAC 基础 (2027Q1)，V0.4.x Historian v1 (2027Q2)，V0.5.x Alarm v1 (2027Q3)
- 已有的代码层能力（AlarmState, TrendService, ProtocolAdapter）应在路线图中显式标注

### GAP-4: 运行时 AI 助手未规划

| 维度 | 现状 | 问题 |
|---|---|---|
| AI-capability-roadmap.md | AI 从 V0.2.x 辅助→V0.4.x 诊断→V0.7.x 独立 Service | ✅ 存在 |
| 运行时 AI 助手（AI Chat in Runtime） | 无规划 | ❌ 无版本节点 |
| AI 辅助工程（Designer AI） | 隐含在 V0.2.x | ⚠️ 应显式 |
| AI 诊断（根因分析） | AI-capability 说 V0.4.x | ⚠️ 但非技术路线图 |

**建议**：
- 新建 `ai-assistant-roadmap.md` 或合并到 ai-capability-roadmap.md
- 明确 AI Chat in Runtime 的版本：V0.6.x 基础问答 (2027Q4)，V0.7.x AI Agent (2028H1)
- AI 辅助工程 ≠ AI 诊断 ≠ AI Chat，应分开规划

### GAP-5: 生态建设路径缺失

| 维度 | 现状 | 缺口 |
|---|---|---|
| SDK/API 生态 | V1.0.1.0 提到 | 无 SDK 细则 |
| 应用市场 | RFC #655 2030 提到 | 无版本节点 |
| 行业合作伙伴 | RFC 提到 | 无具体计划 |
| 开源社区 | 无讨论 | 策略未定 |

**建议**：
- 在 v1.0.0.0-roadmap.md 中为生态建设添加具体版本节点
- 例如：V1.0.1.0 SDK 发布，V1.1.0.0 应用市场 Beta

---

## 3. 煤矿行业策略缺口

Huayan 已有 `docs/01-product/industry-plans/coal-mining.md` 行业方案，但：
- v0.2.0.0-roadmap.md 中无对应行业策略版本节点
- 无明确的「行业解决方案时间表」
- 与 RFC #655 的「2029 行业方案规模化」无衔接

**建议**：
- 在路线图中添加行业方案的版本节点（如 V0.5.x 煤矿 v1，V0.7.x 冶金 v1）
- 将现有 14 个行业方案的优先级排序纳入路线图

---

## 4. 综合建议矩阵

| # | 缺口 | 优先级 | 建议动作 | 所属文档 |
|---|---|---|---|---|
| B1-1 | 版本-时间映射 | **P1** | 为每个版本添加 Q+月 + M1/M2/M3 | v0.2.0.0-roadmap.md |
| B1-2 | 2028-2029 断层 | **P1** | V0.7.x/V0.8.x 映射视频融合 | v0.2.0.0-roadmap.md |
| B1-3 | Historian 节点 | **P1** | 指定 V0.4.x Historian v1 | v0.2.0.0-roadmap.md |
| B1-4 | RBAC 节点 | **P1** | 指定 V0.3.x RBAC 基础 | v0.2.0.0-roadmap.md |
| B1-5 | Alarm 节点 | P2 | 指定 V0.5.x Alarm v1 | v0.2.0.0-roadmap.md |
| B1-6 | 运行时 AI 助手 | **P1** | 新建或合并 AI Chat 规划 | ai-capability-roadmap.md |
| B1-7 | 生态建设 | P2 | V1.0.1.0 SDK + V1.1.0 市场 | v1.0.0.0-roadmap.md |
| B1-8 | 行业方案时间表 | P2 | 在路线图添加行业版本节点 | v0.2.0.0-roadmap.md |

---

## 5. 下一步

**B2 — 可行性/技术分析**（建议在 Wave 3 之后进行）：
- Historian 技术方案评估（已有？需要新建？）
- RBAC 现有能力审计（已有 QML 权限骨架？）
- AI Chat in Runtime 技术栈调研

**B3 — 查漏补缺**：
- 对照 RFC #654 讨论逐一确认所有能力已规划
- 检查各行业方案文件与路线图的一致性
- 确保 video-fusion-strategy.md 与主路线图兼容

---

*本分析基于公开的路线图文档和 RFC 讨论。Human PO 应审阅确认后进入 B2 阶段。*

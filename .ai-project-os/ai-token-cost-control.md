# AI Token 成本控制与质量保障规范

> Status: canonical
> Maintainer: Project Owner
> Last updated: 2026-05-19
> 关联：#355

## 概述

Huayan AI 开发规范通过统一接手、Atomic Task Gate、本地验证、PR 和回写保障质量，但在执行中存在 Token 成本膨胀风险。

本规范的目标是在 **不降低质量门禁** 的前提下，减少重复阅读、无效展开和低价值大模型调用。

### 核心原则

1. **质量门禁不降级** — Atomic Task Gate、本地验证、PR、Owner Gate、merged-main + branch deleted 完成定义均不得因成本控制被削弱。
2. **Token 成本可预算** — 每个任务在 Intake 时标注 `token-budget`，控制上下文范围和模型选择。
3. **开发效率不下降** — 分层读取、Context Pack 和短格式回写减少低价值上下文消耗，不拖慢开发节奏。

---

## DeepSeek TUI Token 强制预算闸门

本闸门将成本控制从"事后记录"升级为"执行前分级、执行中限额、执行后复盘"。

### 预算阈值

| Budget | max_input_tokens | max_total_tokens | 默认模型 |
|--------|-----------------|-----------------|----------|
| S | 50K | 100K | flash |
| M | 150K | 300K | flash |
| L | 400K | 800K | flash 或 pro |
| XL | 1M | 2M | pro |

详细配置见 `tools/ai-governance/token_budget.example.json`。

### 执行前分级

1. 每个任务在 Issue Intake 时必须标注 `token-budget`（S/M/L/XL）。
2. S/M 任务只能读取 Context Pack + 当前 Issue/PR + 目标文件或 diff。
3. L/XL 任务才允许读取完整规范文档。
4. Batch Task Package 中必须标注 token-budget。

### 执行中限额

1. 默认优先使用低成本模型（flash）。
2. 强模型（pro）仅在以下情况使用：L/XL 级别任务、前一次推理质量不足、明确的技术路线判断。
3. 每次使用强模型必须在 cost_note 中说明原因。
4. 上下文超过预算阈值（input_tokens > budget.max_input_tokens 或 total_tokens > budget.max_total_tokens）时，应执行超预算处理。

### 超预算处理

当 token 消耗即将或已经超过预算阈值时：

1. 停止扩大上下文（不再读取额外文档）。
2. 切换短格式回写（使用短格式模板代替完整模板）。
3. 缩小问题范围或拆分任务。
4. 必要时回写 `blocked: token-budget-exceeded` 并说明原因。
5. 不得为降低 token 消耗跳过质量门禁。

### 执行后复盘

1. 任务完成后运行检查脚本记录实际消耗。
2. 与预算阈值对比，确认是否超预算。
3. 超预算时在 cost_note 中说明原因和后续改进措施。
4. 示例：

```bash
python tools/ai-governance/check_ai_token_budget.py --input 50000 --output 10000 --model deepseek-v4-flash --budget M
```

### 检查脚本

`tools/ai-governance/check_ai_token_budget.py` 提供可执行检查，根据 input_tokens / output_tokens / 模型单价 / 汇率计算人民币费用，并与预算阈值对比。脚本输出 `AI 成本报告 / AI Cost Report` 短格式。

### 质量门禁

成本闸门不得降低以下门禁：Atomic Task Gate、本地验证、PR、Owner Gate、branch cleanup 和 `merged-main + source branch deleted` 完成定义。

---

## Token Budget 规则

每个任务在 Issue Intake 时标注 `token-budget`：

| Budget | 任务类型 | 上下文范围 | 模型选择 |
|--------|----------|-----------|----------|
| S | 文案、README、官网、简单文档 | Context Pack + 当前 Issue | 小模型优先 |
| M | 单文件 QML/CMake 修改、单 Issue 修复 | Context Pack + 相关源码 | 小模型 / 中模型 |
| L | 跨模块功能、多文件新增、协议适配 | Context Pack + 相关规范 | 强模型 |
| XL | 架构决策、技术路线、法务安全 | 完整规范 + 全部相关文档 | 强模型 |

### 适用条件

- **S**：不涉及架构变更、不修改业务逻辑、仅文本 / 文档 / 配置。
- **M**：修改 1-3 个文件，不涉及跨模块依赖、不引入新框架。
- **L**：修改 4+ 文件，涉及跨模块调用、引入新接口或适配器。
- **XL**：影响项目定位、路线图、安全策略、对外协议或治理规范。

### Token Budget 不得降低质量门禁

无论 token-budget 为何级别，以下门禁均不得取消：

- Atomic Task Gate
- 本地验证（或明确说明 blocked / skip 原因）
- PR（仓库文件变更必须使用标准 PR 流程，不得跳过）
- Owner Gate（如 Issue 标注）
- merged-main + source branch deleted 完成定义

---

## 模型分级使用原则

| 级别 | 适用 Budget | 说明 |
|------|------------|------|
| 小模型 | S, M | 轻量推理：文案、格式化、简单代码生成、确定性转换 |
| 中模型 | M, L | 一般推理：多文件修改、测试编写、bug 分析 |
| 强模型 | L, XL | 复杂推理：架构设计、跨模块分析、安全审查、技术路线判断 |

- **脚本优先**：确定性任务（格式化、校验、批量替换）优先使用本地脚本而非大模型。
- **小模型优先**：S/M 级别任务优先使用小模型，仅当推理质量不足时升级。
- **强模型专事专用**：XL 级别任务必须使用强模型并记录决策理由。

---

## GitHub 回写短格式

为减少低价值长文本消耗，回写采用短格式：

### Issue Intake

```
## 任务领取
Batch: <ID> Phase <N>
状态：claimed
token-budget: S/M/L/XL
计划：<3-5 条，每条不超过一行>
```

### 执行结果

```
## 执行结果
PR：#<N>
token-budget: S/M/L/XL
变更范围：<3 行以内>
验证：<1 行>
等待 PO 代理复核。
```

### 自复核

```
## Worker self-review
- Status: passed
- Token budget check: ✅ / ⚠️ / ❌
- Scope check: ✅
- Non-scope check: ✅
- Validation check: ✅
- Known risks: <1 行>
```

### Batch 结果

```
## Batch Result
- Batch ID: <ID>
- Status: ready-for-review / completed
- token-budget: S/M/L/XL
- PRs: #N (scope), #M (scope)
- Validation: <1 行>
- Next action: <1 行>
```

---

## AI 成本报告 / AI Cost Report

Worker 在 Issue / Batch / PR 完成时，应记录本次任务的 AI 成本摘要。

### 成本记录字段

| 字段（中文） | 英文 key | 说明 |
|-------------|----------|------|
| 用量来源 | usage_source | `actual` / `estimated` / `unavailable` |
| 使用模型 | model | 如 `deepseek-v4-flash` |
| 输入 tokens | input_tokens |  |
| 输出 tokens | output_tokens |  |
| 总 tokens | total_tokens |  |
| Token 预算 | token_budget | S / M / L / XL |
| 单价来源 | unit_price_source | `config` / `manual` / `provider-export` / `unavailable` |
| 预估美元费用 | usd_cost | input_tokens / 1M * input_price + output_tokens / 1M * output_price |
| 美元人民币汇率 | usd_cny_rate | 来源见示例配置，不得硬编码固定值 |
| 预估人民币费用 | cny_cost | usd_cost * usd_cny_rate |
| 是否超预算 | over_budget | yes / no / unknown |
| 说明 | cost_note | 超标原因、强模型使用原因等 |

### 计算公式

```text
usd_cost = input_tokens / 1_000_000 * input_price_per_1m
         + output_tokens / 1_000_000 * output_price_per_1m
cny_cost = usd_cost * usd_cny_rate
```

### 单价来源

模型单价参考示例配置 `tools/ai-governance/model_pricing.example.json`。单价不得散落在 Issue 评论中，应通过该示例配置或集中说明维护。

`usd_cny_rate` 美元人民币汇率同样维护在该配置中，不得硬编码固定汇率。

### Token 预算与实际消耗对比

每次任务完成后，应记录 token_budget 与实际消耗的对比。如超标（实际消耗超过 budget 预估一个级别以上），应在 cost_note 中说明原因。

### 模型分级使用记录

如使用了强模型，应在 cost_note 中说明使用强模型的原因（如 L/XL 级别任务、前序推理质量不足等）。

### 无法获得用量时的处理

当 worker runtime 不暴露 usage 时（如第三方 API 不返回 usage 字段），必须回写 `usage_source: unavailable`，不得伪造 actual。

### GitHub 短格式成本回写模板

```markdown
## AI 成本报告 / AI Cost Report

- 用量来源 usage_source: actual / estimated / unavailable
- 使用模型 model:
- 输入 tokens input_tokens:
- 输出 tokens output_tokens:
- 总 tokens total_tokens:
- Token 预算 token_budget: S / M / L / XL
- 单价来源 unit_price_source: config / manual / provider-export / unavailable
- 预估美元费用 usd_cost:
- 美元人民币汇率 usd_cny_rate:
- 预估人民币费用 cny_cost:
- 是否超预算 over_budget: yes / no / unknown
- 说明 cost_note:
```

Batch Result 短格式：

```markdown
- AI 成本：¥x.xx，usage_source=actual|estimated|unavailable，model=xxx，token_budget=S/M/L/XL
```

无法获得用量时：

```markdown
- AI 成本：unavailable，原因：worker runtime does not expose usage
```

### 成本统计与质量门禁

成本统计结果仅用于治理和优化，不得因成本控制降低质量门禁。质量门禁违规次数继续保持在 0 次。

---

## 成本降低评估报告

规则实施后，必须输出 Token 成本降低评估报告，以量化效果并持续优化。

### 评估周期

- **首次评估**：规则实施后 1 周
- **定期评估**：每月一次，持续 3 个月
- **按需评估**：当 Batch 平均 token-budget 变化超过 20% 时

### 评估指标

| 指标 | 说明 | 目标 |
|------|------|------|
| 平均 token-budget/任务 | 任务级平均 token-budget | 相较规则前下降 ≥30% |
| Context Pack 读取率 | 使用 Context Pack 作为默认入口的任务占比 | ≥80% |
| 短格式回写率 | 采用短格式回写的 Issue/PR 占比 | ≥90% |
| 质量门禁违规率 | 因 cost 控制跳过质量门禁的任务占比 | 0% |
| 重复读取节省 | 相比旧流程，平均每任务减少的文档读取量 | ≥50% |

### 评估报告格式

```markdown
## Token 成本降低评估报告

- 评估周期：YYYY-MM-DD 至 YYYY-MM-DD
- 评估范围：所有 AI 执行任务
- 任务总数：N
- 平均 token-budget/任务：X（下降 Y%）
- Context Pack 读取率：Z%
- 短格式回写率：W%
- 质量门禁违规：V 次（目标：0）
- 重复读取节省：约 K 份文档/任务
- 结论：规则有效/需要调整/效果不明显
- 建议：
```

### 报告责任

- 首次评估由 Project Owner 代理负责执行
- 定期评估由 Project Owner 或其代理执行
- 评估报告必须回写到 #236 或相关 Batch 结果中

---

## 质量门禁不可取消条款

以下门禁在任何 token-budget 级别下均不可取消或弱化：

1. **Atomic Task Gate** — 每个任务只有一个明确目标，一个 PR 可完成，有可验证的完成标准。
2. **本地验证** — 必须执行或明确 skip / blocked 原因。
3. **PR** — 仓库文件变更必须通过标准 PR 流程提交，不得跳过。仅 GitHub 元数据治理（标签、milestone、标题修正）可走替代流程。
4. **Owner Gate** — 标注 Owner Gate 的 Issue 必须经 PO 裁决后才能执行或关闭。
5. **完成定义** — `Issue completed = PR merged-main + source branch deleted + result written back`。

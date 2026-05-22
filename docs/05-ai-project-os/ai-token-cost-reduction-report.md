# Huayan AI Token 成本降低评估报告

> Status: blocked / data-insufficient
> Language: CN (single-language governance report; CN/EN Pair is future debt)
> Maintainer: Project Owner
> Last updated: 2026-05-22
> Pair: N/A (this report is single-language by nature; bilingual pair deferred)
> Related: #355, #358, #463, #465, #467
> Data window: 2026-05-15 ~ 2026-05-22
> Data source: DeepSeek TUI session API usage log (worker local session)

> **Context note**: This report is a rebaseline of the original PR #367 (2026-05-19).
> Token-budget label governance (#467) and worker usage data export (#465 / #463) are
> follow-up tracks that affect the completeness of this report's measurements.
> The core conclusion — "cannot fabricate real token reduction data" — is preserved.

## 1. 数据口径

- **采集来源**：DeepSeek TUI session metadata（`total_tokens`）
- **样本范围**：session id `2d3841ce-7290-4c83-b06f-208b3c21e988`，覆盖 May 15-19 所有项目任务
- **样本数量**：1 个完整 session（1,090 条消息），约 30+ Issue/PR 操作
- **缺失数据**：DeepSeek API 不提供 per-turn usage 细分（仅 session 级 `total_tokens`），**无法获得 per-task 级真实 token 消耗**
- **是否包含真实 `prompt_tokens` / `completion_tokens` / `total_tokens`**：仅 session 级 total_tokens 为真实数据

## 2. 可获取的真实数据

以下为 DeepSeek TUI session metadata 中直接获取的真实数据：

| 指标 | 值 |
|------|-----|
| Session total_tokens | 605,354,896 |
| Session 总成本 | ~$6.29 USD（~¥44.92 CNY） |
| 覆盖天数 | 8 天（May 15-22） |
| 总消息数 | 1,090 |
| 模型 | deepseek-v4-flash |

## 3. 数据限制

当前 DeepSeek TUI 的 API usage 数据有明确限制：

1. **仅 session 级总量** — API 响应不存储 per-turn `prompt_tokens` / `completion_tokens` 细分
2. **无法按任务拆分** — session 级 total_tokens 包含系统提示词反复加载、compaction overhead、多轮 review 返工等开销，不能直接除以任务数作为 "per-task token"
3. **无法区分 token-budget 级别** — 没有 per-task breakdown，无法统计 S/M/L/XL 各自的消耗
4. **无法提供切实降低比例** — reduction_ratio 需要 baseline vs after 的 per-task 对比，当前无法获得

session total_tokens 中包含大量"无效" token 消耗（系统提示词、compaction 摘要、多轮 ping-pong review 返工），不能直接等同于"有效任务 token"。

## 4. ⚠️ 结论：数据不足以形成达标结论

**无法确认是否达到 ≥30% 目标。**

原因：
- per-task token 消耗数据不可获取
- per-task breakdown 为估算值，不能作为达标结论的依据
- 当前 session 级 total_tokens 包含了规范实施前的开销和 overhead，不具备 baseline vs after 的可比性

## 5. 质量门禁检查

以下门禁在当前 token 成本控制规范中全部保留：

| 门禁 | 是否保留 |
|------|----------|
| Atomic Task Gate | ✅ 是 |
| 本地验证 | ✅ 是 |
| PR 流程 | ✅ 是 |
| Owner Gate | ✅ 是 |
| merged-main + source branch deleted | ✅ 是 |

质量门禁违规次数：**0 次**（截至本报告撰写时）。

## 6. 后续测量条件

要获得可复核的 Token 成本降低评估，必须满足以下条件：

1. **DeepSeek TUI 增加 usage 导出功能** — `deepseek usage export` 输出 per-turn `prompt_tokens` / `completion_tokens` / `total_tokens`，JSON 或 CSV 格式
2. **按任务/批次聚合** — 通过 session 内的消息 ID 或自定义标签将 per-turn usage 关联到具体 Issue/PR/Batch
3. **基线数据采集** — 在 Context Pack 和 token-budget 规则实施前的任务中采集真实 per-task 数据
4. **实施后数据采集** — 在规则实施后的任务中采集同类数据
5. **计算对比** — 按 token-budget 级别汇总，计算 reduction_ratio

**在当前条件下（无 per-turn usage 导出），无法形成达标结论。**

## 7. 后续治理关系

本报告与以下治理任务直接关联，这些任务完成前无法获得完整评估：

| Issue | 说明 |
|-------|------|
| #463 | opencode worker 初始化问题清单 — 包含 token-budget 标签缺失等发现 |
| #465 | worker profile / skills 治理方案 — 影响 usage 数据采集方式 |
| #467 | 补齐 open Issue token-budget 与标签治理 — 提供任务级 budget 标注数据 |

token-budget 标签治理完成后，才能将 Issue/PR 级 budget 标注与实际 usage 关联计算。

## 8. 建议

- 将本报告状态保持为 `blocked / data-insufficient`
- 在 DeepSeek TUI 项目 side 增加 `deepseek usage export` 命令支持
- 推进 #463 / #465 / #467 治理任务，为真实评估建立数据基础
- 具备 per-turn usage 数据后，重新执行评估并更新本报告
- 在此之前，token-budget 规则和 Context Pack 可按规范继续执行，但成本降低幅度不做量化承诺

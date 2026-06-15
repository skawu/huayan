# 行业方案文档审查报告

> Status: support
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-06-15
> Pair: N/A
> Issue: #644、#672

本文记录 `docs/01-product/industry-plans/` 中文行业方案文档的审查结论。本文为质量追溯材料，不作为产品能力承诺；当前能力以 `docs/01-product/capability-map_CN.md`、最新 Issue、PR、代码和测试为准。

## 1. 审查背景

历史版本中部分行业方案文档存在编码损坏、字符残留、章节错字和格式不一致问题，影响第三方阅读和产品方案可信度。#644 和 #672 将该问题收口为文档质量修复任务。

## 2. 审查范围

本次治理范围覆盖以下中文文档：

- cement-biz-plan_CN.md
- chemical-biz-plan_CN.md
- coal-mining-biz-plan_CN.md
- food-beverage-biz-plan_CN.md
- non-ferrous-biz-plan_CN.md
- oil-gas-biz-plan_CN.md
- pharma-biz-plan_CN.md
- power-grid-biz-plan_CN.md
- steel-biz-plan_CN.md
- discrete-manufacturing-biz-plan_CN.md
- transportation-biz-plan_CN.md
- water-biz-plan_CN.md
- review-report_CN.md
- final-review-report_CN.md

## 3. 审查结论

| 项目 | 结论 |
|---|---|
| 编码质量 | 目标是统一为可读 UTF-8 中文。 |
| 文档状态 | 行业方案统一定位为 support 文档。 |
| 事实源关系 | 行业方案不覆盖 `capability-map_CN.md`、Issue、PR、代码和测试。 |
| 产品承诺 | 行业方案仅用于行业理解和样板规划。 |
| 后续门禁 | 应由 `check_text_encoding.py` 检查编码损坏和异常字符。 |

## 4. 统一结构建议

每个行业方案应至少包含：

1. 行业定位。
2. 典型现场对象。
3. Huayan 切入点。
4. 数据与点位建议。
5. 样板页面建议。
6. 不做范围。
7. 验证路径。

## 5. 后续治理要求

- 新增行业方案必须声明 Status、Language、Maintainer、Last updated、Issue。
- 行业方案不得直接承诺生产可用能力。
- 行业方案必须与能力矩阵和当前项目状态保持一致。
- 发现乱码、替换字符、异常问号或平假名残留时，必须阻断 PR。

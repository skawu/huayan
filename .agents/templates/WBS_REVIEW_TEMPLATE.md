# WBS Review Template

> 审查 WBS 结构、边界与语义是否符合 `.agents/rules/wbs-governance.md`。只输出检查结论与需要 Owner Gate 或人工审核的项；不修改 WBS Issue。

## 审查对象

- Parent（TD / Feature / Design Baseline）：
- 被审查 WBS Issue 范围：

## 1. Parent Coverage

- 父级 TD 的目标 / 工作范围 / 交付物 / 门禁是否被下属 WBS 完整覆盖？
- 是否有父级要求没有被任何 WBS 承接？

## 2. Sibling Overlap

- 同父级兄弟 WBS 之间是否存在职责或交付物重复？
- 是否存在局部交叉被误判为重复（参考“局部字段或规则交叉 ≠ 工作包重复”）？

## 3. Missing Work Package

- 是否缺少必要的 WBS（父级要求存在但无承接）？

## 4. Independent Acceptance

- 每个 WBS 是否有独立、可检查的验收判据？
- 是否只用了“在 Gate 中验收”或“产出一个可验收结果”等占位判据？

## 5. Deliverable Overlap

- 两个或更多 WBS 的交付物是否实质重复？
- 是否有应合并或应拆分的交付物？

## 6. WBS / Task 层级错误

- 是否把文件修改、类实现、脚本修改、单项测试、CMake 修改等 Task 粒度内容误建成 WBS？
- 是否有 `DEMOTE_TO_TASK_CANDIDATE`？

## 7. Version / WBS 层级错误

- 是否因工作量大 / 技术复杂 / 做 PoC / 写 ADR / 要测试而误创建 Product Version？
- Product Version 是否真正代表独立可验收的产品能力增量？

## 8. WBS / Gate 层级错误

- 纯 Gate 是否被当作 WBS 正例？
- Gate 是否承担了重新实施前置工作的职责？

## 9. Detailed Design / ADR / PoC / Engineering / Gate 横向职责

- 按“责任 + Deliverable + Acceptance”判断同主题工作是否职责重叠；
- 关键词相同不代表重复；是否存在平行技术方案（应避免）。

## 10. Existing Artifact Coverage

- 是否区分 Authority / Input / Historical Evidence / Existing Implementation？
- 是否把“已有实现 / 历史证据”误判为“已完成 / 当前权威”？
- 覆盖判断是否为 Fully / Partially / Conflicts-Obsolete / Missing 之一？

## 11. 边界判定结论

对每个候选 WBS 给出唯一结构分类：

- KEEP
- MERGE_CANDIDATE
- SPLIT_CANDIDATE
- DEMOTE_TO_TASK_CANDIDATE

## 12. Owner Gate 判断

- 是否涉及产品版本规划 / TD 边界 / 架构事实 / 安全等需要 Owner Gate 的变更？
- 是否需要项目负责人裁决？

## 结论汇总

- 需要人工审核的项：
- 需要 Owner Gate 的项：

# 当前 Pull Request 审查清单

> 本清单是 `.agents/skills/code-review/SKILL.md` 的简明执行辅助，不是第二套 Review 规则。结论、严重度和停止条件以 Code Review Skill 与 Registry `review.pr` route 为准。

## 可审查性

- [ ] PR、关联禅道研发需求/任务或Bug、base SHA 和 head SHA 已记录
- [ ] changed-file count 与完整 patch 可读取
- [ ] Atomic Gate、Owner Gate、依赖和开放冲突状态明确
- [ ] Review 基于当前 head；head 变化后已重新审查

## 范围与正确性

- [ ] 每个 changed file 和主要 hunk 可映射到 Issue 目标/验收
- [ ] 禁止范围和无关重构已检查
- [ ] 正常路径、错误路径、边界条件和兼容性已检查
- [ ] Schema/API/CMake/tests/docs/manifest 等受影响契约已同步

## 验证证据

- [ ] 已读取 Registry `review` profile 和当前 PR Validation Evidence
- [ ] required/task-specific checks 的环境、方法、退出码、Result、Classification、Limitation 可复核
- [ ] FAIL/NOT-RUN/BLOCKED 与 Ready 状态一致
- [ ] CI 状态未被当作完整验证证据

## 条件专项

仅在 changed files 或风险触发时勾选：

- [ ] QML/UI：resource、qmldir、import、状态、启动和视觉证据；涉及 Designer 产品任务、布局/交互及实际用户体验时，必须按 [Designer 产品级设计与实机体验自审 Checklist](DESIGNER_PRODUCT_REVIEW_CHECKLIST.md) 独立判定设计、功能与体验，不以技术门禁代替。
- [ ] CMake/build/package：target、source、resource、dependency、Scope、install、test
- [ ] Dependency：来源、版本、SPDX/许可证、离线性、供应链、Owner Gate
- [ ] Workflow：permissions、secrets、runner、trigger、checkout、外部访问、Owner Gate
- [ ] Security：凭据、注入、路径遍历、日志泄露、敏感数据、不安全默认值
- [ ] Docs/Schema：事实 Owner、元数据、字段、链接和同步

## Findings 与结论

- [ ] Findings 已去重并使用唯一 severity：Blocker / Important / Normal / Info
- [ ] 每项含 ID、Path:Line/对象、事实与影响、证据、Required action、Blocking
- [ ] 结论仅为 BLOCKED / NEEDS-REWORK / NO-BLOCKING-FINDINGS / INCOMPLETE-EVIDENCE
- [ ] `NO-BLOCKING-FINDINGS` 未被表述为批准或合并授权

## Reviewer 行为

- [ ] Reviewer 未修改代码、测试、workflow、Issue/PR 内容或状态
- [ ] Reviewer 未 approve、merge、close 或代替 Owner/PO 裁决
- [ ] Self-review 发现问题后已退出 Review 并返回 Coding 流程

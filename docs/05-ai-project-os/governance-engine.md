# Governance Engine

治理引擎用于对 Huayan 的 Issue、PR、分支、CI、文档和审计记录进行 dry-run 检查。

## 检查范围

- merged-main 完成口径检查
- PR Batch Review 检查
- Issue 重复和过期检查
- Branch Lifecycle 检查
- CI 路径分类检查
- GUI 验收检查
- current-state 同步检查
- 文档编码检查

## 执行原则

V1 阶段默认只输出检查报告和 Action Plan，不自动合并 PR、不删除分支、不关闭 Issue、不直接写 main。真实写操作必须由用户确认。
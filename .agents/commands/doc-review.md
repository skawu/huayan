# 文档审查命令（doc-review）

## 调用 Skill

- `docs-whisperer` 技能
- `code-review` 技能（docs 范围部分）

## 输入

- 变更的 doc 文件列表
- 文档入口点：README.md、README_CN.md

## 执行步骤

1. 运行 `docs-whisperer` 验证 YAML frontmatter、中英对照、索引更新。
2. 运行 `code-review` 的 docs 部分验证范围声明与变更一致。
3. 报告缺失对照、过期 frontmatter 或索引缺口。

## 输出

| 文件 | Frontmatter | 对照 | 索引 |
|------|-------------|------|------|
### 必需操作

## 禁止

- 不修改当前 PR 范围外的文档。
- 不创建新文档而无 Issue 授权。

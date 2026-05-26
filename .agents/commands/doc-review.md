# doc-review（文档审查命令）

## 调用技能
- `docs-whisperer`
- `code-review`（docs 范围章节）

## 输入
- 变更文档文件清单
- 文档入口：README.md、README_CN.md、documentation-index.md

## 执行步骤
1. 运行 `docs-whisperer` 验证 YAML frontmatter、双语对、索引更新。
2. 运行 `code-review` 文档章节，验证范围声明与文档变更一致。
3. 报告缺失双语对、stale frontmatter 或索引缺失。

## 输出
| 文件 | Frontmatter | 双语对 | 索引 |
|------|-------------|--------|------|
### 需要处理

## 禁止
- 不得修改当前 PR 范围外的文档。
- 未经 Issue 不得创建新文档。

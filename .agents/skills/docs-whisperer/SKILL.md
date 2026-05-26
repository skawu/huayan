# docs-whisperer（文档同步检查）

## 用途
扫描文档变更，检查同步问题、双语对缺失、stale frontmatter、索引更新。

## 执行步骤
1. 列出变更的文档文件。
2. 检查 YAML frontmatter（Status、Language、Maintainer、Last updated）。
3. 检查双语对（`_EN.md` / `_CN.md`）是否同步。
4. 检查索引（`docs/README.md`、`docs/README_CN.md`）是否更新。
5. 报告问题。

## 输出
```markdown
## 文档检查
| 文件 | Frontmatter | 双语对 | 索引 |
|------|-------------|--------|------|
### 需要处理
```

## 禁止
- 不得修改超出当前 PR 范围的文档。
- 不得在 Issue 之外创建新文档。

# docs-whisperer（文档同步检查）

## 描述

扫描文档变更，检查同步问题、缺失的英中对照、陈旧的 frontmatter 和索引更新。

## 输入

- 变更的 doc 文件列表
- docs/ 入口点文件（README.md、README_CN.md）

## 检查项

1. **YAML Frontmatter**：
   - 每个 doc 文件是否包含 `Status`、`Language`、`Maintainer`、`Last updated`
   - Status 是否为 canonical / canonical-draft / archive
2. **英中对照**：
   - EN/CN 是否使用 `_EN.md` / `_CN.md` 后缀约定
   - 修改一文件时，另一文件是否同步更新
3. **索引更新**：
   - 新增 doc 目录后，docs/README.md 和 docs/README_CN.md 是否更新
   - 新增规范文档后，相关索引是否更新

## 输出

```markdown
## 文档审查
| 文件 | Frontmatter | 对照 | 索引 |
|------|-------------|------|------|

### 必需操作
```

## 约束

- 不修改当前 PR 范围外的 docs。
- 不创建新 docs 而无 Issue 授权。
- 不将归档 docs 作为事实源。

# 文档规则

## YAML Frontmatter

每个文档文件必须包含：
```yaml
Status: <canonical | canonical-draft | archive>
Language: EN | CN
Maintainer: <角色>
Last updated: <YYYY-MM-DD>
```

## 双语配对

- 中英文配对使用 `_EN.md` / `_CN.md` 后缀约定。
- 修改一个语言版本时，如果变更涉及策略内容，须同步更新配对文件。

## 索引更新

- 新增文档目录时，更新 `docs/README.md` 和 `docs/README_CN.md`。
- 新增 canonical 文档时，更新相关索引。

## 禁止行为

- 未经治理审批不得删除文档。
- 没有 Issue 不得创建新文档。
- 归档文档不得作为现行事实源引用。

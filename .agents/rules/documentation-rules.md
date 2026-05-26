# 文档规则

## YAML Frontmatter

每个文档文件必须包含：
```yaml
Status: <canonical | canonical-draft | archive>
Language: EN | CN
Maintainer: <角色>
Last updated: <YYYY-MM-DD>
```

## 双语对

- EN/CN 使用 `_EN.md` / `_CN.md` 后缀约定。
- 修改某一侧时，如变更涉及策略，则同步更新另一侧。

## 索引更新

- 新增文档目录时，更新 `docs/README.md` 和 `docs/README_CN.md`。
- 新增规范文档时，更新相关索引。

## 禁止

- 未经治理批准不得删除文档。
- 未经 Issue 不得创建新文档。
- 归档文档不得作为当前事实源。

# PR 摘要命令（mr-summary）

## 调用 Skill

- `pr-narrator` 技能
- `docs-whisperer` 技能

## 输入

- 源 Issue 编号
- Git diff 或变更文件列表
- 验证命令输出

## 执行步骤

1. 运行 `pr-narrator` 生成 PR body：范围、不做范围、变更文件、验证。
2. 若文档有变更，运行 `docs-whisperer` 检查中英对照、frontmatter 和索引更新。
3. 合并为完整 PR 描述。

## 输出

完整 PR body，包含 Closes 头、范围、不做范围、变更文件、验证证据、文档同步状态。

## 禁止

- 不伪造验证结果。
- 不包含密钥或内部路径。

# mr-summary（PR 摘要命令）

## 调用技能
- `pr-narrator`
- `docs-whisperer`

## 输入
- 源 Issue 编号
- Git diff 或变更文件清单
- 验证命令输出

## 执行步骤
1. 运行 `pr-narrator` 生成 PR body：范围、不做范围、变更文件、验证。
2. 若文档变更，运行 `docs-whisperer` 检查双语对、frontmatter、索引更新。
3. 合并为完整 PR 描述。

## 输出
完整 PR body（含 Closes 头、范围、不做范围、变更文件、验证证据、文档同步状态）。

## 禁止
- 不得伪造验证结果。
- 不得包含机密或内部路径。

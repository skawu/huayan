# pr-narrator（PR 描述生成）

## 描述

生成清晰的 PR 描述，清晰说明范围、不做范围、变更文件和验证证据。

## 输入

- 源 Issue 编号
- 变更文件列表
- 验证命令输出

## 处理步骤

1. 读取 Issue 范围和不做范围。
2. 运行 `git diff origin/main...HEAD --name-only` 收集变更文件。
3. 验证：所有变更文件在 Issue 允许范围内。
4. 收集验证证据（git diff --check、encoding check 等）。
5. 生成 PR body。

## 输出

```markdown
Closes #N

## 范围

## 不做范围

## 变更文件

## 验证
```

## 约束

- 不伪造验证结果（不写 8/8 passed 而实际 7/8）。
- 不包含机密信息或内部路径。
- PR body 必须与 GitHub `Files changed` 完全一致。

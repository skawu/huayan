---
name: codegraph-first
description: 代码探索工具选择：语义工具优先，search_content 与 git grep 可用，旧禁令已废止
alwaysApply: true
---

# 代码探索工具选择

旧版本禁止 `search_content` 并强制所有内容检索走 `git grep`，这与当前 CodeBuddy 工具链不匹配，已废止。

## 当前规则

- **符号定义、引用、调用关系、影响面**：优先使用 LSP / `code-explorer` / `codegraph` 等语义工具。
- **精确文本、正则、文件路径搜索**：优先使用 `search_content` 或 `search_file`。
- **`git grep`**：可作为只读补充，不再是唯一允许方式。
- **`read_file`**：用于读取已知目标文件；大范围探索先用搜索或语义工具定位，再做精确读取。

## 执行原则

- 工具选择以“当前工具链能否最准确、最低噪声地回答问题”为准。
- 不得因为旧规则禁止某个内置工具而降低效率或绕过可用能力。
- 代码变更后仍可按需执行 `codegraph sync` 保持索引新鲜，但不是所有任务的硬前置。

---
name: codegraph
description: Three-stage code query pipeline for AI Agent codebase navigation — AST grep search, LSP symbol lookup, and LSP reference trace.
---

## Purpose

定义 AI Agent 代码查询的三阶段管线 — AST 搜索、符号检索、引用查找 — 提供标准化的代码库导航能力。Agent 可根据问题类型自主选择阶段组合，避免一次性过度查询。

## When to use

- 需要搜索指定模式下匹配的文件和代码片段（AST grep）。
- 需要查找符号（函数、类、变量）的定义位置和类型。
- 需要追踪符号的引用关系，理解调用链上下文。
- 需要组合多阶段查询以逐步缩小搜索范围。
- 需要对结果进行结构化聚合，辅助决策下一步操作。

## Inputs

| 输入 | 来源 | 说明 |
|---|---|---|
| GitHub Issue | `gh issue view` | 任务范围，指示需要查询的代码区域 |
| 仓库源码 | 本地文件系统 | 被查询的目标代码 |
| LSP 服务器 | 后台 Language Server | 符号检索和引用查找的实时索引 |

## Outputs

| 产出 | 路径/形式 | 验证标准 |
|---|---|---|
| pre_search 结果 | JSON：匹配路径 + 代码片段 + 命中数 | 返回正确匹配的文件列表 |
| find_symbols 结果 | JSON：符号名 + 类型 + 位置 | 返回正确的符号定义位置 |
| trace_references 结果 | JSON：引用列表 + 声明位置 | 返回所有引用且包含声明 |
| codegraph_query 结果 | JSON：各阶段结果 + 聚合元数据 | 按阶段选择组合返回对应结果 |

## Pipeline Overview

```text
Agent Query
    |
    v
+------------------------------------------+
| Stage 1: AST-based File Search           |
| Tool: ast_grep_search                    |
| Scope: 跨语言、跨目录文件级匹配             |
| Output: 匹配文件路径 + 代码片段             |
+---------------------+--------------------+
                      |
                      v
+------------------------------------------+
| Stage 2: Symbol-level Lookup             |
| Tool: lsp_symbols                        |
| Scope: 工作区范围内符号检索                |
| Output: 符号名、类型、位置（文件:行:列）    |
+---------------------+--------------------+
                      |
                      v
+------------------------------------------+
| Stage 3: Cross-reference Navigation      |
| Tool: lsp_find_references                |
| Scope: 符号引用关系查询                   |
| Output: 引用位置列表 + 调用链上下文        |
+---------------------+--------------------+
                      |
                      v
            Result Aggregation
```

## Operations

### 1. pre_search — AST grep query

AST 模式搜索，适用于 Agent 需要通过语法结构定位代码时。

**Parameters:**

| 参数 | 类型 | 必填 | 说明 |
|---|---|---|---|
| `pattern` | string | 是 | AST 匹配模式（使用 $VAR 和 $$$ 通配符，不是正则） |
| `lang` | string | 是 | 目标语言，如 `cpp`, `typescript`, `python` 等 |
| `paths` | string[] | 否 | 限定搜索路径列表，省略则搜索全部 |

**Return format:**

```json
{
  "stage": 1,
  "timestamp": "2026-06-05T10:00:00Z",
  "total_hits": 42,
  "results": [
    {
      "file": "src/core/binding_engine.cpp",
      "snippets": ["// matched code lines..."]
    }
  ]
}
```

**Usage example:**

```text
Agent: 查找所有使用 ast_grep_search 工具的地方

调用: pre_search(pattern="ast_grep_search($$$)", lang="typescript")

结果: 返回 3 个匹配文件，Agent 据此决定下一步
```

### 2. find_symbols — LSP symbol lookup

LSP 符号检索，适用于 Agent 已知符号名或需要枚举工作区符号时。

**Parameters:**

| 参数 | 类型 | 必填 | 说明 |
|---|---|---|---|
| `query` | string | 是 | 符号名或查询字符串 |
| `scope` | string | 否 | `document`（当前文件）或 `workspace`（工作区，默认） |
| `limit` | number | 否 | 最多返回的符号数，默认 50 |

**Return format:**

```json
{
  "stage": 2,
  "timestamp": "2026-06-05T10:00:00Z",
  "total_hits": 12,
  "results": [
    {
      "name": "BindingEngine",
      "kind": "class",
      "location": {
        "file": "src/core/binding_engine.h",
        "line": 25,
        "column": 7
      }
    }
  ]
}
```

**Usage example:**

```text
Agent: 已知 BindingEngine 类是核心组件，需要确认其定义位置

调用: find_symbols(query="BindingEngine", scope="workspace")

结果: 返回 BindingEngine 定义在 src/core/binding_engine.h:25
      Agent 可直接读取该文件或继续追踪引用
```

### 3. trace_references — LSP reference lookup

LSP 引用查找，适用于 Agent 需要理解符号的使用方式和调用链时。

**Parameters:**

| 参数 | 类型 | 必填 | 说明 |
|---|---|---|---|
| `filePath` | string | 是 | 符号所在的源文件路径 |
| `line` | number | 是 | 符号所在行（1-indexed） |
| `character` | number | 是 | 符号所在列（0-indexed） |

**Return format:**

```json
{
  "stage": 3,
  "timestamp": "2026-06-05T10:00:00Z",
  "total_hits": 8,
  "results": [
    {
      "location": {
        "file": "src/core/binding_engine.cpp",
        "line": 142,
        "column": 33
      },
      "is_definition": false
    },
    {
      "location": {
        "file": "src/runtime/tag_service.cpp",
        "line": 67,
        "column": 14
      },
      "is_definition": false
    }
  ],
  "declaration": {
    "file": "src/core/binding_engine.h",
    "line": 25,
    "column": 7
  }
}
```

**Usage example:**

```text
Agent: 需要了解 BindingEngine::evaluate 被哪些地方调用

先调用: find_symbols(query="BindingEngine", scope="workspace")
找到定义位置: src/core/binding_engine.h:25

再调用: trace_references(filePath="src/core/binding_engine.h", line=25, character=7)

结果: 返回 8 个引用位置，包括声明和 7 个使用点
      Agent 据此判断变更影响范围
```

### 4. codegraph_query — Combined query

自然语言查询 + 阶段选择掩码，聚合多阶段结果。当 Agent 需要执行完整的"搜索→定位→追踪"流程时使用。

**Parameters:**

| 参数 | 类型 | 必填 | 说明 |
|---|---|---|---|
| `query` | string | 是 | 自然语言查询描述 |
| `stages` | string | 是 | 阶段选择掩码: `1`, `2`, `3`, `12`, `123` |

**Stage combination meanings:**

| 掩码 | 执行阶段 | 适用场景 |
|---|---|---|
| `1` | 仅 Stage 1 (AST search) | 广谱模式搜索，仅需知道匹配位置 |
| `2` | 仅 Stage 2 (Symbol lookup) | 已知符号名，查找定义位置 |
| `3` | 仅 Stage 3 (Reference trace) | 已有精确位置，追踪引用 |
| `12` | Stage 1 + Stage 2 | 先搜索文件范围，再定位符号 |
| `123` | 全三阶段 | 完整的"搜索→符号→引用"链路 |

**Return format:**

```json
{
  "query": "find all usages of BindingEngine in the codebase",
  "stages": "123",
  "timestamp": "2026-06-05T10:00:00Z",
  "stage1": { /* pre_search result */ },
  "stage2": { /* find_symbols result */ },
  "stage3": { /* trace_references result */ },
  "total_hits_per_stage": {
    "stage1": 5,
    "stage2": 1,
    "stage3": 8
  }
}
```

**Usage example:**

```text
Agent: 需要全面理解 BindingEngine 的代码范围

调用: codegraph_query(query="find BindingEngine class definition and usages", stages="123")

执行链路:
  1. Stage 1: AST grep 搜索 BindingEngine 相关的所有文件 → 5 个匹配
  2. Stage 2: LSP 符号检索定位 BindingEngine 定义 → 1 个结果 (binding_engine.h:25)
  3. Stage 3: 从定义位置追踪引用 → 8 个引用位置

结果: 聚合了 3 个阶段的结果，Agent 获得完整的代码影响范围视图
```

## Agent Decision Flow

Agent 根据查询类型选择阶段组合：

```text
查询类型                    推荐阶段     理由
────────────────────────────────────────────────
纯文本模式搜索               Stage 1     仅需知道匹配位置，无需符号信息
已知符号名查找定义           Stage 2     直接跳转，无需 AST 阶段
理解变量/函数使用范围        Stage 3     已有精确位置，追踪上下游引用
未知符号 + 代码定位          Stage 1→2   先用 AST 缩小范围，再定位符号
完整代码影响分析             Stage 1→2→3 完整链路，适合变更影响分析
宽泛搜索 + 引用追踪          Stage 1→3   跳过符号阶段，直接 AST 命中后追踪引用
包含/导入图遍历              On-demand   不作为默认阶段，Agent 显式请求时执行
```

## Agent-Driven Stage Skipping

管线不强求固定调用顺序。Agent 在以下情况下可跳过 Stage 1：

- 已知目标符号名 → 直接调用 `find_symbols` (Stage 2)
- 已有精确的文件:行:列位置 → 直接调用 `trace_references` (Stage 3)
- 仅需 AST 匹配结果 → 调用 `pre_search` (Stage 1) 即可

## Cross-File Context (On-Demand)

跨文件上下文（include/import 图遍历）不作为默认执行阶段。Agent 在需要理解文件的依赖关系时，可通过显式请求触发 include graph 解析。

**当前实现**: include graph 遍历需要 Agent 直接读取目标文件的 `#include` / `import` 语句并手动追踪，或通过额外的工具调用完成。

## Tool Mapping

| 操作 | 底层工具 | 依赖服务 |
|---|---|---|
| pre_search | `ast_grep_search` | AST grep 引擎 |
| find_symbols | `lsp_symbols` | LSP 服务器 |
| trace_references | `lsp_find_references` | LSP 服务器 |
| codegraph_query | 上述三种的组合调用 | AST + LSP |

## Validation

- `pre_search` 返回结果包含 `total_hits` 字段且 ≥ 0
- `find_symbols` 返回结果包含完整的 `name`, `kind`, `location` 字段
- `trace_references` 返回结果包含 `declaration` 和所有 `results`
- `codegraph_query` 按阶段选择掩码执行，不执行未选择阶段
- 每个操作返回带元数据（stage, timestamp, total_hits）的 Result 对象

## Forbidden

- 不可默认执行 include graph 遍历（仅按需）。
- 不可绕过阶段选择掩码执行额外阶段。
- 不可修改目标源文件（查询是只读操作）。
- 不可缓存查询结果替代实时 LSP 索引。
- 不可将 AST grep 结果当作精确符号定位（应通过 Stage 2 确认）。

## Blocked conditions

- LSP 服务器未运行或未索引工作区。
- AST grep 工具不支持指定语言。
- 查询参数缺失必要字段（如 `pattern` 或 `lang`）。
- 目标路径不存在或无读权限。

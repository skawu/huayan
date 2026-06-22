# CodeGraph 索引查询管线

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Issue: #632
> 本文定义 AI Agent 代码查询的三阶段管线架构，供 AI Worker 和 PO Agent 使用。

---

## 概述

CodeGraph Index 是 Huayan AI Project OS 的**本地代码索引查询管线**，为 AI Agent 提供标准化的代码库导航能力。管线分为三个阶段，每个阶段独立可调用，Agent 根据问题类型自主选择组合：

1. **Stage 1: AST-based File Search** — 基于抽象语法树的文件级模式匹配
2. **Stage 2: Symbol-level Lookup** — 基于 LSP 的符号定义查询
3. **Stage 3: Cross-reference Navigation** — 基于 LSP 的引用关系追踪

管线定义在 `.opencode/skills/codegraph/SKILL.md` 技能文件中，通过 `pre_search`、`find_symbols`、`trace_references` 和 `codegraph_query` 四个操作暴露给 Agent。

---

## 管线架构

```text
Agent Query
    |
    v
+--------------------------------------------------+
| Stage 1: AST-based File Search                   |
| Tool: ast_grep_search                            |
| Scope: 跨语言、跨目录 AST 模式匹配                 |
| Parameters: pattern (AST pattern), lang, paths[] |
| Output: 匹配文件路径 + 代码片段 + total_hits       |
| 适合: 宽谱搜索、模式匹配、初步定位                  |
+------------------------+-------------------------+
                         |
                         v
+--------------------------------------------------+
| Stage 2: Symbol-level Lookup                     |
| Tool: lsp_symbols                                |
| Scope: 工作区范围内符号检索                        |
| Parameters: query, scope (document/workspace),    |
|             limit                                 |
| Output: 符号名 (name)、类型 (kind)、位置           |
|         (file:line:column)                       |
| 适合: 已知符号名查找定义、枚举工作区符号            |
+------------------------+-------------------------+
                         |
                         v
+--------------------------------------------------+
| Stage 3: Cross-reference Navigation              |
| Tool: lsp_find_references                        |
| Scope: 符号引用关系查询                           |
| Parameters: filePath, line, character            |
| Output: 引用位置列表 + 声明位置 (declaration)      |
|         每个引用含 file + line + column           |
| 适合: 理解调用链、变更影响分析、依赖关系追踪        |
+------------------------+-------------------------+
                         |
                         v
              Result Aggregation
          各阶段结果归集为统一 Result 对象
          附带元数据: stage, timestamp, total_hits
```

### 设计原则

| 决策 | 选择 | 理由 |
|------|------|------|
| 查询入口 | 分步调用，支持组合 | 每步结果供 Agent 判断下一步走向，避免一次性过度查询 |
| 结果格式 | 工具原生 + 统一元数据 | 保持工具输出原样以确保准确性，附加阶段号/时间戳/命中数 |
| 查询顺序 | Agent 自主选择 | Agent 根据问题性质跳过不必要阶段 |
| 跨文件上下文 | 可按需（On-Demand） | include graph 属于深度查询，不默认执行 |

---

## 操作参考

### pre_search — AST grep 查询

基于 AST 的模式匹配搜索。使用 `ast_grep_search` 工具执行。

| 参数 | 类型 | 必填 | 说明 |
|------|------|------|------|
| `pattern` | string | 是 | AST 匹配模式。使用 `$VAR`（单节点通配）和 `$$$`（多节点通配）语法，非正则 |
| `lang` | string | 是 | 目标语言代码（如 `cpp`, `typescript`, `python`, `qml` 等） |
| `paths` | string[] | 否 | 限定搜索路径列表，省略则搜索全部 |

**返回格式:**

```json
{
  "stage": 1,
  "timestamp": "2026-06-05T10:00:00Z",
  "total_hits": 42,
  "results": [
    {
      "file": "src/core/binding_engine.cpp",
      "snippets": ["if (expression->evaluate(context)) {", "auto result = engine->bind(tag);"]
    }
  ]
}
```

---

### find_symbols — LSP 符号检索

基于 LSP 的符号定义查询。使用 `lsp_symbols` 工具执行。

| 参数 | 类型 | 必填 | 说明 |
|------|------|------|------|
| `query` | string | 是 | 符号名或查询字符串 |
| `scope` | string | 否 | `document`（当前文件）或 `workspace`（工作区，默认） |
| `limit` | number | 否 | 最多返回符号数，默认 50 |

**返回格式:**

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

符号 `kind` 取值：`class`, `function`, `method`, `variable`, `property`, `enum`, `interface`, `namespace`, `module` 等，取决于 LSP 服务器返回。

---

### trace_references — LSP 引用查找

基于 LSP 的引用关系追踪。使用 `lsp_find_references` 工具执行。

| 参数 | 类型 | 必填 | 说明 |
|------|------|------|------|
| `filePath` | string | 是 | 符号所在的源文件绝对路径 |
| `line` | number | 是 | 符号所在行号（1-indexed） |
| `character` | number | 是 | 符号所在列号（0-indexed） |

**返回格式:**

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
    }
  ],
  "declaration": {
    "file": "src/core/binding_engine.h",
    "line": 25,
    "column": 7
  }
}
```

---

### codegraph_query — 组合查询

自然语言查询 + 阶段选择掩码，聚合多阶段结果。

| 参数 | 类型 | 必填 | 说明 |
|------|------|------|------|
| `query` | string | 是 | 自然语言查询描述 |
| `stages` | string | 是 | 阶段选择掩码: `1`, `2`, `3`, `12`, `123` |

**阶段组合:**

| 掩码 | 执行顺序 | 适用场景 |
|------|----------|----------|
| `1` | 仅 AST search | 广谱模式搜索，仅需知道匹配位置 |
| `2` | 仅 Symbol lookup | 已知符号名，查找定义位置 |
| `3` | 仅 Reference trace | 已有精确位置，追踪引用 |
| `12` | Stage 1 → Stage 2 | 先搜索文件范围，再定位符号 |
| `123` | Stage 1 → Stage 2 → Stage 3 | 完整"搜索→符号→引用"链路 |

**返回格式:**

```json
{
  "query": "find all usages of BindingEngine in the codebase",
  "stages": "123",
  "timestamp": "2026-06-05T10:00:00Z",
  "stage1": {
    "stage": 1,
    "total_hits": 5,
    "results": [/* pre_search results */]
  },
  "stage2": {
    "stage": 2,
    "total_hits": 1,
    "results": [/* find_symbols results */]
  },
  "stage3": {
    "stage": 3,
    "total_hits": 8,
    "results": [/* trace_references results */]
  },
  "total_hits_per_stage": {
    "stage1": 5,
    "stage2": 1,
    "stage3": 8
  }
}
```

---

## 使用示例

### Stage 1 单独使用

**场景:** 需要找到所有涉及 `lsp_find_references` 工具调用的代码片段，但不关心符号定义。

```text
Agent 查询: 查找项目中使用 lsp_find_references 的地方

操作: pre_search(
  pattern="lsp_find_references($$$)",
  lang="typescript"
)

结果:
  total_hits: 3
  [0] file: .opencode/skills/codegraph/SKILL.md
      snippet: "trace_references — LSP reference lookup"
  [1] file: docs/05-ai-project-os/codegraph-index.md
      snippet: "| `trace_references` | `lsp_find_references` |"
  [2] file: .opencode/skills/codegraph/SKILL.md
      snippet: "Operation: trace_references → lsp_find_references"

结论: Agent 确认 lsp_find_references 仅在 codegraph 相关文档中被引用
```

### Stage 2 单独使用

**场景:** 已知符号名 `TagService`，需要找到其定义位置。

```text
Agent 查询: 查找 TagService 类的定义

操作: find_symbols(
  query="TagService",
  scope="workspace"
)

结果:
  total_hits: 1
  [0] name: "TagService", kind: "class"
      location: src/runtime/tag_service.h:15:7

结论: Agent 直接跳转到 tag_service.h:15 读取定义
      无需执行 AST 搜索（Stage 1）或引用追踪（Stage 3）
```

### Stage 3 单独使用

**场景:** 已有精确的符号位置，需要追踪该符号的所有引用。

```text
Agent 查询: 追踪 TagService::updateTag 方法的所有引用

操作: trace_references(
  filePath="src/runtime/tag_service.h",
  line=42,
  character=17
)

结果:
  total_hits: 6
  declaration: src/runtime/tag_service.h:42:17
  references:
    [0] src/runtime/tag_service.cpp:88:5 (definition)
    [1] src/core/binding_engine.cpp:156:21 (usage)
    [2] src/runtime/runtime_manager.cpp:34:14 (usage)
    [3] src/ui/tag_monitor.qml:127:9 (QML usage via context property)

结论: Agent 确认 updateTag 被 3 个文件中的 5 个位置引用
      包括 C++ 后端和 QML 前端
```

### Stage 12 组合使用

**场景:** 需要找到所有 tag 相关的代码，然后定位其中的关键符号。

```text
Agent 查询: 查找 tag 相关的代码和符号定义

操作: codegraph_query(
  query="find all tag-related symbols in the codebase",
  stages="12"
)

执行链路:
  Stage 1: pre_search(pattern="tag", lang="cpp")
    total_hits: 15 个文件包含 "tag"

  Stage 2: 基于 Stage 1 结果，
  已知关键文件: src/runtime/tag_service.h,
               src/core/tag_manager.h
  执行 find_symbols(query="TagService", scope="workspace")
  + find_symbols(query="TagManager", scope="workspace")

结果:
  Stage 1 → 15 个匹配文件
  Stage 2 → 2 个符号定义:
    - TagService @ src/runtime/tag_service.h:15
    - TagManager @ src/core/tag_manager.h:22

结论: Agent 定位到两个核心 tag 相关类，可直接读取定义
```

### Stage 123 完整链路

**场景:** 全面理解 `BindingEngine` 的代码范围，包括所有相关文件和引用关系。

```text
Agent 查询: 完整了解 BindingEngine 的代码影响范围

操作: codegraph_query(
  query="comprehensive analysis of BindingEngine in the codebase",
  stages="123"
)

执行链路:
  Stage 1: pre_search(pattern="BindingEngine", lang="cpp")
    total_hits: 8 个文件
    关键文件: binding_engine.h, binding_engine.cpp,
              runtime_manager.cpp, main.cpp, ...

  Stage 2: find_symbols(query="BindingEngine", scope="workspace")
    结果: BindingEngine (class) @ src/core/binding_engine.h:25
          BindingEngine::evaluate (method) @ binding_engine.h:89
          BindingEngine::bind (method) @ binding_engine.h:112

  Stage 3: 以 Stage 2 定位的 binding_engine.h:25 为锚点
  执行 trace_references(filePath="src/core/binding_engine.h", line=25, character=7)
    total_hits: 12 个引用（含声明）

聚合结果:
  total_hits_per_stage: { stage1: 8, stage2: 3, stage3: 12 }
  涉及文件: 8 个
  符号定义: 3 个（类 + 2 个方法）
  引用总数: 12

结论: Agent 获得 BindingEngine 的完整代码地图
      可用于变更影响分析、重构规划或调试定位
```

---

## Agent 决策流

Agent 根据查询类型选择阶段组合。以下决策流指导 Agent 选择最有效的查询路径：

```text
Agent 收到代码查询需求
    |
    v
问题分类:
    |
    +-- 仅需要文本/模式匹配？ -----> Stage 1 (pre_search)
    |
    +-- 已知符号名，只需定义位置？ -> Stage 2 (find_symbols)
    |
    +-- 已有精确位置，需引用链？ ---> Stage 3 (trace_references)
    |
    +-- 未知范围的搜索？
    |   |
    |   +-- 只需文件级别结果？ -----> Stage 1
    |   |
    |   +-- 需要定位符号？ ---------> Stage 12
    |   |
    |   +-- 需要完整影响分析？ -----> Stage 123
    |
    +-- 宽泛搜索后需追踪引用？ -----> Stage 13
    |   (跳过符号定位，AST 命中后直接追踪)
    |
    +-- 需要跨文件依赖图？ ---------> Stage 1 + On-demand include graph
```

### 决策原则

1. **先窄后宽**: 能直接从 Stage 2 或 Stage 3 开始就不做 Stage 1。
2. **结果驱动**: 每个阶段的结果决定是否进入下一阶段 — 如果 Stage 1 无匹配就不继续。
3. **避免过度查询**: 小范围变更分析优先使用 Stage 3 单独查询。
4. **组合优于单次**: 需要多阶段时优先使用 `codegraph_query` 而非手动串行调用。

---

## 结果聚合格式

每个阶段的结果遵循统一的结构：

| 字段 | 类型 | 说明 |
|------|------|------|
| `stage` | number | 阶段编号（1, 2, 3） |
| `timestamp` | string | ISO 8601 时间戳 |
| `total_hits` | number | 该阶段总命中数 |
| `results` | array | 具体匹配结果列表 |

`codegraph_query` 的聚合结果在上述基础上增加：

| 字段 | 类型 | 说明 |
|------|------|------|
| `query` | string | 原始查询字符串 |
| `stages` | string | 阶段选择掩码 |
| `stage1`/`stage2`/`stage3` | object | 各阶段独立结果 |
| `total_hits_per_stage` | object | 各阶段命中数汇总 |

---

## 跨文件上下文

跨文件上下文（include/import 图遍历）不作为管线默认阶段。Agent 在以下场景中可显式请求：

- 需要理解源文件的依赖关系树
- 重构前需要评估包含链影响
- 查找间接引用（通过头文件链传递的符号使用）

**当前实现方式**: Agent 通过读取目标文件的 `#include` / `import` 语句后手动追踪，或使用其他工具完成 include graph 解析。本管线不内置 include graph 遍历能力。

---

## 工具映射

| Skill 操作 | 底层 OpenCode 工具 | 依赖服务 |
|---|---|---|
| `pre_search` | `ast_grep_search` | AST grep 引擎（语言级） |
| `find_symbols` | `lsp_symbols` | LSP 服务器（需运行） |
| `trace_references` | `lsp_find_references` | LSP 服务器（需运行） |
| `codegraph_query` | 上述三种的组合调用 | AST + LSP |

> **注意**: `ast_grep_search` 和 LSP 工具是 OpenCode 内置工具。本技能文件不实现这些工具，而是定义其组合调用规范。

---

## 与 AI Project OS 的关系

| 关系 | 说明 |
|------|------|
| 所属层面 | Tool Adapter — 代码查询适配器 |
| 注册位置 | `tool-adapter-registry.md` |
| 技能文件 | `.opencode/skills/codegraph/SKILL.md` |
| 调用者 | AI Worker、Code Review Agent |
| 依赖 | LSP 服务器、AST grep 引擎 |

---

## 相关文档

- `docs/05-ai-project-os/tool-adapter-policy.md` — 工具适配器治理策略
- `docs/05-ai-project-os/tool-adapter-registry.md` — 工具适配器注册表
- `docs/05-ai-project-os/tool-adapter-operation-playbook.md` — 工具适配器执行手册
- `.opencode/skills/codegraph/SKILL.md` — CodeGraph 技能文件
- `openspec/changes/v0-1-1-0-supplement/design.md` §1 — 设计文档
- `openspec/changes/v0-1-1-0-supplement/specs/codegraph-index/spec.md` — 规格文档

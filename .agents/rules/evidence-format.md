---
name: evidence-format
description: Standardized evidence format templates for Huayan task verification, with task-type variants.
---

## Purpose

每个 Huayan 任务完成后必须产出标准化验证证据。本模板定义了四种任务类型的证据格式，确保证据的可审计性和可复现性。

## Mandatory Fields

每个证据条目必须包含以下 6 个字段：

| 字段 | 说明 |
|------|------|
| 路径 | 证据文件路径（`.omo/evidence/` 下） |
| 任务类型 | 代码类 / 文档类 / 治理类 / 调研类 |
| 验证工具 | 使用的命令或工具 |
| 预期结果 | 验证通过的预期条件 |
| 实际结果 | 命令或工具的实际输出摘要 |
| 通过/失败 | PASS / FAIL |

## Task-Type Templates

### 代码类

适用场景：C++/QML 代码修改、新增功能、bugfix。

```markdown
## 证据：{task-id}

- **路径**: `.omo/evidence/{task-id}.txt`
- **任务类型**: 代码类
- **验证工具**: `cmake --build build` / `ctest` / `lsp_diagnostics`
- **预期结果**:
  - 构建成功（exit code 0）
  - 全部测试通过
  - LSP 零错误
- **实际结果**:
  - 构建：{exit code} / {错误摘要}
  - 测试：{N}/{N} passed
  - LSP：{N} errors
- **通过/失败**: PASS / FAIL
```

### 文档类

适用场景：README、文档、注释、markdown 修改。

```markdown
## 证据：{task-id}

- **路径**: `.omo/evidence/{task-id}.txt`
- **任务类型**: 文档类
- **验证工具**: `grep` / diff review / encoding check
- **预期结果**:
  - 术语一致性：关键术语无矛盾
  - diff 范围：仅包含任务范围内的文件
  - 编码检查通过
- **实际结果**:
  - 术语一致性：{N} 处检查，无矛盾
  - diff 范围：{N} 个文件，符合范围
  - 编码检查：PASS / FAIL
- **通过/失败**: PASS / FAIL
```

### 治理类

适用场景：AGENTS.md、spec.md、governance 规则变更。

```markdown
## 证据：{task-id}

- **路径**: `.omo/evidence/{task-id}.txt`
- **任务类型**: 治理类
- **验证工具**: `grep` / cross-reference consistency check
- **预期结果**:
  - 规则变更对比：新旧规则一致且完整
  - cross-reference grep 零矛盾
  - 双语同步（CN/EN）一致
- **实际结果**:
  - 规则变更对比：{变更摘要}
  - cross-reference：{N} 处检查，{N} 处一致
  - 双语同步：{CN/EN 文件数} 对同步
- **通过/失败**: PASS / FAIL
```

### 调研类

适用场景：技术调研、方案评估、依赖分析。

```markdown
## 证据：{task-id}

- **路径**: `.omo/evidence/{task-id}.txt`
- **任务类型**: 调研类
- **验证工具**: 来源引用 / 对比分析
- **预期结果**:
  - 调研结果摘要清晰
  - 来源引用完整（官方文档、社区资源）
  - 结论明确（推荐/不推荐/需进一步验证）
- **实际结果**:
  - 调研摘要：{摘要}
  - 来源引用：{N} 个来源
  - 结论：{结论}
- **通过/失败**: PASS / FAIL / NEEDS-FURTHER
```

## Standards

- 证据文件统一存放在 `.omo/evidence/` 目录下。
- 文件名格式：`{task-id}.txt` 或 `{task-id}.md`。
- 每个证据文件必须包含至少一个完整的模板条目。
- 多个验证步骤可在同一证据文件中以多个模板条目记录。
- 证据是 PR review 和 audit 的强制性输入。

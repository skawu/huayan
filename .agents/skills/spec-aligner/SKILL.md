---
name: spec-aligner
description: Align Huayan implementation with OpenSpec/BMAD/Spec Kit specifications, converting fuzzy requirements into structured scope documents with acceptance criteria.
---

## Purpose

将模糊需求、Issue 描述或外部规范文档（OpenSpec、BMAD、Spec Kit）转化为结构化范围文档，明确背景、目标、范围（In Scope）、不做范围（Out of Scope）、影响模块、验收标准、风险和开放问题。确保实现与规范严格对齐，防止范围蔓延、实现偏差和交付物与需求不匹配。

核心价值：
- 将一句话需求或外部规范抽象转化为可开发、可测试、可验收的完整范围定义。
- 在开发启动前消除需求歧义，减少返工。
- 为 Issue 拆分（issue-splitter）和 PR 复核（pr-review）提供结构化输入。

## When to use

- Issue 描述模糊、缺少验收标准，需要澄清并结构化后才能进入开发。
- 外部规范（OpenSpec、BMAD、Spec Kit）需要与 Huayan 代码库对齐，检查实现是否偏离规范。
- 新功能设计阶段需要输出正式范围文档供 PO/Owner 审批。
- PR Review 时发现实现与 Issue 范围不一致，需要回归对齐。
- Epic / Parent Task 拆分为 Atomic Task 之前，需要先明确每个子任务的范围边界。
- 多个 Issue 之间存在范围重叠或冲突，需要统一范围定义。

## Inputs

| 输入 | 来源 | 说明 |
|---|---|---|
| 原始需求文本 | GitHub Issue、OpenSpec 文件、BMAD 规范、Spec Kit 文件 | 需求的核心描述，可能为自然语言或结构化规范 |
| 受影响的模块/文件列表 | `docs/zh-CN/04-系统架构/`、`git grep` | 需要分析变更对哪些模块产生冲击 |
| 已有规范文档 | Git/Issue/PR 历史、当前 OpenSpec/BMAD/Spec Kit 文件 | 历史范围只作差异证据，当前规范以受控文件为准 |
| 项目架构信息 | `CMakeLists.txt`、`resources.qrc`、`qmldir` | 确定 QML 组件、C++ 模块、CMake target 的约束 |

## Outputs

| 产出 | 路径/形式 | 验证标准 |
|---|---|---|
| 结构化范围文档 | GitHub Issue comment（Markdown） | 包含背景、目标、In Scope、Out of Scope、影响模块、验收标准、风险、开放问题共 8 个部分 |
| 范围差异分析 | GitHub Issue comment | 与旧版规范逐项对比，标注新增/变更/删除 |
| 验收标准清单 | 范围文档中的「验收标准」小节 | 每条标准可验证（可测试或可观察），无模糊措辞 |
| 影响面矩阵 | 范围文档中的「影响模块」小节 | 列出所有受影响的文件路径、CMake target、QML 组件 |

## Steps

1. **读取需求源**：从 GitHub Issue、OpenSpec 文件、BMAD 规范或 Spec Kit 文件中提取原始需求文本。
   - 命令：`gh issue view <issue> --json title,body`
   - 若为外部规范文件，读取并解析其结构化字段。

2. **提取核心要素**：识别需求的背景/动机、隐含的目标、显式列出和未明确的功能点。
   - 使用 `git grep` 搜索相关模块/文件以辅助判断范围影响。
   - 将模糊描述（如"优化性能"、"增强体验"）转化为具体可评估的目标。

3. **明确不做范围（Out of Scope）**：与 In Scope 同等重要，列出明确不包含的功能。必须覆盖：
   - 未来迭代中才考虑的功能。
   - 技术上可行但业务上不需要的功能。
   - 依赖尚未就绪而暂时搁置的功能。

4. **分析影响面**：列出所有可能受影响的模块、文件路径、CMake target 和 QML 组件。
   - 检查 `CMakeLists.txt` 确认 target 依赖。
   - 检查 `resources.qrc` / `qmldir` 确认 QML 组件注册关系。

5. **定义验收标准**：将每个 In Scope 项转化为可验证的验收标准。
   - 每条标准必须是可测试或可观察的，禁止模糊措辞（如"看起来好"、"体验流畅"）。
   - 验收标准覆盖：功能正确性、边界条件、错误处理、性能阈值（如适用）。

6. **识别风险与开放问题**：
   - 技术风险：依赖不成熟、性能瓶颈、架构冲突。
   - 合规风险：许可证冲突、安全边界、API 密钥。
   - 开放问题：需求本身未澄清的点、需要 Owner 裁决的决策。

7. **回写与确认**：
   - 将范围文档写入源 Issue comment。
   - 若存在旧版规范，附加差异分析表。
   - 请求 PO 或 Owner 在 Issue 中确认范围文档后方可进入开发或拆分步骤。

## QA Scenarios

### Scenario: Issue 描述只有一句话"支持趋势图"

- **Preconditions**: Issue 标题为"支持趋势图"，正文无验收标准，无范围边界。
- **Steps**:
  1. 从 Issue 提取原始描述。
  2. 分析需求：背景（工业场景需要监控数据趋势）、目标（支持折线图/柱状图/实时/历史趋势）。
  3. 明确 In Scope（折线图、实时刷新、时间范围选择、多 tag 叠加）和 Out of Scope（3D 图表、在线编辑、PDF 导出、饼图/雷达图）。
  4. 列出影响模块：`shared/charts/`、Runtime DataBridge、Designer 属性面板。
  5. 定义 6 条以上可验证验收标准：能加载时间序列数据并渲染折线图、支持缩放/平移、支持多 Y 轴、数据更新时图表刷新、空数据时显示占位提示、非法数据时显示错误提示。
  6. 回写范围文档到 Issue comment。
- **Expected Result**: Issue 获得完整 8 部分范围文档，所有验收标准可测试，可被 issue-splitter 拆分为多个 Atomic Task。
- **Evidence**: 范围文档 Markdown（Issue comment link）、影响模块列表。

### Scenario: 实现偏离了 OpenSpec 规范定义的接口契约

- **Preconditions**: OpenSpec 规范定义了 `getTrendData(start, end, tags)` 接口，代码实现使用 `fetchTrend(tag, from, to)`，参数名和顺序不一致。
- **Steps**:
  1. 读取 OpenSpec 规范中的接口定义和代码中的实际实现。
  2. 逐字段对比接口签名：参数名、类型、顺序、返回值。
  3. 生成差异分析表，标注每个差异字段。
  4. 在范围文档中提出纠正方案：按规范修改代码（推荐）或申请更新规范（需 Owner 审批）。
  5. 回写差异分析和纠正方案到 Issue。
- **Expected Result**: 接口实现与规范一致，或规范经 Owner 审批后更新。差异分析表作为决策依据归档。
- **Evidence**: 规范-实现对比表、纠正后 diff、Issue comment link。

### Scenario: PR Review 发现实现超出 Issue 范围

- **Preconditions**: Issue 要求"添加 tag 过滤功能"，PR 额外实现了 tag 排序和 tag 分组。
- **Steps**:
  1. 读取 Issue 范围文档（如有）或原始描述。
  2. 对比 PR diff 与 Issue 范围，识别超出项。
  3. 生成差异分析：标注哪些变更是 In Scope、哪些是超范围（Scope Creep）。
  4. 建议将超范围变更拆出到独立 Issue 或补充到范围文档后重新评估。
  5. 回写分析结果到 PR comment。
- **Expected Result**: PR 仅包含 Issue 定义范围内的变更；超范围变更被拆分为独立 Issue 或经审批后纳入范围。
- **Evidence**: Scope Creep 分析表、拆分后的新 Issue 链接。

## Forbidden

- 不可在没有确认范围文档的情况下直接开始开发。
- 不可将模糊验收标准写入范围文档（如"体验好"、"性能高"）。
- 不可跳过 Out of Scope 定义——范围蔓延是最大的工程风险之一。
- 不可在 PO/Owner 未确认范围文档时进入拆分或开发步骤。
- 不可在发现实现偏离规范时不报告、不纠正、直接合并。

## Blocked conditions

- 需求源无法读取（Issue 已删除、外部规范文件不可访问）。
- 需求过于模糊以至于无法提取任何具体目标（需退回澄清）。
- 影响模块涉及 Owner Gate 但无 Owner 裁决意见。
- 与现有规范存在不可调和冲突且无决策权限。

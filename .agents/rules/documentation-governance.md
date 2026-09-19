# 文档治理执行规则

适用于所有新增、修改、迁移、翻译和归档文档的 Agent。文档治理中央事实源为 `docs/manifest.yaml`、`tools/docs/rules.json` 和 `docs/zh-CN/00-文档治理/`。

## 强制规则

1. 新的长期正式文档只进入 `docs/zh-CN/00-文档治理` 至 `13-过程产物`、对应受控译文目录或规定的代码旁 README；其中 `13-过程产物` 只承接"非正式事实源但需长期可追溯"的过程产物（TD/WBS 矩阵、审查/复审报告、思维导图、迁移实施方案），不得承载正式事实源。
2. 不得向旧 `docs/00-project`～`07-release`、`docs/architecture`、`docs/huayan` 新增长期正式文档。
3. 读者可见状态必须使用文档所在语言；机器状态码只用于元数据与自动化。
4. 正式文档必须使用统一 YAML、文档控制表、正文外壳、专用骨架和修订记录。
5. `tools/docs/rules.json` 登记的 `retired_roots` 禁止恢复或新增长期内容。
6. 同一事实只能有一个 `effective + canonical` 来源。
7. API、事件、数据字段、配置项、构建目标和测试清单以机器源为准。
8. 任务、进度、交接、单次评审意见、next-actions 和执行日志进入 GitHub Issue/PR。
9. 在事实冲突未裁决前不得机械搬运或翻译。

文档任务按以下治理链执行：

```text
AGENTS.md
→ registry 的 docs.formal route
→ 文档治理 Rule
→ docs/README.md
→ 当前任务
→ 被治理文档及其上位事实源
```

格式修复不得顺带改变产品语义。字段级事实以 Schema、代码、CMake 和测试为准。

## 必须验证

```bash
python tools/docs/render_control_header.py --check
python tools/docs/validate_docs.py --changed-base origin/main
python tools/docs/inventory.py
```

验证失败必须修正；不得删除或跳过 `DOC-INV-01`～`DOC-INV-04` 的测试。

## Knowledge Preservation（迁移 / 重构）

文档迁移、重构、合并或降权时，**仅证明新文档内部自洽不构成通过条件**。

对被替代来源中的每一项**稳定语义**，必须逐项形成并保留三选一裁决证据：

- `migrated`：已迁移，并给出新文档中的确切落点；
- `explicitly-retired`：已明确废弃，并给出废弃理由与裁决出处；
- `replaced-by`：已由他处承继，并给出替代事实源的指针。

稳定语义指产品定义与边界、场景与行业架构、模型与资产关系、架构裁决、冻结 UI/交互、AI Governance 规则等长期有效事实。

动态计划、当前进度、进行中任务与已过时事实可以退出，但必须与稳定语义**分开裁决**，不得混入同一条 `explicitly-retired` 结论，也不得以"计划已过期"为由省略稳定语义的裁决。

裁决证据须随迁移输出一并留痕（迁移台账或 GitHub Issue/PR），供后续复核；无法给出上述任一裁决的语义项，须停止该次迁移并回写事实缺口，不得先合入后补齐。

## 迁移输出

每个事实主题簇必须同时更新：

- 新文档内容；
- 旧内容裁决；
- `docs/manifest.yaml`；
- 入口和链接；
- 迁移台账（含 Knowledge Preservation 逐项裁决）；
- 机器源一致性证据；
- 译文影响；
- GitHub Issue/PR。

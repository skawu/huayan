# 文档治理执行规则

适用于所有新增、修改、迁移、翻译和归档文档的 Agent。文档治理中央事实源为 `docs/manifest.yaml`、`tools/docs/rules.json` 和 `docs/zh-CN/00-文档治理/`。

## 强制规则

1. 新的长期正式文档只进入 `docs/zh-CN/00-文档治理` 至 `12-用户文档`、对应受控译文目录或规定的代码旁 README。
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

## 迁移输出

每个事实主题簇必须同时更新：

- 新文档内容；
- 旧内容裁决；
- `docs/manifest.yaml`；
- 入口和链接；
- 迁移台账；
- 机器源一致性证据；
- 译文影响；
- GitHub Issue/PR。

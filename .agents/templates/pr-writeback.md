# PR Write-back 回写模板

> 用途：创建或更新 PR 时，统一写入范围、验证和风险信息。

关闭 #<Issue编号>

## 范围

- <本 PR 做了什么>

## 不做范围

- <本 PR 明确不做什么>

## 变更文件

| 文件 | 说明 |
|---|---|
| `<path>` | <变更说明> |

## 验证证据

| 命令 | 结果 | 分类 |
|---|---|---|
| `python tools/ai-governance/check_text_encoding.py` | PASS / FAIL / NOT-RUN | 文本编码 |
| `python tools/ai-governance/check_agent_assets.py` | PASS / FAIL / NOT-RUN | Agent 资产 |
| `python tools/ai-governance/check_pr_writeback.py` | PASS / FAIL / NOT-RUN | PR 回写模板 |

## Owner Gate

- 状态：not-required / required / pending / blocked
- 依据：<说明>

## 风险与回滚

- 风险：<无或具体风险>
- 回滚：revert 本 PR 即可回滚 / <其他说明>

## Review 请求

- 需要人工复核：是 / 否
- 需要专项复核：无 / 安全 / 架构 / 许可证 / 发布 / CI workflow

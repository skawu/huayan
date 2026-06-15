# Atomic Task Plan 回写模板

> 用途：Atomic Task Gate 通过后，回写可执行计划。

## 任务结论

- Issue：#<编号>
- Atomic Task Gate：PASS / BLOCKED
- Owner Gate：not-required / required / pending / blocked

## 执行范围

| 项 | 内容 |
|---|---|
| 目标 | <一句话目标> |
| 涉及模块 | <模块或目录> |
| 预计变更文件 | <文件清单> |
| 不做范围 | <明确排除项> |

## 执行步骤

1. <步骤一>
2. <步骤二>
3. <步骤三>

## 验收标准

- [ ] <可验证标准一>
- [ ] <可验证标准二>
- [ ] <可验证标准三>

## 验证命令

```bash
python tools/ai-governance/check_text_encoding.py
python tools/ai-governance/check_agent_assets.py
python tools/ai-governance/check_pr_writeback.py
```

## 风险与阻断

- 风险：<无或具体风险>
- 阻断：<无或具体阻断>
- 降级方案：<必要时填写>

## 回写要求

- PR 必须引用本 Issue。
- PR 必须包含范围、不做范围、变更文件、验证证据。
- 验证失败必须分类并写回。

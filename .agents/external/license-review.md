# 外部工具许可证审查

> 状态：规范草案
> 语言：中文（许可证标识、SPDX ID 保留英文）
> 维护人：Project Owner
> 最后更新：2026-05-26

## 审查表

| 工具 | 声明许可证 | SPDX | 兼容 | 备注 |
|------|-----------|------|------|------|
| superpowers | MIT | MIT | 是 | 完全兼容。 |
| @fro.bot/systematic | MIT | MIT | 是 | 完全兼容。 |
| ui-ux-pro-max-skill | MIT | MIT | 是 | 完全兼容。 |
| @tarquinen/opencode-dcp | AGPL-3.0 | AGPL-3.0-only | 有条件 | Copyleft。使用时需法务审查。 |
| opencode-supermemory | 无 | NOASSERTION | 否 | 无 LICENSE 文件。保留所有权利。 |
| oh-my-openagent | 无 | NOASSERTION | 否 | 无标准许可证声明。 |

## 行动项

- [ ] AGPL-3.0 法务审查（opencode-dcp，Owner Gate）。
- [ ] 评估 opencode-mem（MIT，本地）作为 opencode-supermemory 替代。
- [ ] 关注 oh-my-openagent 未来许可证声明。
- [ ] Worker 不得修改配置。

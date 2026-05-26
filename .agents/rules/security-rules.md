# 安全规则

## 机密信息

禁止提交：API 密钥、令牌、证书、密码、生产配置或客户数据。

## 代码安全

- 防止命令注入——所有传入 shell 命令的用户输入必须做安全过滤。
- 防止路径遍历——读写文件时验证路径合法性。
- 日志中不得包含凭证信息。

## 外部访问

- MCP server 配置、凭证、webhook、网络权限需要 Owner Gate 审批。
- 外部 Skill/Plugin 使用前需要 Owner Gate 审批。
- Worker 不得将外部工具加入项目默认配置。

## 许可证

- 禁止引入 GPL-only 或 Commercial-only 依赖（除非 Owner Gate 明确授权）。
- 新增依赖的许可证必须在 PR merge 前完成验证。

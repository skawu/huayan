# 示例：PR 安全审查

## 场景

PR 新增 MQTT 连接辅助类并修改 CMakeLists.txt 链接新依赖。

## 输入素材

- PR diff
- 新增：shared/core/protocol/MqttConnector.cpp（示例路径）
- 修改：CMakeLists.txt
- 新依赖：mqtt-client（示例 — 许可证未验证）

## 调用 Skill

- `security-buddy`

## 执行步骤

1. 密钥扫描：硬编码的 broker URL、密码、Client ID。
2. 配置检查：.env 或生产配置文件。
3. 日志泄漏检查：日志中的凭据。
4. 许可证检查：GPL-only / Commercial-only 依赖。
5. 命令注入和路径遍历检查。

## 预期输出

| 检查项 | 状态 | 发现 |
|--------|------|------|
| 密钥 | 通过 | 无硬编码凭据 |
| 许可证 | 示例 | 需根据实际依赖验证 |

## 禁止

- 发现密钥或 GPL-only 依赖时不批准 — 上报并轮换。
- 不提交密钥。

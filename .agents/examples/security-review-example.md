# 示例：PR 安全审查

## 场景
PR 添加 MQTT 连接辅助类并修改 CMakeLists.txt 链接新依赖。

## 输入材料
- PR diff
- 新文件：shared/core/protocol/MqttConnector.cpp（示例路径 — 未验证）
- 修改文件：CMakeLists.txt
- 新依赖：mqtt-client（示例 — 许可证未验证）

## 调用技能
- `security-buddy`

## 执行步骤
1. 机密扫描：硬编码 broker URL、密码、客户端 ID。
2. 配置检查：.env 或生产配置。
3. 日志泄漏检查：凭据是否出现在日志中。
4. 许可证检查：GPL-only / Commercial-only（示例 — 按实际依赖验证）。
5. 命令注入和路径遍历检查。

## 预期输出
| 检查项 | 状态 | 发现 |
|--------|------|------|
| 机密 | 通过 | 无硬编码凭据 |
| 许可证 | 通过 | 按实际依赖验证 |

## 禁止
- 发现机密或 GPL-only 依赖不得批准。
- 不得提交机密 — 报告并要求轮换。

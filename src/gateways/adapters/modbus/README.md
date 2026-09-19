# Hy Modbus Adapter

Status: skeleton

This adapter will convert Modbus data to `huayan::Gateway::HyProtocolMessage`.

Rules:

- Standard C++ core first.
- Do not introduce UI logic.
- Do not write directly to TagService.
- Publish normalized protocol messages through HyGatewayRuntime.
- Third-party dependency selection must pass license review before implementation.

## 与进程内适配层的关系（`#2745` P1-8 ②；裁定 D81-a：**两侧保留 + 互引**）

- 本目录属**网关侧骨架**：面向 `huayan::Gateway::HyProtocolMessage` 与本仓网关运行时（`HyGatewayRuntime`）。
- 同名能力在**进程内适配层** `src/adapters/modbus/` 亦有占位（该层由 `hy_adapters` 目标承载，
  现有实现为 `mock-sparkplug/`、`mqtt-bridge/`）。
- 本 README 已在迁移台账 `.github/documentation-restructuring/migration-ledger/ledger-code-adjacent-02.csv`
  登记为 **`retain`（原位保留）**。
- **两侧并存为已知状态；"权威实现层"待 HR-02 裁定**（`#2745` P1-8）。
  在此之前：**不得删除任一侧、不得新增实现**；对侧说明见 `src/adapters/modbus/README.md`。

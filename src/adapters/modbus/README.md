# Hy Modbus 适配器（`src/adapters/` 进程内适配层）

Status: **skeleton**（规划占位；无实现，目录当前仅含 `.gitkeep`）

## 规划依据
- `TD01-WBS01-能力-架构映射矩阵.md`（现位于 `docs/zh-CN/13-过程产物/`）：
  能力族 **`adapter.modbus/mqtt/opcua`** =「适配域服务 — 协议会话、外部地址映射、命令适配」，
  并在 V0.4.x / V0.5.4.0 等条目中被列为外部边界能力。
- `ADR-HY-006-源码目录与进程边界.md`：`src/` 进程内源码目录边界。

## 分层现状（消歧登记；**权威层待 HR-02 裁定**）
| 位置 | 角色 | 现状 |
|---|---|---|
| **`src/adapters/*`（本层）** | 进程内适配器实现层，由 `src/adapters/CMakeLists.txt` 的 **`hy_adapters`** 目标承载 | `modbus/`、`opcua/` 为**占位**；已有实现：`mock-sparkplug/`、`mqtt-bridge/` |
| `src/gateways/adapters/*` | 网关侧适配器**骨架**（README 声明将数据转换为 `huayan::Gateway::HyProtocolMessage`） | 已由迁移台账 `.github/documentation-restructuring/migration-ledger/ledger-code-adjacent-02.csv` 登记为 **`retain`（原位保留）** |
| `src/gateways/{modbus,opcua}/` | 网关侧**服务实现**（含 `CMakeLists.txt` / `Dockerfile` / `src/`） | 已有实现 |

⇒ **待定**：Modbus 适配器的**权威实现层**（本层 vs 网关侧骨架 vs 网关服务）尚未裁定（`#2745` P1-8）。
本 README 只登记规划依据与现状，**不做实现层裁决、不新增实现**。

## 规则
- 新增实现前必须先确认上表"权威实现层"口径（`#2745` P1-8，待 HR-02）；
- 对侧说明见 `src/gateways/adapters/modbus/README.md`（其已含互引节；按裁定 **D81-a「两侧保留 + 互引」**，**不得删除任一侧**）；
- 本目录不得存放产品事实源文档；实现完成后请以 `hy_adapters` 目标接入（沿用 `src/adapters/CMakeLists.txt` 范式）。

# examples/projects 目录说明

- `v1/`：V1 正式样例目录（主样例 + 场景样例）
- `regression/`：回归验证样例目录
- `experimental/`：实验或临时样例目录

约束：
1. 正式发布只消费 `v1/` 目录样例。
2. 回归脚本默认消费 `regression/` 和 `v1/` 的固定入口。
3. `experimental/` 内容不得混入 V1 正式样例链路。

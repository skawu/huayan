# 华颜 V1 正式样例目录

本目录用于 V1.0.0.0 的正式样例资产，分为两类：

- 主样例：`huayan-v1-baseline.huayan.json`
- 场景样例：`scenarios/*.huayan.json`（不少于 5 个工业场景）

使用规则：

1. Runtime install 后目录必须能直接加载这些样例。
2. Designer 支持打开时，优先以主样例和场景样例作为演示与编辑基线。
3. 本目录不放 regression/experimental 样例。
4. 场景样例的批量验证入口为 `tools/validation/regression/Invoke-V1SampleProjects.ps1`。

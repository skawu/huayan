# TD-03 WBS-06 — ProjectDocument Candidate Contract Fixtures (`candidate-1.0.0`)

> **Canonical 1.0.0 contract fixtures (test-only).** 本目录实例化 TD-03 WBS-01~05 已冻结的
> ProjectDocument canonical `1.0.0` 样本、正/反契约 case、compatibility oracle 与
> WBS-04 recovery six-case oracle。自 TD-03 Parent #1314 first unified machine landing
> （#2199，canonical `1.0.0` 已 landing 到 `schemas/project-document.schema.json` 与
> `ProjectRepository`）起，本目录为 canonical `1.0.0` 的收敛测试资产：身份 token 已收敛为合法
> 虚构 lowercase RFC 9562 UUIDv4，VersionRequirement 按 ADR-HY-015 `EXACT|RANGE` grammar 表达。
> 供 **TD-16 WBS-04** (#1421) 与 **TD-18 PoC-1** (#1436) 直接消费。
>
> **仍是 test-only，不复制进正式文档/Schema examples。** 当前 `schemas/project-document.schema.json`
> 即 canonical `1.0.0` machine contract；legacy `project.schema.json` 与 `examples/**/*.hy` 仅为
> Existing/legacy evidence，不得反向定义本目录 fixture。

## 边界（#1346 comment `5355221486`）

- 本目录**不修改** `schemas/**`、`src/**`、`CMake*`、`.agents/**`、既有 `tests/unit/**`、`examples/**`；
- 本目录**不宣告**当前 machine schema 已是 canonical `1.0.0`；
- 只有 WBS-01~06 全部 Final Gate 后，由 TD-03 Parent #1314 另行执行 **first unified machine landing**，
  canonical `1.0.0` 才成为当前 canonical machine write identity。

## 树结构

```
tests/contracts/project-document/candidate-1.0.0/
├── README.md
├── manifest.json
├── valid/        # persistence-valid candidate samples
├── invalid/      # single-fault negative cases (syntax/schema/semantic/gate)
├── legacy/       # pre-canonical controlled migration input
├── compatibility/# frozen four-level outcome {COMPATIBLE, MIGRATION_REQUIRED, BREAKING, UNSUPPORTED} + D7 UNRESOLVED as fail-closed assessmentState
└── recovery/     # WBS-04 fixed 6 recovery decisions
```

## 数据来源

- WBS-01 ProjectDocument 7-envelope / 4 required root / closed core
- WBS-02 EngineeringContent exactly 12 domains
- WBS-03 ReferenceSpec / root references / content.resources / no-latest / integrity
- WBS-04 RevisionEnvelope / atomic-save / recovery 6 decisions
- WBS-05 SchemaVersion MAJOR.MINOR.PATCH / four-level outcome / D7 Unresolved

所有工程/对象/资源值为完全虚构（fictional/generic），不含真实业务项目、设备、点位或客户数据。

## 机械 Oracle 入口

- `manifest.json`：唯一 case registry（id/path/kind/checkLayer/expected/authorityRefs/notes）。
- `compatibility/cases.json`：WBS-05 §8 冻结四级 outcome {COMPATIBLE, MIGRATION_REQUIRED, BREAKING, UNSUPPORTED} + D7 UNRESOLVED 仅作 fail-closed `assessmentState`（非 outcome，不伪造 outcome 填充）+ future writable deny + same-major no-shortcut。
- `recovery/cases.json`：WBS-04 固定 6 个 recovery decisions。

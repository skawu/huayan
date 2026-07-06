---
Status: canonical
Language: CN
Maintainer: Huayan Project Team
Last updated: 2026-07-04
---

# 版本治理服务开发输入

> 文档编码：HY-SD-GOV-VERSION-001  
> 文档名称：版本治理服务开发输入  
> 版本号：V1.0  
> 修订内容：定义 `hy-service-governance-version` 服务开发输入  
> 状态：正式发布  
> 适用范围：Huayan governance 域版本治理服务  
> 更新日期：2026-07-04

## 1. 文档目的

本文档定义 `hy-service-governance-version` 的服务定位、设计目标、职责边界、交互契约、数据对象、状态机、错误码、事件、配置、存储结构和测试验收标准，为服务代码开发、接口评审和验收提供正式输入。

## 2. 服务定位与设计目标

`hy-service-governance-version` 是治理域版本治理主责服务，负责对工程域、运行域、发布包、部署计划、服务实例、模型契约和接口契约进行版本登记、版本查询、兼容矩阵维护、版本约束校验、升级约束校验和版本审计记录管理。

本服务不生成 `RuntimePackage`，不创建部署计划，不执行部署，不加载运行模型，不采集运行状态，不连接外部工业协议。版本治理服务负责版本主数据和兼容性判断，工程域服务负责工程产物与发布部署流程，运行域服务负责运行时加载和执行。

| 目标 | 内容 |
|---|---|
| 版本主数据统一 | 统一登记服务、模型、接口、发布包、部署计划和运行实例的版本信息。 |
| 兼容性可判定 | 通过兼容规则和兼容矩阵提供稳定的兼容性判断结果。 |
| 约束可追溯 | 每次版本校验、升级约束判断和兼容性失败均形成审计记录。 |
| 上下游解耦 | 通过应用接口提供版本判断，不访问其它服务私有存储目录。 |
| 状态可恢复 | 版本记录、规则、矩阵、审计记录和归档记录可在服务重启后恢复。 |
| 边界清晰 | 不承担发布包构建、部署执行、运行模型解释和现场协议接入职责。 |

## 3. 职责边界

| 类型 | 内容 |
|---|---|
| 主责 | 版本登记、版本查询、版本状态管理、版本约束管理、兼容规则管理、兼容矩阵维护、兼容性校验、升级约束校验、版本审计事件输出、版本记录归档 |
| 非主责 | 工程模型编辑、资源二进制存储、运行发布包构建、发布审批、部署计划生成、部署执行、运行模型解释、运行状态采集、历史数据归档、工业协议接入 |
| 上游调用方 | `hy-designer`、工程域服务、发布编排服务、部署编排服务、运行域服务、运维入口 |
| 下游依赖 | `hy-service-governance-audit`、服务注册发现能力、配置中心能力 |
| 主要产物 | `VersionRecord`、`VersionConstraint`、`CompatibilityRule`、`CompatibilityMatrix`、`CompatibilityResult`、`UpgradeConstraintResult`、`VersionAuditRecord`、`VersionArchiveRecord` |

## 4. 交互输入来源

| 输入 | 来源 | 获取方式 | 说明 |
|---|---|---|---|
| 服务版本 | 各后台服务 | `RegisterVersion` / 启动注册 | 记录服务名、版本号、接口版本、构建信息和运行环境。 |
| 发布包版本 | `hy-service-engineering-package` | `RegisterVersion` / `CheckCompatibility` | 用于判断发布包与目标运行环境是否兼容。 |
| 部署计划版本 | `hy-service-engineering-deployment` | `CheckCompatibility` | 用于判断部署计划与发布包、运行域版本是否匹配。 |
| 发布流程版本 | `hy-service-engineering-release` | `CheckCompatibility` | 用于发布前兼容性校验。 |
| 运行实例版本 | 运行域服务 | `RegisterVersion` / `CheckUpgradeConstraint` | 用于实例升级、回退和兼容性诊断。 |
| 模型契约版本 | 工程域服务 | `RegisterVersion` | 用于模型结构、接口契约和运行契约校验。 |
| 兼容规则 | 运维入口 / 管理入口 | `CreateCompatibilityRule` | 用于定义版本之间的兼容、警告、阻断或废弃关系。 |
| 操作人信息 | 调用方 | `requestedBy`、`operator` | 进入版本记录、规则变更、审计记录和归档记录。 |

## 5. 主要流程

### 5.1 版本登记流程

1. 接收 `RegisterVersionRequest`，校验 `componentType`、`componentName`、`version`、`versionScheme`、`source`、`requestedBy` 和 `idempotencyKey`；
2. 校验版本号格式、组件类型和元数据字段；
3. 根据组件类型生成或更新 `VersionRecord`；
4. 相同 `idempotencyKey` 重复请求不得生成重复记录；
5. 写入版本记录；
6. 输出 `VersionRegistered` 事件；
7. 返回版本记录。

### 5.2 兼容规则维护流程

1. 接收 `CreateCompatibilityRuleRequest`，校验源组件、目标组件、版本范围、兼容级别、规则优先级和操作人；
2. 生成 `CompatibilityRule`，状态置为 `active`；
3. 将规则纳入 `CompatibilityMatrix`；
4. 写入规则和矩阵；
5. 输出 `CompatibilityRuleCreated` 事件。

### 5.3 兼容性校验流程

1. 接收 `CheckCompatibilityRequest`，校验 source 与 target 版本引用；
2. 读取对应 `VersionRecord`；
3. 按组件类型、版本范围、契约版本和优先级匹配 `CompatibilityRule`；
4. 生成 `CompatibilityResult`；
5. 若存在阻断规则，返回 `passed=false`、`level=blocked` 和 `VERSION_COMPATIBILITY_FAILED`；
6. 未命中任何规则时按 `defaultUnknownCompatibility` 策略返回结果，默认 `blocked` 时应返回 `passed=false`、`level=blocked` 和 `VERSION_COMPATIBILITY_FAILED`；
7. 写入 `VersionAuditRecord`；
8. 输出 `CompatibilityChecked` 事件。

### 5.4 升级约束校验流程

1. 接收 `CheckUpgradeConstraintRequest`，校验当前版本、目标版本、组件类型、升级方向和操作人；
2. 校验是否跨越废弃版本、阻断版本或不支持的契约版本；
3. 校验是否满足 `minVersion`、`maxVersion`、`allowedRange` 和 `blockedRange`；
4. 生成 `UpgradeConstraintResult`；
5. 写入审计记录；
6. 返回升级约束判断结果。

### 5.5 版本状态变更与归档流程

1. 接收 `UpdateVersionStatusRequest` 或 `ArchiveVersionRecordRequest`；
2. 校验版本记录存在且状态允许变更；
3. 更新状态为 `active`、`deprecated`、`blocked` 或 `archived`；
4. 归档时生成 `VersionArchiveRecord`；
5. 写入版本记录和归档记录；
6. 输出 `VersionStatusChanged` 或 `VersionArchived` 事件。

## 6. 接口契约

| 方法 | 调用方 | 请求数据 | 响应数据 | 权限点 | 审计 |
|---|---|---|---|---|---|
| `RegisterVersion` | 工程域 / 运行域 / 运维入口 | `RegisterVersionRequest` | `VersionRecord` | `version:register` | 是 |
| `GetVersionRecord` | 工程域 / 运行域 / 运维入口 | `GetVersionRecordRequest` | `VersionRecord` | `version:read` | 否 |
| `ListVersionRecords` | 运维入口 | `ListVersionRecordsRequest` | `VersionRecordList` | `version:read` | 否 |
| `UpdateVersionStatus` | 运维入口 | `UpdateVersionStatusRequest` | `VersionRecord` | `version:update` | 是 |
| `CreateVersionConstraint` | 运维入口 | `CreateVersionConstraintRequest` | `VersionConstraint` | `version:constraint` | 是 |
| `CreateCompatibilityRule` | 运维入口 | `CreateCompatibilityRuleRequest` | `CompatibilityRule` | `version:compatibility` | 是 |
| `UpdateCompatibilityRule` | 运维入口 | `UpdateCompatibilityRuleRequest` | `CompatibilityRule` | `version:compatibility` | 是 |
| `GetCompatibilityMatrix` | 工程域 / 运维入口 | `GetCompatibilityMatrixRequest` | `CompatibilityMatrix` | `version:read` | 否 |
| `CheckCompatibility` | 工程域 / 发布域 / 部署域 / 运行域 | `CheckCompatibilityRequest` | `CompatibilityResult` | `version:check` | 是 |
| `CheckUpgradeConstraint` | 发布域 / 部署域 / 运行域 | `CheckUpgradeConstraintRequest` | `UpgradeConstraintResult` | `version:check` | 是 |
| `ListVersionAuditRecords` | 运维入口 | `ListVersionAuditRecordsRequest` | `VersionAuditRecordList` | `version:audit` | 否 |
| `ArchiveVersionRecord` | 运维入口 | `ArchiveVersionRecordRequest` | `VersionArchiveRecord` | `version:archive` | 是 |

## 7. 请求与响应对象

### 7.1 RegisterVersionRequest

| 字段 | 类型 | 必填 | 说明 |
|---|---|---:|---|
| `componentType` | string | 是 | 组件类型，如 service、runtime-package、deployment-plan、runtime-instance、model-contract、api-contract。 |
| `componentName` | string | 是 | 组件名称。 |
| `version` | string | 是 | 版本号。 |
| `versionScheme` | string | 是 | 版本体系，如 semver、date、build、contract。 |
| `contractVersion` | string | 否 | 契约版本。 |
| `buildId` | string | 否 | 构建标识。 |
| `source` | string | 是 | 来源服务或入口。 |
| `metadata` | map | 否 | 版本元数据。 |
| `requestedBy` | string | 是 | 操作人。 |
| `idempotencyKey` | string | 是 | 幂等键。 |

### 7.2 CheckCompatibilityRequest

| 字段 | 类型 | 必填 | 说明 |
|---|---|---:|---|
| `sourceRef` | object | 是 | 源版本引用。 |
| `targetRef` | object | 是 | 目标版本引用。 |
| `scenario` | string | 是 | 校验场景，如 release、deploy、runtime-load、upgrade。 |
| `requestedBy` | string | 是 | 操作人或调用方。 |

### 7.3 CheckUpgradeConstraintRequest

| 字段 | 类型 | 必填 | 说明 |
|---|---|---:|---|
| `componentName` | string | 是 | 组件名称。 |
| `currentVersion` | string | 是 | 当前版本。 |
| `targetVersion` | string | 是 | 目标版本。 |
| `scenario` | string | 是 | 升级场景。 |
| `operator` | string | 是 | 操作人。 |

## 8. 数据对象

| 数据对象 | 字段 |
|---|---|
| `VersionRecord` | `versionId`、`componentType`、`componentName`、`version`、`versionScheme`、`contractVersion`、`buildId`、`source`、`status`、`metadata`、`idempotencyKey`、`createdBy`、`createdAt`、`updatedAt` |
| `VersionRef` | `componentType`、`componentName`、`version`、`contractVersion` |
| `VersionConstraint` | `constraintId`、`componentName`、`minVersion`、`maxVersion`、`allowedRange`、`blockedRange`、`status`、`createdBy`、`createdAt` |
| `CompatibilityRule` | `ruleId`、`sourceRef`、`targetRef`、`scenario`、`level`、`priority`、`message`、`status`、`createdBy`、`createdAt`、`updatedAt` |
| `CompatibilityMatrix` | `matrixId`、`scenario`、`rules`、`updatedAt` |
| `CompatibilityResult` | `checkId`、`sourceRef`、`targetRef`、`scenario`、`passed`、`level`、`matchedRuleIds`、`errors`、`warnings`、`summary`、`checkedAt` |
| `UpgradeConstraintResult` | `checkId`、`componentName`、`currentVersion`、`targetVersion`、`scenario`、`passed`、`errors`、`warnings`、`summary`、`checkedAt` |
| `VersionAuditRecord` | `auditId`、`action`、`componentName`、`version`、`scenario`、`result`、`operator`、`createdAt` |
| `VersionArchiveRecord` | `archiveId`、`versionId`、`archivedBy`、`archivedAt`、`success` |

## 9. 状态机

### 9.1 VersionRecord 状态

| 状态 | 说明 |
|---|---|
| `registered` | 版本已登记，尚未启用。 |
| `active` | 版本可用于兼容性校验和升级约束判断。 |
| `deprecated` | 版本已废弃，可用于历史查询，但不建议新发布使用。 |
| `blocked` | 版本已阻断，不允许发布或升级。 |
| `archived` | 版本记录已归档。 |

### 9.2 CompatibilityRule 状态

| 状态 | 说明 |
|---|---|
| `active` | 规则生效。 |
| `disabled` | 规则停用。 |
| `archived` | 规则归档。 |

### 9.3 兼容级别

| 级别 | 说明 |
|---|---|
| `compatible` | 兼容，通过校验。 |
| `warning` | 条件兼容，通过但返回警告。 |
| `deprecated` | 可兼容但版本已废弃。 |
| `blocked` | 不兼容，阻断发布、部署或升级。 |
| `unknown` | 未命中规则，按默认策略处理。 |

## 10. 错误码

| 错误码 | 说明 |
|---|---|
| `VERSION_PARAM_ERROR` | 请求参数非法。 |
| `VERSION_RECORD_NOT_FOUND` | 版本记录不存在。 |
| `VERSION_RECORD_STATUS_INVALID` | 版本记录状态不允许当前操作。 |
| `VERSION_FORMAT_INVALID` | 版本号格式非法。 |
| `VERSION_COMPONENT_TYPE_INVALID` | 组件类型非法。 |
| `VERSION_CONSTRAINT_NOT_FOUND` | 版本约束不存在。 |
| `VERSION_CONSTRAINT_INVALID` | 版本约束非法。 |
| `VERSION_RULE_NOT_FOUND` | 兼容规则不存在。 |
| `VERSION_RULE_INVALID` | 兼容规则非法。 |
| `VERSION_COMPATIBILITY_FAILED` | 兼容性校验失败。 |
| `VERSION_UPGRADE_BLOCKED` | 升级被版本约束阻断。 |
| `VERSION_AUDIT_NOT_FOUND` | 审计记录不存在。 |
| `VERSION_ARCHIVE_FAILED` | 版本归档失败。 |
| `VERSION_STORAGE_ERROR` | 持久化失败。 |

## 11. 事件契约

| 事件 | 触发条件 | 主要字段 |
|---|---|---|
| `VersionRegistered` | 版本登记成功 | `versionId`、`componentType`、`componentName`、`version`、`createdBy`、`createdAt` |
| `VersionStatusChanged` | 版本状态变更 | `versionId`、`oldStatus`、`newStatus`、`operator`、`updatedAt` |
| `VersionConstraintCreated` | 版本约束创建 | `constraintId`、`componentName`、`createdBy`、`createdAt` |
| `CompatibilityRuleCreated` | 兼容规则创建 | `ruleId`、`scenario`、`level`、`createdBy`、`createdAt` |
| `CompatibilityRuleUpdated` | 兼容规则更新 | `ruleId`、`oldStatus`、`newStatus`、`operator` |
| `CompatibilityChecked` | 兼容性校验完成 | `checkId`、`scenario`、`passed`、`level`、`checkedAt` |
| `UpgradeConstraintChecked` | 升级约束校验完成 | `checkId`、`componentName`、`currentVersion`、`targetVersion`、`passed` |
| `VersionArchived` | 版本归档完成 | `versionId`、`archiveId`、`archivedBy`、`archivedAt` |

## 12. 配置契约

| 配置项 | 类型 | 默认值 | 说明 |
|---|---|---|---|
| `serviceName` | string | `hy-service-governance-version` | 服务名称。 |
| `versionRoot` | string | `/userdata/huayan/governance/version` | 版本治理主数据目录。 |
| `recordRoot` | string | `/userdata/huayan/governance/version/records` | 版本记录目录。 |
| `constraintRoot` | string | `/userdata/huayan/governance/version/constraints` | 版本约束目录。 |
| `ruleRoot` | string | `/userdata/huayan/governance/version/rules` | 兼容规则目录。 |
| `matrixRoot` | string | `/userdata/huayan/governance/version/matrices` | 兼容矩阵目录。 |
| `auditRoot` | string | `/userdata/huayan/governance/version/audits` | 版本审计记录目录。 |
| `archiveRoot` | string | `/userdata/huayan/governance/version/archives` | 归档目录。 |
| `tempRoot` | string | `/userdata/huayan/temp/governance-version` | 临时目录。 |
| `defaultUnknownCompatibility` | string | `blocked` | 未命中规则时的默认兼容级别，默认 `blocked` 时应阻断发布/部署/升级。 |
| `enableCompatibilityAudit` | bool | `true` | 是否记录兼容性校验审计。 |
| `healthCheckEnabled` | bool | `true` | 健康检查开关。 |
| `logLevel` | string | `info` | 日志级别。 |

## 13. 存储结构

```text
/userdata/huayan/governance/version/
├── records/
│   └── <versionId>.json
├── constraints/
│   └── <constraintId>.json
├── rules/
│   └── <ruleId>.json
├── matrices/
│   └── <scenario>.json
├── audits/
│   └── <auditId>.json
├── archives/
│   └── <archiveId>.json
└── temp/
```

## 14. 测试验收

1. `RegisterVersion` 可创建版本记录并持久化；
2. 相同 `idempotencyKey` 重复登记不得生成重复版本记录；
3. 版本号格式非法时返回 `VERSION_FORMAT_INVALID`；
4. 组件类型非法时返回 `VERSION_COMPONENT_TYPE_INVALID`；
5. `GetVersionRecord` 可读取版本记录；
6. `ListVersionRecords` 可按组件类型、组件名称和状态过滤；
7. `UpdateVersionStatus` 可将版本置为 `active`、`deprecated`、`blocked`；
8. 状态非法变更返回 `VERSION_RECORD_STATUS_INVALID`；
9. `CreateVersionConstraint` 可创建版本约束并持久化；
10. `CreateCompatibilityRule` 可创建兼容规则并纳入矩阵；
11. `UpdateCompatibilityRule` 可启用、停用和归档兼容规则；
12. `GetCompatibilityMatrix` 可返回指定场景下的兼容矩阵；
13. `CheckCompatibility` 命中 compatible 规则时返回 passed=true；
14. `CheckCompatibility` 命中 warning 规则时返回 passed=true 且包含 warnings；
15. `CheckCompatibility` 命中 blocked 规则时返回 passed=false 和 `VERSION_COMPATIBILITY_FAILED`；
16. 未命中规则时按 `defaultUnknownCompatibility` 返回结果，默认 `blocked` 时应阻断；
17. `CheckUpgradeConstraint` 可判断允许升级；
18. 被 blockedRange 命中时返回 `VERSION_UPGRADE_BLOCKED`；
19. 兼容性校验和升级约束校验可生成审计记录；
20. `ArchiveVersionRecord` 可生成归档记录并将版本置为 `archived`；
21. 版本记录、约束、规则、矩阵、审计记录和归档记录可重启恢复；
22. 所有由外部 ID 拼接的存储路径必须拒绝路径逃逸；
23. 服务支持 `--health-check`；
24. 服务支持 `--print-config`；
25. `--print-config` 输出字段必须与 `config/default.json` 一致。

## 15. 开发约束

1. 服务进程名为 `hy-service-governance-version`；
2. 不引入 Qt；
3. 不引入新的重型三方库；
4. 不直接访问 engineering、runtime、release 或其它服务的私有存储目录；
5. 不生成 RuntimePackage；
6. 不创建部署计划；
7. 不执行部署步骤；
8. 不连接真实容器运行时；
9. 不连接外部工业协议；
10. 不保存运行域实时状态；
11. 通过应用接口提供版本登记、版本查询、兼容性校验和升级约束判断。
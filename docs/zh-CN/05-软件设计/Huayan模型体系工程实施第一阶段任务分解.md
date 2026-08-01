---
doc_id: HY-SW-MODEL-IMPLEMENTATION-W1-001
title: Huayan 模型体系工程实施第一阶段任务分解
locale: zh-CN
document_type: model-system-implementation-wave-plan
source_role: canonical
normative_level: informative
generation_mode: manual
lifecycle_code: effective
lifecycle: 已生效
implementation_scope: target
product_baseline: all
document_revision: "1.0"
owner: software-design-owner
reviewers: [architecture-owner, qa-owner]
approver: project-owner
approved_on: 2026-08-01
effective_on: 2026-08-01
last_reviewed: 2026-08-01
review_due: 2027-02-01
classification: internal
retention_class: product-lifecycle
source_doc_id: HY-SW-MODEL-IMPLEMENTATION-PLAN-001
source_commit: null
supersedes: []
trace_links: []
generated_from: null
---

# Huayan 模型体系工程实施第一阶段任务分解

## 目的

将阶段 I“公共基础值对象”拆分为四个可独立执行、顺序合并的原子任务，供本地高级开发工程师 Agent 使用。

# 1. 执行顺序

```text
M1-01 强类型身份与规范 UUID
→ M1-02 语义版本、版本范围与结构化引用
→ M1-03 Diagnostic、Result、Evidence 与源位置
→ M1-04 规范序列化与摘要
```

只有前置 PR 合并后，才能从最新 `main` 创建后继分支。

# 2. M1-01 强类型身份与规范 UUID

## 目标

建立模型体系所有正式身份的公共基础，消除跨模块使用普通字符串和可隐式互换 ID 的路径。

## 目标类型

至少包括：

- `Uuid`；
- `DefinitionId`；
- `ElementId`；
- `ObjectInstanceId`；
- `RelationInstanceId`；
- `ApplicationId`；
- `ProjectId`；
- `ArtifactId`；
- `PackageId`；
- `DiagnosticId`。

## 设计要求

- 各身份类型为不同强类型，禁止隐式互转；
- 可显式取得规范字符串，仅用于序列化、日志和边界适配；
- UUID 文本统一为小写、带连字符的规范形式；
- 解析拒绝空值、非法字符、错误长度和非规范歧义输入；
- 生成接口与解析接口分离；
- 排序、相等、散列行为稳定；
- 核心代码不依赖 Qt。

## 允许修改

- 新增独立的模型基础模块及 CMake 接线；
- 新增身份值对象、解析器、生成器接口和单元测试；
- 新增必要的标准库哈希适配；
- 对新模块增加最小文档。

## 禁止修改

- 不批量替换现有 DTO 的 `std::string id`；
- 不修改 ProjectDocument Schema；
- 不修改 Designer、Runtime 和服务业务逻辑；
- 不引入 Qt、Boost UUID 或未经批准的新第三方依赖；
- 不创建与 D9 不一致的新身份类别。

## 验收

- 所有目标身份类型编译期不可隐式互换；
- 规范 UUID 正反向测试通过；
- 非法与非规范输入负面测试通过；
- 集合、散列和排序测试通过；
- Windows/MSVC 与现有标准构建链通过；
- Draft PR 中给出构建命令、测试命令和输出摘要。

## 停止条件

- 现有构建结构无法容纳无 Qt 模块；
- 必须修改现有工程格式才能继续；
- UUID 编码规则与仓库既有正式规范冲突；
- 需要新增未在 D9 中定义的身份语义。

# 3. M1-02 语义版本、版本范围与结构化引用

## 目标

在 M1-01 身份基础上建立定义版本、版本范围及正式结构化引用，支持编辑期范围解析和有效/发布阶段具体版本锁定。

## 目标类型

- `SemanticVersion`；
- `VersionRange`；
- `DefinitionRef`；
- `ElementRef`；
- `ObjectRef`；
- `ObjectMemberRef`；
- `CapabilityRef`；
- `ArtifactRef`；
- `ResolvedRef<T>`。

## 关键规则

- 版本比较覆盖主、次、修订和预发布；
- 构建元数据不改变版本优先级；
- `VersionRange` 只允许存在于编辑与解析边界；
- 有效工程、RuntimeSnapshot 和 RuntimePackage 必须锁定具体版本；
- 引用包含目标类别、身份和版本，不以名称、路径或下标为事实；
- 解析失败返回结构化结果，不回退到“最新版”。

## 禁止修改

- 不实现完整定义仓库或版本解析服务；
- 不修改现有 Schema；
- 不将引用退化为 URI 字符串；
- 不引入 Runtime 中动态选择 VersionRange 的能力。

## 验收

- 版本比较和范围匹配完整测试；
- 预发布与构建元数据规则测试；
- 各引用类别不可误用；
- 具体版本锁定测试；
- 未解析、类别不符和范围无解负面测试。

# 4. M1-03 Diagnostic、Result、Evidence 与源位置

## 目标

建立统一、无 Qt 的错误、警告、阻断、证据和返回值基础，替代只返回 `bool` 或丢失原因的接口模式。

## 目标类型

- `DiagnosticSeverity`；
- `DiagnosticCode`；
- `SourceLocation`；
- `ElementLocation`；
- `Diagnostic`；
- `DiagnosticSet`；
- `Failure`；
- `Result<T>`；
- `Evidence`；
- `ValidationEvidence`。

## 关键规则

- Diagnostic 至少包含代码、严重度、消息、来源位置、相关身份和可选建议；
- 阻断与错误的判定规则明确；
- `Result<T>` 同时承载成功值或失败原因，不允许成功与失败同时成立；
- Evidence 记录输入摘要、规则版本、输出结论和依赖摘要；
- UI 本地化文本不成为 DiagnosticCode；
- Qt 层未来只负责投影，不定义权威诊断结构。

## 验收

- 诊断聚合、排序、筛选和阻断判断测试；
- `Result<T>` 成功/失败路径测试；
- 源位置和模型元素定位测试；
- Evidence 确定性与完整性测试；
- 无异常丢失、无 `bool + 全局错误字符串` 新路径。

# 5. M1-04 规范序列化与摘要

## 目标

建立确定性规范表示和三类摘要，为后续 Schema、缓存、编译和发布提供统一基础。

## 目标类型与接口

- `CanonicalWriter`；
- `CanonicalText`；
- `SemanticDigest`；
- `ContentDigest`；
- `BuildDigest`；
- `DigestAlgorithm`；
- SHA-256 实现适配接口。

## 关键规则

- UTF-8 规范化；
- 无序语义集合按稳定身份排序；
- 有业务意义的数组顺序保留；
- Decimal、Instant、Duration 使用规范文本；
- 构建时间不进入 `SemanticDigest`；
- 工具链和目标配置进入 `BuildDigest`；
- 随机 ID 不在摘要阶段生成；
- 相同语义输入稳定产生相同摘要。

## 禁止修改

- 不在本任务建立完整 JSON Schema 序列化器；
- 不将日志、文件路径或当前时间混入语义摘要；
- 不用 `std::hash` 代替加密摘要；
- 不自行选择新的摘要算法替代 SHA-256。

## 验收

- 相同语义、不同输入顺序的规范摘要一致；
- 有意义顺序变化产生不同摘要；
- Semantic、Content、Build 三类摘要职责测试；
- 跨进程、重复执行结果一致；
- 大输入和错误输入测试；
- 阶段 I 全部公共类型可被后续模块稳定依赖。

# 6. PR 规则

每项任务：

- 分支：`feat/model-m1-0x-...`；
- Draft PR；
- 只包含该任务代码、测试、CMake 和最小模块文档；
- 不混入格式化全仓、旧 DTO 替换或业务改造；
- PR 正文必须列出上位依据、变更范围、API、测试证据、兼容影响和未决问题；
- 前置 PR 未合并，后继任务不得创建实现分支。

# 7. 阶段 I 完成门槛

四项任务全部合并后必须进行一次集成验收：

- 无 Qt 依赖扫描；
- 身份不可互换编译测试；
- 版本和引用组合测试；
- Diagnostic/Result 失败传播测试；
- 规范摘要确定性测试；
- 全量构建和阶段 I 单元测试；
- 输出阶段 II Schema 模块化的可用公共 API 清单。

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 1.0 | 2026-08-01 | 建立阶段 I 四项原子任务、依赖、范围和验收标准 | 软件设计负责人 | 项目负责人 |

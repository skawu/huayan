# 依赖审查流程

> 状态: 规范
> 语言: CN
> 维护者: Project Owner
> 最后更新: 2026-06-09
> 关联: THIRD-PARTY-NOTICES.md, SECURITY.md, release-security-gate-checklist.md

依赖审查是 Huayan 发布安全和合规门禁的核心环节。每次引入新依赖或发布前，必须按本流程执行审查，确保所有第三方组件在许可证、安全性、版本管理和传递影响方面符合项目要求。

Huayan 以 Apache 2.0 发布，依赖审查的首要原则是 **不引入与 Apache 2.0 不兼容的许可证义务**。

---

## 1. 审查流程总览

依赖审查包含以下 5 个步骤，须按顺序执行：

```text
新增依赖检查 → 许可证合规评估 → CVE 扫描 → 版本固定确认 → 传递依赖审计
```

每个步骤通过后方可进入下一步。任一步骤未通过则不能引入或保留该依赖，除非经 Owner Gate 批准并记录风险。

---

## 2. 步骤说明

### 2.1 新增依赖检查

确认是否已有替代实现，避免引入不必要的依赖膨胀。

审查项：

- 项目内是否已有功能等价的组件（CMake target、submodule、FetchContent 或其他依赖声明）？
- 标准库或 Qt 模块是否已提供所需功能？
- 能否通过重构现有代码规避新增依赖？
- 该依赖是 runtime 依赖、build-time 依赖、test-only 依赖，还是 external-service-only 依赖？分类影响审查深度。

**不通过标准**：已有等价替代，且无充分理由选用新依赖。

### 2.2 许可证合规评估

评估许可证与 Apache 2.0 的兼容性。

审查项：

- 确认上游组件的精确许可证（从 `LICENSE` 文件、`COPYING` 文件、README 或上游官方声明获取）。
- 对照 Apache 2.0 兼容性矩阵判断：
  - **兼容**（无需额外操作）：MIT, BSD-2-Clause, BSD-3-Clause, Apache-2.0, ISC, Unlicense, CC0-1.0, zlib/libpng。
  - **有条件兼容**（需记录并包含声明）：LGPL-2.1-or-later, LGPL-3.0-or-later, MPL-2.0, EPL-2.0。需确保使用方式符合许可证要求（如单独编译模块、包含许可证原文）。
  - **不兼容**（禁止引入 Apache 2.0 核心）：GPL-2.0-only, GPL-3.0-only, AGPL-3.0-only, SSPL, 以及任何 Commercial-only 许可证。
- 若该依赖将在发布包中分发，确认是否需要附加上游许可证声明文件。
- 许可证状态必须记录到 `THIRD-PARTY-NOTICES.md`。

**不通过标准**：
- GPL-only / AGPL / Commercial-only / SSPL 许可证。
- 许可证无法确认或来源可疑。
- 有条件兼容的许可证未满足其归属或声明要求。

### 2.3 CVE 扫描

查询已知漏洞数据库，确认当前版本是否存在公开漏洞。

审查项：

- 使用项目可用的 CVE 查询方式（GitHub Advisory Database、OSV、NVD 等）检查当前版本。
- 检查直接依赖及其关键传递依赖的 CVE 记录。
- 对 Critical 和 High 严重级别的 CVE，评估是否影响 Huayan 的实际使用场景。
- 如果存在未修复的 CVE，记录影响范围、攻击面和缓解措施。

**不通过标准**：
- Critical 或 High 严重级别的 CVE 且无缓解措施。
- 有已知被利用记录的 CVE 且影响 Runtime、Designer 或发布包的运行安全。

### 2.4 版本固定

禁止使用 floating 或未固定的版本声明。

审查项：

- CMake `FetchContent` 声明是否指定了精确 tag、commit 或 version（禁止使用 `main`、`latest` 等 floating 引用）。
- Git submodule 是否指向精确 tag 或 commit（禁止指向分支头）。
- Python `requirements.txt` 和 Go `go.mod` 是否使用精确版本或带范围约束的固定版本。
- 版本号与 `THIRD-PARTY-NOTICES.md` 中的记录一致。
- 升级依赖时，同时更新关联的 CVE 记录和许可证状态。

**不通过标准**：
- 使用 floating 版本声明（`main`、`latest`、`>=` 无上限等）。
- 版本号与 `THIRD-PARTY-NOTICES.md` 记录不一致且未同步更新。

### 2.5 传递依赖审计

间接依赖也需纳入审查范围，防止通过传递依赖引入风险。

审查项：

- 对于 CMake 构建：`FetchContent` 或 `add_subdirectory` 引入的依赖，检查其自身是否引入了传递依赖。
- 对于 Go 模块：审查 `go.sum` 中的关键间接依赖，确认无 GPL/AGPL 许可证侵入。
- 对于 Python 包：`pip show <package>` 查看 `Requires` 字段，审查关键传递依赖。
- 对于 Git submodule：检查 submodule 自身的依赖声明。
- 重点关注传递依赖中的许可证兼容性和已知 CVE。

**不通过标准**：
- 传递依赖中包含 GPL-only / AGPL / Commercial-only 许可证。
- 传递依赖中存在未修复的 Critical 或 High 级别 CVE。
- 传递依赖引入了 Huayan 未明确预期的功能模块（如网络服务、代码执行能力）。

---

## 3. 审查频率

| 触发时机 | 审查范围 | 责任人 |
|---|---|---|
| 每次引入新依赖（PR 中新增依赖声明） | 完整 5 步流程 | PR 作者 + Reviewer |
| 每次升级现有依赖版本 | 步骤 2.2（许可证变更检查）+ 2.3（CVE 扫描）+ 2.4（版本固定确认） | PR 作者 + Reviewer |
| 每次 release 前 | 全面复核所有依赖（全量 5 步）+ 核对 `THIRD-PARTY-NOTICES.md` + 核对 SBOM | Release Manager |
| 收到 CVE 通报时 | 受影响的依赖及其传递链（定点审查） | Project Owner / Security 响应人 |
| 季度复核（如无触发事件） | 抽查高风险的直接依赖和传递依赖 | Project Owner |

---

## 4. 交叉引用

### 4.1 THIRD-PARTY-NOTICES.md

`THIRD-PARTY-NOTICES.md` 是 Huayan 依赖清单的事实源。每次依赖审查的结果必须同步更新到该文件，包括：

- 新增依赖的完整记录（名称、上游、版本、许可证、用途、集成方式、是否打包）。
- 依赖状态变更（升级、降级、移除、替换）。
- 许可证风险状态更新。
- 关联 Issue 或 PR 编号。

`THIRD-PARTY-NOTICES.md` §5（Release Package Notice Checklist）列出了发布前必须复核的依赖项，依赖审查流程的输出必须与之对齐。

### 4.2 release-security-gate-checklist.md

依赖审计是 Security Gate 的必检项。发布安全门禁检查清单（`release-security-gate-checklist.md`）中定义的依赖审计条目，须以本文件的审查流程为准执行。具体对照项：

- 新增依赖审查记录 → Security Gate "Dependency review records are current"
- 许可证合规评估 → Security Gate "Qt module license risk has been checked"
- CVE 扫描 → Security Gate "Known Critical and High security issues are fixed or mitigated"
- THIRD-PARTY-NOTICES.md 同步 → Security Gate "Third-party notices and SBOM records are current"

### 4.3 SECURITY.md

`SECURITY.md` §"Dependency and Supply-Chain Security" 定义了依赖引入前必须检查的 6 项安全要素。本流程的 5 个步骤完整覆盖了这些要素，并在审查记录中保留了追溯路径。

---

## 5. 审查记录格式

每次依赖审查应产出以下记录：

```text
## 依赖审查记录

依赖名称: <组件名称>
版本: <精确版本>
审查日期: <YYYY-MM-DD>
审查人: <PR 作者 / Reviewer>
审查触发: <新增 / 升级 / release 复核 / CVE 通报>

### 2.1 新增依赖检查
结果: <通过 / 不通过 (原因)>
说明: <是否存在替代 / 是否必须引入>

### 2.2 许可证合规
许可证: <SPDX 标识符>
兼容性: <兼容 / 有条件兼容 / 不兼容>
说明: <许可证兼容性详情、声明文件位置>

### 2.3 CVE 扫描
结果: <无已知 CVE / 存在 CVE (列表) / 不适用>
说明: <CVE 详情、影响评估、缓解措施>

### 2.4 版本固定
声明方式: <FetchContent tag / submodule commit / pip 版本约束 / go.mod 版本>
是否浮动: <是 / 否>
说明: <版本声明位置>

### 2.5 传递依赖审计
结果: <通过 / 不通过 (需关注项)>
说明: <关键传递依赖列表、许可证、CVE 状态>

### 结论
GO / NO-GO / GO WITH RISKS
备注: <Owner Gate 批准记录 / 风险说明>
```

审查记录可作为 PR comment、Issue 评论或审查证据文件的一部分提交。

---

## 6. 违规处理

| 违规类型 | 处理方式 |
|---|---|
| 未经审查引入新依赖 | 回退相关 commit，补审通过后方可重新合并 |
| 引入不兼容许可证依赖 | 立即移除，评估影响范围，Owner Gate 记录风险 |
| 引入未修复严重 CVE 依赖 | 升级到修复版本或移除；Owner Gate 记录临时接受理由 |
| 审查记录缺失或过时 | 标注为"审查不完整"，阻止 merge 直到补全 |
| Release 前未完成全面复核 | 标记为"发布阻塞"，补审后方可发布 |

---

## 7. 关联文档

| 文档 | 用途 |
|---|---|
| `THIRD-PARTY-NOTICES.md` | 依赖清单事实源，许可证与风险记录 |
| `SECURITY.md` | 安全策略，依赖供应链安全要求 |
| `release-security-gate-checklist.md` | 发布安全门禁检查清单 |
| `AGENTS.md` | AI 治理体系入口，Owner Gate 规则 |

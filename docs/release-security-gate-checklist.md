# Huayan 发布安全门禁检查清单

> Status: draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-06-09
> 关联: SECURITY.md, docs/04-development/audit-system.md

## 目的

本文档定义 Huayan 发布前的安全门禁检查清单。每项检查包含验证方法和通过标准，确保发布包及其构建链路满足最低安全要求。

发布安全门禁对应 `docs/04-development/audit-system.md` 中定义的 L6 发布级审计的一部分。完整发布决策还需参考产品能力验收、工程质量和发布质量等其他 L6 维度。

---

## 总则

1. 以下 9 项检查为发布阻断性门禁，除非通过 Owner Gate 明确接受，缺一不可。
2. 每项检查必须记录验证结果，包括验证人/工具、验证时间、结论。
3. 检查结论使用三态输出：GO / NO-GO / GO WITH RISKS。
4. 只有 Project Owner 或 PO Proxy 可做出最终发布安全决策。

---

## 9 项安全检查清单

### 1. 依赖审计

| 属性 | 内容 |
|---|---|
| 检查项 | 第三方依赖清单与 THIRD-PARTY-NOTICES.md 一致 |
| 验证方法 | 手动：对比构建系统依赖声明与 THIRD-PARTY-NOTICES.md 条目。检查是否有新增/移除/版本变更未同步 |
| 通过标准 | 所有直接运行时依赖均在 THIRD-PARTY-NOTICES.md 中列出；依赖名称、版本、许可证与构建系统声明一致；无未声明的 GPL-only 或 Commercial-only 依赖 |

### 2. CVE 扫描

| 属性 | 内容 |
|---|---|
| 检查项 | 已知漏洞扫描 |
| 验证方法 | 自动化：使用依赖漏洞扫描工具（如 OWASP Dependency-Check、Trivy 或 GitHub Dependabot）扫描全量依赖树 |
| 通过标准 | 无 Critical 或 High 级别未修复 CVE；Medium 级别 CVE 有已知 mitation 记录或 Owner Gate 接受；Low 级别 CVE 已记录 |

### 3. 密钥泄露检查

| 属性 | 内容 |
|---|---|
| 检查项 | 无硬编码密钥、令牌或密码 |
| 验证方法 | 自动化：使用密钥扫描工具（如 Gitleaks、TruffleHog）扫描全仓库及发布包。手动：检查配置文件和示例代码中是否包含真实凭据占位符 |
| 通过标准 | 扫描结果零告警；无真实 API 密钥、令牌、密码、证书私钥或连接字符串入库；示例中的凭据占位符使用明确标识（如 `YOUR_API_KEY_HERE`） |

### 4. SBOM 完整性

| 属性 | 内容 |
|---|---|
| 检查项 | SBOM 与发布包一致 |
| 验证方法 | 自动化：生成发布包的 SPDX 或 CycloneDX 格式 SBOM，与发布依赖清单交叉验证 |
| 通过标准 | SBOM 包含所有运行时依赖及其版本、许可证、下载来源；SBOM 与发布包内容一一对应；SBOM 已随发布包发布 |

### 5. 签名验证

| 属性 | 内容 |
|---|---|
| 检查项 | 发布工件签名 |
| 验证方法 | 手动/自动化：检查发布包（ZIP、installer、容器镜像）是否使用 GPG 或 Sigstore 签名；验证签名链和签名者身份 |
| 通过标准 | 所有发布工件已签名；签名密钥受信任；签名验证步骤已文档化；用户可通过文档验证签名 |

### 6. 权限审查

| 属性 | 内容 |
|---|---|
| 检查项 | 最小权限原则审查 |
| 验证方法 | 手动：审查发布包中包含的可执行文件、脚本和服务配置的权限声明。检查 CI/CD workflow 权限、Runtime 进程权限和文件系统访问权限 |
| 通过标准 | 无过度授权（如 root/管理员权限非必需场景）；Runtime 进程以最低必要用户权限运行；CI/CD workflow 权限按最小范围声明；无意外的网络监听端口或文件系统写权限 |

### 7. 配置审计

| 属性 | 内容 |
|---|---|
| 检查项 | 生产配置无调试/默认凭据 |
| 验证方法 | 手动：检查所有配置文件、示例配置和默认配置。确认无调试模式、无默认密码、无远程调试端口、无明文敏感配置 |
| 通过标准 | 默认配置文件关闭调试输出和调试 API；无默认密码或弱密码；无暴露的 debug endpoint；日志配置不记录敏感数据 |

### 8. 构建完整性

| 属性 | 内容 |
|---|---|
| 检查项 | 可重现构建检查 |
| 验证方法 | 自动化/手动：在干净的构建环境中执行两次独立构建，对比构建产物哈希值。检查构建脚本是否引入非确定性输入（时间戳、随机数、网络下载） |
| 通过标准 | 给定相同源码和构建环境，两次构建产物哈希值一致；或已记录偏离原因（如签名时间戳）；构建脚本无不可控外部依赖 |

### 9. 合规检查

| 属性 | 内容 |
|---|---|
| 检查项 | Apache 2.0 许可证合规 |
| 验证方法 | 手动：检查 LICENSE 文件完整。检查所有直接依赖与 Apache 2.0 的兼容性。检查 THIRD-PARTY-NOTICES.md 包含所有必要的再分发声明 |
| 通过标准 | LICENSE 文件存在且为 Apache 2.0 完整文本；所有依赖许可证与 Apache 2.0 兼容且无不兼容的 Copyleft 许可证（如 GPL-only、AGPL）；THIRD-PARTY-NOTICES.md 包含许可证声明、版权声明和再分发要求所需的全部内容 |

---

## 三态输出定义

每个安全检查项的结论必须采用以下三态之一：

| 状态 | 含义 | 操作要求 |
|---|---|---|
| **GO** | 通过 | 可以继续进入下一阶段。无需额外动作 |
| **NO-GO** | 阻断 | 发布被阻止。必须修复问题后重新验证。记录阻断原因和阻断项编号。修复后需重新执行该检查 |
| **GO WITH RISKS** | 有条件通过 | 发布可以继续，但必须记录风险。适用条件：非阻断缺陷已记录待修复；风险已在 Owner Gate 中接受；mitigation 方案已就位。风险记录必须包含风险等级（high/medium/low）、影响范围和跟进 Issue |

---

## 输出模板

每项检查的完整记录格式：

```text
## 检查项 N：<检查项名称>

验证方法：<手动/自动化>
验证时间：YYYY-MM-DD
验证人/工具：<人名或工具名+版本>
验证结论：<GO | NO-GO | GO WITH RISKS>
风险说明：（仅 GO WITH RISKS 时填写）
  风险等级：<high/medium/low>
  风险说明：<具体描述>
  跟进 Issue：<#Issue 编号>
备注：
```

## 总体结论

```text
## 发布安全门禁总体结论

日期：YYYY-MM-DD
执行人：<人名>

| 检查项 | 结论 | 备注 |
|---|---|---|
| 1. 依赖审计 | GO / NO-GO / GO WITH RISKS | |
| 2. CVE 扫描 | GO / NO-GO / GO WITH RISKS | |
| 3. 密钥泄露检查 | GO / NO-GO / GO WITH RISKS | |
| 4. SBOM 完整性 | GO / NO-GO / GO WITH RISKS | |
| 5. 签名验证 | GO / NO-GO / GO WITH RISKS | |
| 6. 权限审查 | GO / NO-GO / GO WITH RISKS | |
| 7. 配置审计 | GO / NO-GO / GO WITH RISKS | |
| 8. 构建完整性 | GO / NO-GO / GO WITH RISKS | |
| 9. 合规检查 | GO / NO-GO / GO WITH RISKS | |

阻断项：<列出所有 NO-GO 项编号>
风险项：<列出所有 GO WITH RISKS 项编号及风险等级>
最终裁决人：<Project Owner / PO Proxy>
最终决策：GO / NO-GO / GO WITH RISKS
Owner Gate 裁决引用：<#Issue / PR 链接>
```

---

## 执行规则

1. 所有 9 项检查全部为 **GO** 时，总体结论为 **GO**。
2. 任意一项为 **NO-GO** 时，总体结论为 **NO-GO**。修复后重新执行该检查。
3. 无 NO-GO 项但存在 **GO WITH RISKS** 项时，总体结论为 **GO WITH RISKS**。必须经 Owner Gate 确认接受风险。
4. 安全检查记录必须归档（见 `docs/04-development/audit-system.md` L6 输出要求）。
5. 本清单随 `SECURITY.md` 和发布流程演进定期更新。

---

## 参考

- `SECURITY.md` — 安全策略和漏洞报告流程
- `docs/04-development/audit-system.md` — L6 发布级审计定义
- `docs/07-release/` — 发布相关文档
- `THIRD-PARTY-NOTICES.md` — 第三方依赖声明
- `LICENSE` — Apache 2.0 许可证

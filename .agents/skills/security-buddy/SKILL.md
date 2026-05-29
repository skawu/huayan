---
name: security-buddy
description: Review Huayan code for security vulnerabilities following OWASP guidelines, covering secrets, injection, logging, dependency licensing, and configuration leaks.
---

## Purpose

对 Huayan 代码进行结构化安全扫描，依据 OWASP Top 10 和项目安全规范（AGENTS.md §安全边界），在代码提交前发现并阻止机密泄露、注入漏洞、许可证违规和配置泄露等安全问题。

## When to use

- PR Review 中需要安全检查。
- 新增依赖（第三方库、MCP 服务器）需要许可证审查。
- 新增用户输入处理逻辑需要注入检查。
- Issue 或 PO 明确要求安全审查。
- 发布前最终安全检查。

## Inputs

- 变更文件列表（git diff 输出）。
- 新增或修改的 `CMakeLists.txt`（检查新增依赖）。
- 用户输入处理相关代码文件。
- 日志输出相关代码文件。
- 配置文件（CMake 预设、环境变量模板）。

## Outputs

- 安全检查报告（Markdown 表格），包含以下检查项：
  - 机密扫描（API 密钥、令牌、密码、证书、`.env` 文件）
  - 日志安全检查（是否打印凭据、敏感路径）
  - 注入检查（SQL/命令注入、路径遍历、XSS 在 QML 中）
  - 许可证检查（是否引入 GPL-only 或 Commercial-only 依赖）
  - 配置泄露检查（是否误提交生产配置、密钥文件）
- 高风险发现 Must-Fix 清单（阻塞 PR）。
- 证据路径：写入 PR Review 评论。

## Steps

1. **机密扫描**：用 grep 搜索 `git diff` 中是否出现 `password`、`token`、`secret`、`api_key`、`cert`、`.env` 等关键字，逐一确认是否为占位符或真实凭据。
2. **日志安全检查**：搜索变更代码中所有 `qDebug`、`qWarning`、`spdlog`、`std::cout` 调用，确认未输出凭据、令牌、敏感路径。
3. **注入检查**：检查用户输入处理代码（SQL 查询、shell 命令构造、文件路径拼接）是否经过消毒与参数化处理。
4. **路径遍历检查**：检查文件 I/O 代码中用户可控路径是否经过规范化与范围限制。
5. **许可证检查**：读取 CMakeLists.txt 中新增的 `find_package` 和 `FetchContent`，确认所有新依赖使用允许的许可证（Apache 2.0 / MIT / BSD / LGPL），排除 GPL-only 和 Commercial-only。
6. **配置泄露检查**：检查 `git diff` 中是否包含生产环境配置、数据库连接字符串、API 端点等。
7. **汇总报告**：将所有发现按严重程度分类，标注 Must-Fix / Should-Fix / Info，写入 PR Review。

## QA Scenarios

### Scenario: 代码中误提交测试用 API 密钥

- **Tool**: grep, git diff
- **Preconditions**: 某开发者将测试 API 密钥硬编码在源码中
- **Steps**:
  1. 运行 grep 搜索 `api_key|token|secret|password` 关键字
  2. 发现硬编码密钥
  3. 标记为 Must-Fix，阻止 PR 合并
  4. 通知开发者移除密钥、轮换凭据
- **Expected Result**: 密钥已移除，代码仅使用环境变量或配置文件占位符
- **Evidence**: grep 搜索结果截图、修复后的 diff

### Scenario: 新增 npm/Conan 依赖引入 GPL 许可库

- **Tool**: grep, GitHub API
- **Preconditions**: CMakeLists.txt 新增 `find_package(gpl-library)` 或 vcpkg 引入 GPL 库
- **Steps**:
  1. 从 CMakeLists.txt diff 中提取新增依赖清单
  2. 查询每个依赖的许可证（SPDX 标识）
  3. 发现 GPL-only 依赖
  4. 标记为 Must-Fix，建议替换为允许的开源替代
- **Expected Result**: 拒绝 GPL-only 依赖，替换为 Apache 2.0/MIT/BSD/LGPL 替代方案
- **Evidence**: 许可证查询结果、CMakeLists.txt 最终 diff

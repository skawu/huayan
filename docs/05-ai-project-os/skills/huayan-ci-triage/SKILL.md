# Huayan CI Triage Skill

## Description

Huayan CI / 构建 / Qt / QML 失败归因规则。deepseek-tui / 本地 AI Worker 在分析 CI 失败、构建失败、smoke 失败或产品流水线失败时必须遵守本 Skill。

## Required Inputs

分析前必须读取：

- 目标 PR / Issue。
- 失败 workflow 名称。
- 失败 job / step。
- 失败日志摘要。
- changed files。
- 最近一次相关提交。
- 是否有同类失败历史。

## Failure Categories

优先分类为：

```text
build-env          构建环境问题
cmake              CMake / Ninja 配置问题
cpp-compile        C++ 编译问题
qml-import         QML import / module / qrc 问题
runtime-startup    Runtime 启动问题
designer-startup   Designer 启动问题
schema             schema / .hy 兼容问题
encoding           编码 / 换行 / 文件格式问题
workflow           GitHub Actions workflow 问题
permission         权限 / token / secret / runner 权限问题
test-failure       单元测试 / smoke / sample 失败
unknown            暂无法判断
```

## Triage Rules

1. 先做日志归因，不要直接改代码。
2. 优先判断是否由本 PR 变更引入。
3. 判断是否是环境波动或可重试失败。
4. 判断是否触发 Owner Gate。
5. 低风险修复可以建议 patch；高风险必须停止并回写 Owner Gate。

## Auto-fix Boundary

允许建议低风险修复：

- 文档链接错误。
- YAML / JSON / Markdown 格式错误。
- 明显路径拼写错误。
- 编码检查失败。
- 小范围测试脚本错误。

不得自动修复：

- Runtime / Designer 主路径逻辑。
- workflow 权限扩大。
- secret / token / webhook 配置。
- schema 兼容性破坏。
- 架构级重构。
- 发布流程变化。

## Required Output

必须回写 GitHub：

```text
CI 归因结论：
失败分类：
相关日志摘要：
可能原因：
是否由本 PR 引入：
建议修复：
是否可自动修复：
是否触发 Owner Gate：
下一步：
```

## Forbidden

- 不得只凭错误片段直接大改代码。
- 不得忽略 changed files 与失败日志的关系。
- 不得绕过 Owner Gate 修复高风险问题。
- 不得把完整长日志粘贴到聊天。
- 不得连续自动修复超过约定次数。
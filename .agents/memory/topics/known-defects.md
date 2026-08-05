# 已知缺陷登记入口

> lifecycle: active-derived  
> source_type: GitHub dynamic facts / current machine evidence  
> source_ref: 当前 GitHub Issue/PR；legacy realtime 决策任务 #1243  
> reviewed_on: 2026-08-04

本文件不维护永久“所有条目均非回归”的缺陷清单。缺陷是否存在、是否由当前变更引入、是否已修复，只能由当前基线复现、GitHub Issue 和 Validation Evidence 判断。

## 登记规则

一个可复用缺陷摘要只有在以下条件全部满足时才可临时进入共享 memory：

- 存在开放 GitHub Issue；
- 当前 main/目标基线仍可复现；
- 有明确影响范围、复现方式和临时规避；
- 摘要只提供 Issue 指针，不复制日志和实现结论；
- Issue 关闭、修复合并或复现失效时立即删除摘要。

## 当前导航

- `HUAYAN_BUILD_REALTIME` 指向缺失 `services/realtime` 的 legacy 配置身份尚需 Owner/Architecture 裁决：#1243。
- 其他构建、测试、安装、Runtime 或环境故障必须查询当前开放 Issue、代码/CMake/测试和 PR Evidence；本文件不提供默认“既存缺陷”豁免。

## 已退役内容

以下历史条目已从共享 memory 移除，不再自动用于失败分类：

- HuayanRuntime 旧链接失败和固定 LNK2019 计数；
- `services/realtime` 缺失的历史规避命令（仅保留决策 Issue #1243）；
- spdlog 固定离线参数；
- 旧 `docs/user/*` 安装失败；
- 某台机器无 GCC/Clang 导致的测试限制。

Validation 遇到失败时必须按当前证据分类为 regression、pre-existing-defect、environment 或 infrastructure；不能仅引用旧 memory 结论。

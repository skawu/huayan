# 工具适配与诊断入口

> lifecycle: active-derived  
> source_type: Registry / Adapter manifest / current Issue evidence  
> source_ref: `.agents/registry.json`、`.agents/adapters/manifest.json`、相关 Skill、当前 GitHub Issue/PR  
> reviewed_on: 2026-08-04

本文件不保存某个 Coding Agent、某台机器、某个代理、某次会话或某个 CLI 的长期陷阱清单。

## 入口规则

- 工具专属 mode、permission、temperature、目标路径和同步行为进入 `.agents/adapters/`，全部 `canonical=false`；
- 项目执行方法进入 Registry 登记的 Rule/Skill；
- Qt/QML/CMake 故障按 Registry 条件加载 `qt-cmake-qml-debug`；
- 当前环境、网络、Runner、代理、LFS、partial clone、QtTest 或 CLI 问题进入当前 Issue/PR Evidence；
- 可跨 Agent 稳定复用的陷阱，只有在有正式来源、明确适用范围且不绑定个人环境时，才能通过独立治理任务重新登记。

## 不得默认继承

以下旧内容全部退役，不能作为所有 Agent 的默认行为：

- 固定 300 秒命令上限、后台分离结论和某个 `execute_command` 护栏；
- 固定 PowerShell/cmd 解析技巧、代理地址和 Git 网络绕过；
- 索引级 Git commit-tree 管线、partial clone 对象回填和特定 rebase 包装结论；
- 固定中文 gh/commit 乱码规避；
- QtTest 输出、offscreen 字体、QML 属性或 createTemporaryObject 的历史 workaround；
- `.gitignore` 行号、open62541 参数、GitHub Actions 配额数值和个人 billing 查询；
- CodeGraph npm 包、升级或索引维护命令。

## 失败处理

- 当前工具问题由 Validation 按证据分类为 environment 或 infrastructure；
- 不能用本文件把某个失败预先标记为“已知陷阱”或“与本次无关”；
- 需要外部工具、网络、凭据、遥测或权限时触发 Owner Gate；
- 需要改变通用 Rule/Skill 时建立独立治理 Issue，不在业务 PR 顺手固化本机经验。

当前共享 memory 没有保留任何工具级稳定事实；本文件仅作为正确所有者的导航。

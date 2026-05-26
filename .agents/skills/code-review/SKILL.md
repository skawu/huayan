# code-review（代码审查）

## 用途
提交前代码审查，涵盖需求匹配、无关变更、测试、文档、安全、Qt/QML/CMake 合规、许可证。

## 审查项
- [ ] 需求匹配 — 代码实现是否与 Issue 一致
- [ ] 无关变更 — 是否修改了 Issue 未提及的文件
- [ ] 测试 — 已提供测试或验证证据
- [ ] 文档 — 行为变更时文档已更新
- [ ] 安全 — 无机密、令牌、路径遍历
- [ ] Qt/QML/CMake — QML 变更检查 resources.qrc，C++ 变更检查 CMakeLists.txt
- [ ] 许可证 — 无 GPL-only / Commercial-only 依赖
- [ ] PR 卫生 — body 完整、无空白符问题

## 输出
每个审查项给出 pass / warn / fail。

## 禁止
- 不得合并或批准 — 仅报告。
- 不得在审查中修改代码。

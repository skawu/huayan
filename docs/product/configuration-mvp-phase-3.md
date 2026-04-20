# 组态 MVP Phase 3

## 1. Designer 可见编辑链比 phase 2 多了什么

- 绑定列表支持直接选择并删除已有条目
- 动作列表支持直接选择并删除已有条目
- 绑定与动作编辑区支持“清空编辑”回到新增状态
- 当前最小可见配置链已经从“可回填”推进到“可新增 / 可替换 / 可删除”

## 2. 一键回归入口固化了什么

- 新增统一入口 `tools/validation/Invoke-MvpRegression.ps1`
- 串起 install 后 Designer 短时验证、install 后 Runtime 短时验证、正式样例工程闭环验证
- 统一输出 JSON 摘要，减少手工拼接命令

## 3. 样例工程本轮再收口了什么

- 统一 `metadata.sample`、`name`、`title`、标签说明等命名
- 保持正式样例中的 binding/action 路径清晰可读
- 保证 install 后 Runtime 可直接加载同一份样例工程

## 4. 本轮真实工程结构动作是什么

- 将验证脚本目录进一步分层为 `tools/validation/core`、`tools/validation/smoke`、`tools/validation/regression`
- 新增统一入口脚本，避免后续继续堆叠零散验证命令

## 5. 下一轮准备如何推进到更稳定的交付态

1. 继续扩 binding/action 的执行深度
2. 继续扩 Inspector 可见字段和配置能力
3. 继续收口 install/deploy 后的一键验证与回归输出
4. 继续减少 `DesignerShell.qml` 与 `RuntimeProjectScene.qml` 的职责堆积

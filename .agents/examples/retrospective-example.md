# 示例：QML 加载 Bug 复盘

## 场景

运行时在第 2 页崩溃。根因：缺失 resources.qrc 条目。

## 输入素材

- Bug Issue 和修复 PR
- debug-radar 输出
- 时间线：添加 QML → 漏了 qrc → 崩溃 → 由 qt-cmake-qml-debug 发现

## 调用 Skill

- `retrospective-bot`

## 执行步骤

1. 总结：新 QML 文件未在 resources.qrc 注册 → 运行时崩溃。
2. 根因：开发者忘记更新 resources.qrc。
3. 修复：在 resources.qrc 添加缺失条目。
4. 预防：更新 code-review 的 checklist，增加 qrc 验证。

## 预期输出

| 项 | 详情 |
|----|------|
| 发生了什么 | 第 2 页导航时崩溃 |
| 根因 | 缺失 resources.qrc 条目 |
| 修复 | 在 resources.qrc 添加条目 |
| 预防 | 在 code-review 增加 qrc 检查 |

## 禁止

- 不指责开发者。
- 不无改进措施就关闭。

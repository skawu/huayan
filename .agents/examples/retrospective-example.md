# 示例：QML 加载 Bug 复盘

## 场景
Runtime 在导航到页面 2 时崩溃。根因：缺少 resources.qrc 条目。

## 输入材料
- Bug Issue 和修复 PR
- `debug-radar` 输出
- 时间线：添加 QML → 遗漏 qrc → 崩溃 → 被 `qt-cmake-qml-debug` 发现

## 调用技能
- `retrospective-bot`

## 执行步骤
1. 摘要：新 QML 文件未加入 resources.qrc → 运行时崩溃。
2. 根因：开发忘记更新 resources.qrc。
3. 修复：向 resources.qrc 添加缺失条目。
4. 预防：更新 `code-review` 检查清单增加 qrc 验证。

## 预期输出
| 项目 | 详情 |
|------|------|
| 发生了什么 | 页面 2 导航时崩溃 |
| 根因 | 缺少 resources.qrc 条目 |
| 修复 | 向 resources.qrc 添加条目 |
| 预防 | code-review 增加 qrc 检查 |

## 禁止
- 不得追责。
- 不得无行动项关闭。

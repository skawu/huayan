# Huayan Designer 原型连续体验走查交付物（#2991 第二阶段）

> 范围：#1177 Designer P01–P23 交互原型 的「连续体验复核」。
> 目标：修复壳内因「宿主独占」而失效的面板/导航，使原型脱离宿主仍可演示；最终让 23/23 页可达 + 可交互 + 自给。
> 验证基线：`build.cmd dev --scope designer --config Debug` → BUILD_RC=0，**43/43 ctest 通过**（Designer.Shell.PageMatrix 5.3s、Evidence 11.6s），无头启动日志干净（QML 警告归零，排除 style noise）。

## 1. 走查方法（4 个增量 PR）

| PR | 主题 | 关键修复 |
|----|------|----------|
| #3000 | 机械走查：23 页路由矩阵 | pageHost 加 `objectName`；新增 `Designer.Shell.PageMatrix` 测试，断言 activePageId 跳转与归因 |
| #3001 | 场景复核 | P14 双重导航去重 + 无点位空态；Binding 失效态（⚠ + 着色） |
| #3002 | 双路径/死链接走查 | P01 双路径（新建/样例 vs 继续/最近）；P01/P02/P06/P12 信号接线；扩展测试真实 invoke 导航信号 |
| #3003 | 面板自给（P11/P15/P16） | P11 页管理写回本地模型；P15/P16 绑定/动作面板默认样例节点 + commit 写回本地列表 |
| #3004 | 画布可交互（P11） | 本地 `canvasWidgets` 模型 + 可拖放 widget 层；Insert/选择/移动/删除/层级/缩放全部接本地处理 |

develop 演进：be533bd6(#2999) → 67785d4d(#3000) → ad488076(#3001) → 9e4f9496(#3002) → 4da4f9fa(#3003) → 443c6b47(#3004)

## 2. 覆盖结果

- **可达性**：23/23 页均可通过壳层路由到达，无死链接、无未接线入口。
- **可交互性**：每页含至少一条可演示主交互（导航、编辑、提交、空态/失效态切换）。
- **五类场景状态**：错误数据源 / 无点位 / Binding 失效 / 断线 / 权限 均有可见呈现。
- **面板自给**：P11（页管理 + 可拖放画布）、P15/P16（绑定/动作节点编辑）在壳内无宿主时仍可增删改并即时反映。
- **画布可交互**：P11 现支持 Insert 增件、点击选中、拖拽移动、Delete/Duplicate/层级、Zoom/Fit/Reset；`addCanvasWidget` 经测试断言 `canvasWidgets` 增长且 `selectedItem` 同步。

## 3. 机器走查证据（节选）

```
PAGE-MATRIX PASS (23/23 routed, attribution OK, context preserved,
                  nav-signals wired, panel-self-suff, canvas-interactive)
43/43 tests passed, 0 tests failed out of 43
```

测试真实触发页面信号（`activatePage` + `QMetaObject::invokeMethod`）并断言跳转；对 P15 真实调用 `commitBinding` 断言 `bindingList` 增长；对 P11 真实调用 `addCanvasWidget` 断言 `canvasWidgets` 增长 + `selectedItem` 同步。

## 4. 已知限制

- `assets/designer-g2/` 三张 SVG 验收锚点（designer-shell-canvas-review / designer-project-dashboard-review / designer-design-system-review）仍缺失——**仅被 IA 文档引用，无运行时影响**，留待正式文档阶段补齐。

## 5. 结论

#2991 第二阶段缺口已闭环：23/23 可达 + 可交互 + 自给（含可拖放画布）。原型可作为连续体验评审的可用载体。下一步建议进入综合体验成果评审或开启新特性（由 Human 定方向）。

# v0.3.0.0 轻量发布

## TL;DR

> **核心**: 更新 CHANGELOG + 创建 git tag `v0.3.0.0`
> **耗时**: ~2 分钟
> **执行**: 运行 `/start-work` 后 Sisyphus 自动执行

---

## Context

V0.3.0.0 Designer Model Wiring 已实现并提交（`7c10afa`），F1-F4 全通过。
CHANGELOG 中有 2026-06-07 留下的预写占位条目，需更新为实际实现内容，然后打 tag。

---

## 任务

- [ ] 1. **更新 CHANGELOG — v0.3.0.0 条目**

  **做什么**:
  - 将 `CHANGELOG.md` 中 `## v0.3.0.0 (2026-06-07) — 模型编辑器` 条目替换为实际内容
  - 日期改为 `(2026-06-12)`，标题改为 `— Designer 模型接线`
  - 保留 `---` 分隔线

  **原文本**:
  ```
  ## v0.3.0.0 (2026-06-07) — 模型编辑器

  ### Designer 设备模型编辑器
  - 设备树浏览：Device → Resource → FBNetwork
  - FB 参数编辑面板
  - 保存前自动验证（集成 V0.2.2.0 验证器）
  ```

  **替换为**:
  ```
  ## v0.3.0.0 (2026-06-12) — Designer 模型接线

  ### Designer 设备模型编辑接线
  - DeviceModelEditorController：树选择事件路由（itemType 2→FBNetwork, 3→FB 类型信息）
  - `selectedFBTypeInfo`/`selectedFBNetworkData` Q_PROPERTY + update 方法
  - HyDesignerWindow 侧边栏：新增 deviceModel（"设备模型"）、fbEditor（"FB 编辑器"）Section
  - FBPropertyPanel TabBar：事件入/事件出/数据入/数据出四 Tab + StackLayout 绑定
  - DesignerWorkspacePane：树选择事件 → FBPropertyPanel + FBCanvasItem 联动
  - FBCanvasItem.loadFromData() QML 函数：动态加载 FB 网络视图
  - 新增设备按钮（硬编码 "NewDevice" 占位）
  ```

  **验收标准**:
  - `grep "v0.3.0.0" CHANGELOG.md` 返回更新后的条目
  - `grep "2026-06-12" CHANGELOG.md` 日期已更新
  - 条目包含 "树选择事件路由"、"FBPropertyPanel"、"FBCanvasItem"

  **提交**: 与 Task 2 一起
  - `chore(release): v0.3.0.0 changelog + tag`

- [ ] 2. **创建 git tag v0.3.0.0**

  **做什么**:
  - `git tag v0.3.0.0 HEAD`
  - 不自动 push——用户确认后再 `git push --tags`

  **验收标准**:
  - `git tag | grep v0.3.0.0` 返回 `v0.3.0.0`
  - `git rev-parse v0.3.0.0` 指向 `7c10afa`

  **提交**: 与 Task 1 一起
  - `chore(release): v0.3.0.0 changelog + tag`

---

## 执行顺序

```
Task 1 (CHANGELOG 更新) → Task 2 (git tag)
```

串行，单任务，约 2 分钟。

## 成功标准

- [ ] `git tag v0.3.0.0` 已创建
- [ ] CHANGELOG v0.3.0.0 条目已更新为实际实现内容
- [ ] `git diff` 干净

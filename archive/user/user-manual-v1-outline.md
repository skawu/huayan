# 华颜 V1 用户手册骨架

> Status: archived
> Language: CN
> Archived reason: V1-era outline only, never completed; superseded by 07-release/ user docs (Issue #612)
> Last updated: 2026-05-27

## 1. 产品简介
1. 华颜 V1 是开源工业 SCADA 第一版（`V1.0.0.0`）。
2. 包含 `Designer`（工程编辑）与 `Runtime`（工程运行）两部分。

## 2. 安装与启动
1. 按发布包内快速说明完成安装。
2. 启动 Designer：`bin/SCADADesigner.exe`。
3. 启动 Runtime：`bin/SCADARuntime.exe --project <工程路径>`。

## 3. 工程打开与保存
1. 在 Designer 中打开 `.hy` 工程（旧 `.huayan.json` 格式仍兼容）。
2. 选中组件后在 Inspector 编辑基础属性。
3. 保存工程到新路径，生成可复用工程文件。

## 4. Runtime 加载工程
1. 使用 `--project` 参数加载工程。
2. 验证页面、数据绑定和动作行为是否生效。

## 5. V1 样例工程
1. 主样例：`examples/projects/v1/huayan-v1-baseline.hy`。
2. 场景样例：`examples/projects/v1/scenarios/*.hy`。
3. 详细说明见：`docs/user/sample-projects-v1.md`。

## 6. 第一小时体验
1. 逐步教程见：`docs/user/first-hour-experience-v1.md`。
2. 目标是在 1 小时内完成"打开样例 -> 编辑属性 -> 保存新工程 -> Runtime 加载"。

## 7. 常见问题
1. 工程无法打开或保存。
2. Runtime 启动后页面未显示或数据未更新。
3. 样例加载失败或动作未触发。

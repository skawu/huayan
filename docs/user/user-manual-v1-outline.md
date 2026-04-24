# 华颜 V1 用户手册骨架

## 1. 产品简介
1. 华颜 V1 是开源工业 SCADA 第一版（`V1.0.0.0`）。
2. 包含 Designer（工程编辑）和 Runtime（工程运行）两个主程序。

## 2. 安装与启动
1. 按发布包说明完成安装。
2. 启动 Designer：`SCADADesigner.exe`。
3. 启动 Runtime：`SCADARuntime.exe --project <工程文件>`。

## 3. 工程打开与保存
1. 在 Designer 中打开 `.huayan.json` 工程。
2. **编辑基础属性**：
   - 选择组件，在 Inspector 面板中编辑属性
   - 支持编辑 label、value、unit、status 等基础属性
   - 支持编辑 actionName/actionId 等操作属性
3. 保存工程到指定路径，生成 `ProjectDocument`。

## 4. Runtime 加载工程
1. 使用 `--project` 加载工程。
2. 验证页面切换、字段显示与动作行为。
3. 验证编辑后的属性能正确显示。

## 5. 正式样例使用
1. 主样例：`examples/projects/v1/huayan-v1-baseline.huayan.json`
2. 场景样例：`examples/projects/v1/scenarios/*.huayan.json`
3. 详细说明参见：`docs/user/sample-projects-v1.md`

## 6. 基本组态与监控操作
1. 查看 `tags` 与组件字段映射关系。
2. 查看 `bindingModels` 如何驱动页面字段。
3. 查看 `actionModels` 如何触发页面动作。

## 7. 常见问题占位
1. 工程无法打开或保存失败。
2. Runtime 启动后页面未显示。
3. 样例加载失败或字段未更新。

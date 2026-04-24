# 华颜 V1.0.0.0 发布包快速开始

## 1. 解压后目录重点
- `README_CN.md`：发布包根目录快速开始入口
- `bin/SCADADesigner.exe`：Designer 启动文件
- `bin/SCADARuntime.exe`：Runtime 启动文件
- `examples/projects/v1/huayan-v1-baseline.huayan.json`：V1 主样例
- `examples/projects/v1/scenarios/*.huayan.json`：5 个工业场景样例
- `docs/user/sample-projects-v1.md`：样例说明

## 2. 启动 Designer
1. 进入发布包根目录。
2. 运行 `bin/SCADADesigner.exe`。
3. 在 Designer 中打开 `.huayan.json` 工程文件。

## 3. 启动 Runtime 并加载样例
1. 打开命令行并进入发布包根目录。
2. 执行：
   - `bin/SCADARuntime.exe --project examples/projects/v1/huayan-v1-baseline.huayan.json`
3. 如需切换到场景样例，将 `--project` 参数改为 `examples/projects/v1/scenarios/` 下对应文件。

## 4. 推荐先看的样例
- `huayan-v1-baseline.huayan.json`：V1 主样例（3 张核心页面）
- `scenarios/conveyor-line-monitoring.huayan.json`
- `scenarios/pump-station-monitoring.huayan.json`
- `scenarios/silo-storage-monitoring.huayan.json`
- `scenarios/video-joint-monitoring.huayan.json`
- `scenarios/power-environment-monitoring.huayan.json`

## 5. 常见问题
- 启动失败：确认从发布包根目录启动，且 `bin/`、`plugins/`、`qml/` 目录完整。
- 样例加载失败：确认工程路径存在且文件后缀为 `.huayan.json`。
- 命令行参数无效：检查 `--project` 路径分隔符与文件名拼写。

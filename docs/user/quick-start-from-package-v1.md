# 华颜 V1 发布包快速开始

## 1. 解压后先检查
在发布包根目录确认以下文件存在：
- `bin/SCADADesigner.exe`
- `bin/SCADARuntime.exe`
- `examples/projects/v1/huayan-v1-baseline.huayan.json`
- `examples/projects/v1/scenarios/`
- `docs/user/sample-projects-v1.md`
- `docs/user/first-hour-experience-v1.md`

## 2. 启动 Designer
```powershell
bin/SCADADesigner.exe
```

## 3. 启动 Runtime 并加载主样例
```powershell
bin/SCADARuntime.exe --project examples/projects/v1/huayan-v1-baseline.huayan.json
```

## 4. 打开场景样例
可从以下目录选择场景样例：
- `examples/projects/v1/scenarios/conveyor-line-monitoring.huayan.json`
- `examples/projects/v1/scenarios/pump-station-monitoring.huayan.json`
- `examples/projects/v1/scenarios/silo-storage-monitoring.huayan.json`
- `examples/projects/v1/scenarios/video-joint-monitoring.huayan.json`
- `examples/projects/v1/scenarios/power-environment-monitoring.huayan.json`

## 5. 推荐下一步
1. 阅读样例说明：`docs/user/sample-projects-v1.md`
2. 按教程完成一次编辑闭环：`docs/user/first-hour-experience-v1.md`

<!-- required-markers: README_CN.md -->

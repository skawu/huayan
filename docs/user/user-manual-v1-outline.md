# 华颜 V1 用户手册骨架

## 1. 产品简介
1. 华颜 V1 是开源工业 SCADA 第一版（V1.0.0.0）。
2. 包含 Designer（工程编辑）和 Runtime（工程运行）两个主程序。

## 2. 安装与启动
1. 按发布包说明完成安装。
2. 启动 Designer：`SCADADesigner.exe`。
3. 启动 Runtime：`SCADARuntime.exe --project <工程文件>`。

## 3. Designer 基本使用
1. 新建或打开工程。
2. 插入组件并调整属性。
3. 配置 tags、bindingModels、actionModels。

## 4. 工程打开与保存
1. 打开工程：选择 `.huayan.json` 文件。
2. 保存工程：保存到指定路径，输出 `ProjectDocument`。
3. 保存后工程至少应包含：
   - pages
   - items
   - tags
   - bindingModels
   - actionModels

## 5. Runtime 基本使用
1. 使用 `--project` 加载工程文件。
2. 进入页面运行态查看。
3. 验证页面渲染与数据更新是否正常。

## 6. 加载正式 V1 样例
1. 样例路径：`examples/projects/v1/huayan-v1-baseline.huayan.json`。
2. 推荐验证：
   - Designer 打开样例并保存副本。
   - Runtime 加载保存副本并运行。

## 7. FAQ
1. 工程文件无法打开怎么办？
2. Runtime 启动后页面未显示怎么办？
3. 保存后工程结构缺字段怎么办？

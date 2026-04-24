# 华颜 V1.0.0.0 发布闸门

## 1. 功能清单对齐
发布准入必须同时满足：
1. `docs/product/v1-feature-list.md` 中 V1.0.0.0 必做项达到封版要求。
2. 本文档的工程验证与交付验证全部通过。

## 2. 必过项
1. 顶层 `build/` 完成 `configure / build / install`。
2. Designer 正式 exe 启动并通过 `Designer smoke`。
3. Runtime 正式 exe 启动并通过 `Runtime smoke`。
4. Runtime 成功加载正式 V1 样例：`examples/projects/v1/huayan-v1-baseline.huayan.json`。
5. 工程闭环验证通过：Designer 保存后的工程可被 Runtime 加载。
6. Product pipeline 通过。
7. ZIP 包生成成功且结构校验通过。
8. 编码检查通过。
9. 最终仓库已 push 且 `git status --short --branch` 干净。

## 3. 阻断项
1. configure/build/install 任一步失败。
2. Designer 或 Runtime 正式 exe 无法稳定启动。
3. Runtime 无法加载正式 V1 样例或闭环保存产物。
4. 样例/文档/脚本编码损坏，或 JSON 非法。
5. 交付产物缺失（pipeline 或 zip 未通过）。
6. 最终未 push 或仓库状态不干净。

## 4. dxcompiler/dxil 结论（当前版本）
1. 定性：`dxcompiler.dll / dxil.dll` 当前为非阻断项。
2. 依据：
   - install 目录中存在 `build/install/bin/dxcompiler.dll` 与 `build/install/bin/dxil.dll`；
   - Designer/Runtime 与样例加载链路通过；
   - pipeline 与 package 校验通过。
3. 后续动作：继续降低 deploy 告警噪声，但不影响 V1.0.0.0 准入判定。

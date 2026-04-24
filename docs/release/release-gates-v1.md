# 华颜 V1.0.0.0 发布闸门

## 必过项

1. 顶层 `build/` 完成 `configure / build / install`
2. Designer 正式 exe 可视界面验收通过（含 **Designer smoke**）
3. Runtime 正式 exe 可视界面验收通过（含 **Runtime smoke**）
4. Runtime 成功加载正式 V1 样例：`examples/projects/v1/huayan-v1-baseline.huayan.json`
5. 当前版本真实截图已落地：`docs/release/screenshots/v1.0.0.0/`
6. Product pipeline 通过
7. ZIP 发布包生成成功
8. 编码检查通过
9. 最终仓库已 push 且 `git status --short --branch` 干净

## 阻断发布项

- configure/build/install 任一步失败
- Designer 或 Runtime 正式 exe 界面不可见
- Runtime 无法加载正式 V1 样例
- 缺失当前版本真实截图，或截图不是本版本正式 exe 生成
- ZIP 产物缺失或内容不完整
- 文档、样例、脚本出现编码损坏

## 可带风险项

- 不影响主链启动与样例加载的非阻断警告
- 非关键文档轻微排版问题

## dxcompiler/dxil 定性（当前版本）

1. 结论：`dxcompiler.dll / dxil.dll` 在 V1.0.0.0 判定为**非阻断项**
2. 依据：
   - install 目录可见 `build/install/bin/dxcompiler.dll` 与 `build/install/bin/dxil.dll`
   - Designer/Runtime 正式 exe 可视界面验收通过
   - Runtime 可加载正式 V1 样例并通过 smoke/pipeline
3. 风险说明：
   - `windeployqt` 在部分环境可能输出相关告警
   - 只要 install 后依赖完整且运行验收通过，不阻断当前发布
4. 后续动作：
   - 持续优化 deploy 检查，降低告警噪音
   - 发布前重复执行 install 后可视界面与样例加载验收

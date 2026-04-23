# 华颜 V1.0.0.0 发布闸门

## 必过项

1. 顶层 `build/` 完成 `configure / build / install`
2. Designer 正式 exe 可视界面验收通过
3. Runtime 正式 exe 可视界面验收通过
4. Runtime 成功加载正式 V1 样例 `examples/projects/v1/huayan-v1-baseline.huayan.json`
5. 当前版本真实截图已落到 `docs/release/screenshots/v1.0.0.0/`
6. Product pipeline 通过
7. ZIP 发布包生成成功
8. 编码检查通过
9. 最终仓库已 push 且 `git status --short --branch` 干净

## 阻断发布项

- configure、build、install 任一步失败
- Designer 或 Runtime 正式 exe 只能存活但界面不可见
- Runtime 无法加载正式 V1 样例
- 当前版本没有真实截图，或截图不来自正式 exe
- ZIP 包无法生成或内容不完整
- 文档、样例、脚本出现编码损坏

## 可带风险项

- 不影响启动与主链路的非阻断告警
- 非关键文案或轻微视觉瑕疵
- 不影响正式验收的 deploy 辅助告警

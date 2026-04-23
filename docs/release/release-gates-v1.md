# 华颜 V1.0.0.0 发布闸门

## 1. 必过项

1. 顶层 `build/` 完成 `configure/build/install`。
2. Designer 正式 exe 可视界面验证通过。
3. Runtime 正式 exe 可视界面验证通过。
4. Runtime 成功加载正式 V1 样例：`examples/projects/v1/huayan-v1-baseline.huayan.json`。
5. 产品流水线通过。
6. ZIP 包成功生成并完成校验。
7. 编码检查通过。
8. 仓库最终已 push 且 `git status --short --branch` 干净。
9. 当前版本真实截图已落到 `docs/release/screenshots/v1.0.0.0/`。

## 2. 阻断发布项

以下任一项存在即阻断：

- configure/build/install 任一步失败
- Designer 或 Runtime 正式 exe 无法显示可见界面
- Runtime 无法加载正式 V1 样例
- 当前版本没有真实截图，或截图并非来自正式 exe 可视界面
- ZIP 包无法生成或内容不完整
- 文档、样例或脚本出现编码损坏

## 3. 可带风险项

以下问题可记录后带风险发布：

- 非阻断视觉瑕疵
- 非关键文档细节问题
- `dxcompiler/dxil` 之外的不影响启动的轻量 deploy 告警

## 4. 截图要求

必须至少包含：

1. Designer 主界面
2. Runtime 主界面
3. 三张核心页面截图
4. 至少一张正式 V1 样例加载截图

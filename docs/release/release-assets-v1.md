# 华颜 V1 发布资产清单

## 1. 发布资产范围

华颜 V1 的发布资产包括：

- install 后正式 exe
- ZIP 包
- 正式样例工程
- 当前版本真实截图

## 2. V1.0.0.0 当前截图目录

正式截图目录：

- `docs/release/screenshots/v1.0.0.0/`

当前版本要求至少包含：

1. `01-designer-main.png`
2. `02-runtime-main.png`
3. `03-runtime-v1-overview.png`
4. `04-runtime-v1-video.png`
5. `05-runtime-v1-detail.png`

其中至少一张必须来自正式 V1 样例工程 `examples/projects/v1/huayan-v1-baseline.huayan.json` 的真实加载结果。

## 3. 截图质量要求

- 来源：当前版本正式 exe 可视界面
- 形式：PNG
- 内容：不得使用历史图、占位图、offscreen 图
- 分辨率：以当前本机真实窗口为准，要求清晰可读

## 4. 交付校验

发布前必须同时确认：

- Designer 正式 exe 可视界面可见
- Runtime 正式 exe 可视界面可见
- Runtime 可加载正式 V1 样例
- 截图目录已更新为当前版本真实截图

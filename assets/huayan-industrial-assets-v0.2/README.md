# Huayan Industrial Assets v0.2 Sample Pack

> Status: design-review-sample  
> Scope: 皮带机、转载点、水泵房三个核心样张 + 状态 Overlay + Manifest 语义升级

v0.2 不继续堆素材数量，先重做三类核心图元，用于验证 Huayan Designer 工业素材的正确方向。

## 本版原则

1. 设备图元走“微拟物工业 SVG”，不是低代码插画。
2. 状态层与设备本体分离，状态通过 overlay 挂载到 mount point。
3. Manifest 记录图元语义、状态变体、绑定属性、状态挂载点和业务标签。
4. SVG 作为源码资产入仓；PNG/WebP 作为预览或发布派生物。
5. 不使用第三方图片、字体文件或水印素材。

## 目录

```text
assets/
├─ manifest.json
├─ symbols/
│  ├─ conveyor/conveyor-side-v0.2.svg
│  ├─ transfer-station/transfer-station-v0.2.svg
│  └─ pump-room/pump-room-group-v0.2.svg
├─ overlays/status/status-overlay-v0.2.svg
└─ licenses/
preview/
└─ index.html
```

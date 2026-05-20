> Status: scoped-reference
> 本文档为特定功能的 PRD 或设计参考，不作为当前产品或技术架构事实源。
> 如与 canonical 架构冲突，请以以下文档为准：
> - `docs/00-project/documentation-index.md`
> - `docs/01-product/business-architecture.md`
> - `docs/03-architecture/technical-architecture.md`
> - `docs/03-architecture/runtime-frontend-backend-mqtt-architecture.md`

# 华颜 V1.0.0.0 图标与资产规范

## 1. 图标统一风格原则

- **线条风格**：所有 SVG 图标使用统一描边宽度（2px），圆角端点（stroke-linecap: round）。
- **配色**：使用华颜设计令牌中的语义色板，主色 `#90CAF9`（工业蓝），功能色按语义分配。
- **尺寸**：图标 viewBox 统一为 `0 0 24 24`，设备图标 viewBox 统一为 `0 0 48 48`。
- **简洁性**：优先使用简洁矢量图形，避免过度细节。

## 2. 尺寸建议

| 用途 | 建议尺寸 | 说明 |
| --- | --- | --- |
| 通用图标 | 24×24 | 工具栏、按钮、状态指示 |
| 设备图标 | 48×48 | 工业设备、流程节点 |
| 占位图 | 320×240 | 视频占位、空状态 |
| 背景图 | 按实际比例 | 面板背景、卡片纹理 |
| 流程资源 | 按实际比例 | 箭头、连接线、分隔线 |

## 3. SVG/PNG 使用规则

### SVG 优先

- 通用图标、设备图标、占位图、流程资源优先使用 SVG。
- SVG 文件必须为纯矢量，不嵌入位图。
- SVG 文件必须使用标准 XML 格式，不包含外部引用。

### PNG 限制

- PNG 仅用于无法用 SVG 表达的复杂纹理或照片类资源。
- PNG 必须压缩，单文件不超过 500KB。
- PNG 必须使用统一色彩空间（sRGB）。

## 4. 禁止事项

1. 禁止提交未经授权、来源不明的图片。
2. 禁止提交带个人信息、截图、水印的图片。
3. 禁止提交字体文件（.ttf、.otf、.woff 等）。
4. 禁止提交低质量、模糊、风格不一致的图标。
5. 禁止在资源路径中使用中文、空格或特殊字符。
6. 禁止 Designer / Runtime 各自维护一套独立资源。
7. 禁止使用深层相对路径（如 `../../assets/icons/`）引用资源。
8. 禁止提交与项目无关的图片资源。

## 5. 样例引用规范

1. 样例工程必须引用 `shared/resources/` 下的正式资源。
2. 样例工程不得直接引用 Designer 或 Runtime 内部路径。
3. 样例工程中的组件通过 QML 组件内部资源路径自动使用共享资源。
4. 样例工程文件（`.huayan.json`）本身不直接存储资源路径，资源由组件内部管理。

## 6. 文件管理规则

1. 所有资源文件必须放在 `shared/resources/` 下按类别归档。
2. 文件名必须遵循命名规范（`ic_*`、`dev_*`、`ph_*`、`bg_*`、`proc_*`）。
3. 新增资源必须在顶层 `resources.qrc` 中注册。
4. 删除资源前必须确认无 QML 文件引用。
5. 资源变更必须同步更新 `docs/06-design/resource-system-v1.md`。

# 文档编码规范

## 1. 默认编码

- 中文主文档统一使用 UTF-8
- 新增和更新文档默认使用 UTF-8 无 BOM
- 若旧文档带 BOM，且安全可改，本轮起优先收口为 UTF-8 无 BOM

## 2. 禁止事项

- 禁止使用会导致中文乱码的本地编码保存主文档
- 禁止把活动架构文档保存为本地工具默认的遗留编码
- 禁止提交已出现明显乱码的中文正文

## 3. 提交前最小检查

每次文档提交前，至少检查：

1. 中文标题和正文在仓库中可正常显示
2. PowerShell / 编辑器读取时不应出现大面积乱码
3. 本轮新增文档和改动文档都应保持 UTF-8

## 4. 本轮落地范围

本轮已优先按 UTF-8 重写或修正以下活跃文档：

- `docs/architecture/platform-workstreams-v1.md`
- `docs/architecture/project-model-v1.md`
- `docs/product/product-master-design-v1.md`
- `docs/architecture/configuration-loop-phase-1.md`

后续新增中文主文档继续按本规范执行。

## 5. phase 3 追加约束

- `configuration-loop-phase-2.md`
- `component-metadata-backbone.md`
- `document-encoding-policy.md`
- `configuration-loop-phase-3.md`

以上文档本轮继续按 UTF-8 无 BOM 收口。

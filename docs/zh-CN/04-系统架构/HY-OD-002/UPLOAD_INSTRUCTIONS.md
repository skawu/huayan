# HY-OD-002 V2.1 实体文件入仓执行指令

本文件仅用于 Draft PR #待创建 的临时执行说明，完成实体文件入仓并合并前必须删除。

## 固定输入

从受控交付位置取得以下两个已核准文件，禁止重新保存、转换或修改：

- `HY-OD-002_Huayan产品总体设计与系统架构设计文档_正式稿_V2.1.docx`
- `HY-OD-002_Huayan产品总体设计与系统架构设计文档_正式稿_V2.1.pdf`

## 目标路径

```text
docs/zh-CN/04-系统架构/HY-OD-002/
```

## 哈希

```text
9e6f5e78fb6af55f6e2912971fcc04c44295a912d49bd846103a04d03dd85c9a  HY-OD-002_Huayan产品总体设计与系统架构设计文档_正式稿_V2.1.docx
6232382166eb5485421f185c40993019023d8ed5c597eec3a74a6f56049f875d  HY-OD-002_Huayan产品总体设计与系统架构设计文档_正式稿_V2.1.pdf
```

## Git 操作

```bash
git fetch origin
git switch docs/hy-od-002-v2.1-artifacts
git pull --ff-only origin docs/hy-od-002-v2.1-artifacts

cp '<DOCX受控路径>' 'docs/zh-CN/04-系统架构/HY-OD-002/HY-OD-002_Huayan产品总体设计与系统架构设计文档_正式稿_V2.1.docx'
cp '<PDF受控路径>'  'docs/zh-CN/04-系统架构/HY-OD-002/HY-OD-002_Huayan产品总体设计与系统架构设计文档_正式稿_V2.1.pdf'

sha256sum -c 'docs/zh-CN/04-系统架构/HY-OD-002/SHA256SUMS.txt' --ignore-missing
```

哈希不一致立即停止，不得重新生成文件。

随后完成：

1. 将 `docs/manifest.yaml` 中 HY-OD-002 的 `source_path` 改为 `docs/zh-CN/04-系统架构/HY-OD-002/README.md`；
2. 更新 `docs/zh-CN/README.md` 和 `docs/zh-CN/04-系统架构/README.md` 指向新目录；
3. 删除旧文件：
   - `docs/zh-CN/04-系统架构/Huayan产品总体设计与系统架构设计文档.md`
   - `docs/zh-CN/04-系统架构/HY-OD-002-V2.1-SHA256SUMS.txt`
4. 删除本临时执行说明 `UPLOAD_INSTRUCTIONS.md`；
5. 执行文档治理、编码和入口检查；
6. 在 PR 中回写文件大小、SHA-256、验证命令与结果。

## 禁止事项

- 不修改 DOCX/PDF 内容、元数据和版式；
- 不提交 ZIP、中间版本、渲染图片或临时转换文件；
- 不启用 Git LFS；
- 不改动产品与架构语义。

# HY-OD-002 V2.1 实体文件入仓执行指令

本文件仅服务 Issue #1285 / Draft PR，完成入仓并合并前必须删除。

## 目标

将以下两个已核准文件原样提交到当前目录：

- `HY-OD-002_Huayan产品总体设计与系统架构设计文档_正式稿_V2.1.docx`
- `HY-OD-002_Huayan产品总体设计与系统架构设计文档_正式稿_V2.1.pdf`

## 固定哈希

```text
9e6f5e78fb6af55f6e2912971fcc04c44295a912d49bd846103a04d03dd85c9a  HY-OD-002_Huayan产品总体设计与系统架构设计文档_正式稿_V2.1.docx
6232382166eb5485421f185c40993019023d8ed5c597eec3a74a6f56049f875d  HY-OD-002_Huayan产品总体设计与系统架构设计文档_正式稿_V2.1.pdf
```

哈希不一致立即停止，不得重新保存、转换、生成或替换文件。

## 分支与操作

```bash
git fetch origin
git switch docs/hy-od-002-v2.1-artifacts-clean
git pull --ff-only origin docs/hy-od-002-v2.1-artifacts-clean

cp '<DOCX受控路径>' 'docs/zh-CN/04-系统架构/HY-OD-002/HY-OD-002_Huayan产品总体设计与系统架构设计文档_正式稿_V2.1.docx'
cp '<PDF受控路径>'  'docs/zh-CN/04-系统架构/HY-OD-002/HY-OD-002_Huayan产品总体设计与系统架构设计文档_正式稿_V2.1.pdf'

cd 'docs/zh-CN/04-系统架构/HY-OD-002'
sha256sum -c SHA256SUMS.txt --ignore-missing
cd -
```

随后：

1. 将 `docs/manifest.yaml` 中 HY-OD-002 的 `source_path` 改为 `docs/zh-CN/04-系统架构/HY-OD-002/README.md`；
2. 更新 `docs/zh-CN/README.md` 和 `docs/zh-CN/04-系统架构/README.md` 指向新目录；
3. 删除旧文件：
   - `docs/zh-CN/04-系统架构/Huayan产品总体设计与系统架构设计文档.md`
   - `docs/zh-CN/04-系统架构/HY-OD-002-V2.1-SHA256SUMS.txt`
4. 删除本临时执行说明；
5. 执行：

```bash
python tools/docs/render_control_header.py --check
python tools/docs/validate_docs.py --changed-base origin/main --strict-legacy
python tools/docs/inventory.py
python tools/quality/check_text_encoding.py
```

6. 在 PR 中回写文件大小、SHA-256、验证命令和结果；
7. 转 Ready 前确认分支已同步最新 `main`。

## 禁止范围

- 不修改 DOCX/PDF 内容、元数据、目录、编号、图片或版式；
- 不提交 ZIP、中间稿、渲染图片和临时转换文件；
- 不启用 Git LFS；
- 不改动产品、模型、工程格式、Designer/Runtime 或安全边界。

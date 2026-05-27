#!/usr/bin/env python3
"""
Office 交付件校验脚本 — 检查 .docx / .pptx / .xlsx 的完整性和格式质量。

用法:
  python validate_docx.py <文件路径>
   python validate_docx.py          # 自动检查输出目录下所有 Office 文件

校验项:
  1. 文件存在且可读
  2. 内部结构完整 (含所需部件)
  3. 页数估算 (docx 基于段落数)
  4. 表格表头是否存在 (docx)
  5. 占位符残留检查
  6. TOC 域是否存在 (docx)
  7. 页眉页脚是否存在
"""

import os, sys, re, zipfile, xml.etree.ElementTree as ET

NS = {
    'w': 'http://schemas.openxmlformats.org/wordprocessingml/2006/main',
    'a': 'http://schemas.openxmlformats.org/drawingml/2006/main',
    'r': 'http://schemas.openxmlformats.org/officeDocument/2006/relationships',
    'wp': 'http://schemas.openxmlformats.org/drawingml/2006/wordprocessingDrawing',
}

W = 'http://schemas.openxmlformats.org/wordprocessingml/2006/main'


def check_file_exists(path):
    if not os.path.isfile(path):
        return False, f"文件不存在: {path}"
    size_kb = os.path.getsize(path) / 1024
    return True, f"文件存在 ({size_kb:.1f} KB)"


def check_file_structure(path):
    """检查 OOXML 内部文件结构."""
    required_parts_docx = [
        '[Content_Types].xml',
        'word/document.xml',
    ]
    required_parts_pptx = [
        '[Content_Types].xml',
        'ppt/presentation.xml',
    ]
    required_parts_xlsx = [
        '[Content_Types].xml',
        'xl/workbook.xml',
    ]
    try:
        with zipfile.ZipFile(path, 'r') as z:
            names = z.namelist()
    except zipfile.BadZipFile:
        return False, "不是有效的 ZIP/OOXML 文件"

    ext = os.path.splitext(path)[1].lower()
    if ext == '.docx':
        required = required_parts_docx
    elif ext == '.pptx':
        required = required_parts_pptx
    elif ext == '.xlsx':
        required = required_parts_xlsx
    else:
        required = []

    missing = [p for p in required if p not in names]
    if missing:
        return False, f"缺少内部文件: {missing}"

    info = []
    # 检查 document.xml 大小
    if 'word/document.xml' in names:
        info_zi = z.getinfo('word/document.xml')
        info.append(f"document.xml: {info_zi.file_size / 1024:.0f} KB")
    return True, "结构完整 (" + ", ".join(info) + ")"


def check_placeholders(path):
    """检查常见的占位符残留."""
    placeholders = ['<<', '>>', '{{', '}}', '${', 'TODO',
                    '请在此处', '单击此处', '在此键入',
                    'placeholder', 'PLACEHOLDER']
    found = []
    try:
        with zipfile.ZipFile(path, 'r') as z:
            for name in z.namelist():
                if name.startswith('word/') and name.endswith('.xml'):
                    content = z.read(name).decode('utf-8', errors='ignore')
                    for ph in placeholders:
                        if ph in content:
                            # Find context
                            idx = content.find(ph)
                            ctx = content[max(0, idx - 20):idx + len(ph) + 20]
                            found.append(f"  [{name}] ...{ctx}...")
    except Exception:
        return False, f"占位符检查失败"
    if found:
        return False, f"发现 {len(found)} 处占位符残留:\n" + "\n".join(found[:10])
    return True, "无占位符残留"


def check_toc_field(path):
    """检查 docx 中是否包含 TOC 域."""
    try:
        with zipfile.ZipFile(path, 'r') as z:
            if 'word/document.xml' not in z.namelist():
                return False, "无 word/document.xml"
            tree = ET.parse(z.open('word/document.xml'))
            root = tree.getroot()
            # 搜索 TOC field
            for instr in root.iter(f'{{{NS["w"]}}}instrText'):
                if instr.text and 'TOC' in instr.text:
                    return True, "TOC 域存在"
            return False, "未找到 TOC 域"
    except Exception as e:
        return False, f"TOC 检查失败: {e}"


def check_tables(path):
    """检查 docx 中表格数量、表头及跨页表头标记."""
    try:
        with zipfile.ZipFile(path, 'r') as z:
            tree = ET.parse(z.open('word/document.xml'))
            root = tree.getroot()
            tables = root.findall(f'.//{{{W}}}tbl')
            if not tables:
                return True, "无表格"
            shading_count = 0
            header_marked_count = 0
            for tbl in tables:
                rows = tbl.findall(f'.//{{{W}}}tr')
                # Check for tblHeader
                for tr in rows[:1]:
                    trPr = tr.find(f'{{{W}}}trPr')
                    if trPr is not None:
                        hdr = trPr.find(f'{{{W}}}tblHeader')
                        if hdr is not None:
                            header_marked_count += 1
                # Check for header shading
                for tc in tbl.findall(f'.//{{{W}}}tc'):
                    tc_pr = tc.find(f'{{{W}}}tcPr')
                    if tc_pr is not None:
                        shd = tc_pr.find(f'{{{W}}}shd')
                        if shd is not None:
                            fill = shd.get(f'{{{W}}}fill')
                            if fill and fill != 'auto':
                                shading_count += 1
                                break
            detail = f"表格 {len(tables)} 个"
            detail += f" (含表头着色: {shading_count})"
            detail += f" (跨页表头: {header_marked_count})"
            return True, detail
    except Exception as e:
        return False, f"表格检查失败: {e}"


def check_headers_footers(path):
    """检查 docx 页眉页脚."""
    try:
        with zipfile.ZipFile(path, 'r') as z:
            names = z.namelist()
            headers = [n for n in names if n.startswith('word/header')]
            footers = [n for n in names if n.startswith('word/footer')]
            h_info = f"页眉 {len(headers)} 个" if headers else "无页眉"
            f_info = f"页脚 {len(footers)} 个" if footers else "无页脚"
            return True, f"{h_info}, {f_info}"
    except Exception as e:
        return False, f"页眉页脚检查失败: {e}"


def check_font_consistency(path):
    """检查字体一致性 — 检测英文正文字体中是否混入 Calibri."""
    try:
        with zipfile.ZipFile(path, 'r') as z:
            tree = ET.parse(z.open('word/document.xml'))
            root = tree.getroot()
            calibri_count = 0
            tnr_count = 0
            heading_count = 0
            for rFonts in root.findall(f'.//{{{W}}}rFonts'):
                ascii_f = rFonts.get(f'{{{W}}}ascii')
                ea_f = rFonts.get(f'{{{W}}}eastAsia')
                if ascii_f == 'Calibri':
                    calibri_count += 1
                elif ascii_f == 'Times New Roman':
                    tnr_count += 1
                elif ascii_f == 'Arial':
                    heading_count += 1
            msg = f"Times New Roman: {tnr_count}, Calibri: {calibri_count}, Arial(标题): {heading_count}"
            if calibri_count > 0:
                msg += f" — [注意] 存在 {calibri_count} 处 Calibri 字体，建议统一为 TNR"
                return False, msg
            return True, msg
    except Exception as e:
        return False, f"字体检查失败: {e}"


def validate(path):
    print(f"\n{'='*60}")
    print(f"  校验: {os.path.basename(path)}")
    print(f"{'='*60}")

    checks = [
        ("文件存在", check_file_exists),
        ("内部结构", check_file_structure),
        ("页眉页脚", check_headers_footers),
        ("占位符", check_placeholders),
        ("字体一致性", check_font_consistency),
    ]

    ext = os.path.splitext(path)[1].lower()
    if ext == '.docx':
        checks += [
            ("TOC 域", check_toc_field),
            ("表格", check_tables),
        ]

    all_ok = True
    for name, fn in checks:
        ok, msg = fn(path)
        status = "[OK]" if ok else "[NG]"
        print(f"  [{status}] {name}: {msg}")
        if not ok:
            all_ok = False

    print(f"  结果: {'全部通过' if all_ok else '存在问题'}")
    return all_ok


def find_output_files():
    """查找文档输出目录下所有 Office 文件."""
    script_dir = os.path.dirname(os.path.abspath(__file__))
    project_root = os.path.dirname(os.path.dirname(script_dir))
    output_dir = os.path.join(project_root, "docs", "01-product",
                              "competitor-intelligence")
    if not os.path.isdir(output_dir):
        print(f"[!] 输出目录不存在: {output_dir}")
        return []
    files = []
    for f in os.listdir(output_dir):
        if f.lower().endswith(('.docx', '.pptx', '.xlsx')):
            files.append(os.path.join(output_dir, f))
    return sorted(files)


if __name__ == '__main__':
    if len(sys.argv) > 1:
        target = sys.argv[1]
        if os.path.exists(target):
            validate(target)
        else:
            print(f"[!] 文件不存在: {target}")
            sys.exit(1)
    else:
        # 自动检查输出目录
        files = find_output_files()
        if not files:
            print("[!] 输出目录下未找到 Office 文件")
            sys.exit(1)
        results = [validate(f) for f in files]
        print(f"\n{'='*60}")
        if all(results):
            print("  全部文件校验通过 [OK]")
        else:
            print("  部分文件校验不通过 [NG]")
            sys.exit(1)

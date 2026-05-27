#!/usr/bin/env python3
"""
Convert formal-report.md to Word (.docx) with professional formatting.
Part of Huayan doc-gen toolchain.
"""

import re
import os
from docx import Document
from docx.shared import Pt, Inches, Cm, RGBColor
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.enum.table import WD_TABLE_ALIGNMENT
from docx.oxml.ns import qn, nsdecls
from docx.oxml import parse_xml
from docx.enum.section import WD_ORIENT


def set_cell_shading(cell, color):
    """Set cell background color."""
    shading_elm = parse_xml(f'<w:shd {nsdecls("w")} w:fill="{color}"/>')
    cell._tc.get_or_add_tcPr().append(shading_elm)


def set_font(run, name_cn="宋体", name_en="Calibri", size=10.5, bold=False, color=None):
    """Set font properties on a run."""
    run.font.name = name_en
    run.font.size = Pt(size)
    run.font.bold = bold
    r = run._element
    rPr = r.get_or_add_rPr()
    rFonts = rPr.find(qn('w:rFonts'))
    if rFonts is None:
        rFonts = parse_xml(f'<w:rFonts {nsdecls("w")} w:eastAsia="{name_cn}"/>')
        rPr.insert(0, rFonts)
    else:
        rFonts.set(qn('w:eastAsia'), name_cn)
    if color:
        run.font.color.rgb = color


def set_paragraph_spacing(para, before=0, after=0, line_spacing=1.15):
    """Set paragraph spacing."""
    pf = para.paragraph_format
    pf.space_before = Pt(before)
    pf.space_after = Pt(after)
    pf.line_spacing = line_spacing


def add_formatted_paragraph(doc, text, style=None, bold=False, font_size=10.5,
                            alignment=None, color=None, before=0, after=0,
                            font_cn="宋体", line_spacing=1.15):
    """Add a paragraph with formatting."""
    para = doc.add_paragraph()
    if style:
        para.style = style
    if alignment:
        para.alignment = alignment
    set_paragraph_spacing(para, before, after, line_spacing)
    if not text:
        return para
    run = para.add_run(text)
    set_font(run, font_cn, "Calibri", font_size, bold, color)
    return para


def add_mixed_paragraph(doc, parts, style=None, alignment=None, before=0, after=0):
    """Add a paragraph with mixed formatting.
    parts: list of (text, bold, italic, color, size)
    """
    para = doc.add_paragraph()
    if style:
        para.style = style
    if alignment:
        para.alignment = alignment
    set_paragraph_spacing(para, before, after)
    for part in parts:
        text = part[0]
        bold = part[1] if len(part) > 1 else False
        italic = part[2] if len(part) > 2 else False
        color = part[3] if len(part) > 3 else None
        size = part[4] if len(part) > 4 else 10.5
        if text:
            run = para.add_run(text)
            set_font(run, "宋体", "Calibri", size, bold, color)
            if italic:
                run.font.italic = True
    return para


def parse_inline(text):
    """Parse inline formatting: **bold**, *italic*, `code`."""
    # We return a list of (text, bold, italic, is_code)
    pattern = r'(\*\*(.+?)\*\*|\*(.+?)\*|`(.+?)`)'
    parts = []
    last_idx = 0
    for m in re.finditer(pattern, text):
        start, end = m.start(), m.end()
        if start > last_idx:
            parts.append((text[last_idx:start], False, False, False))
        if m.group(1) and m.group(1).startswith('**'):
            parts.append((m.group(2), True, False, False))
        elif m.group(1) and m.group(1).startswith('*'):
            parts.append((m.group(3), False, True, False))
        elif m.group(4):
            parts.append((m.group(4), False, False, True))
        last_idx = end
    if last_idx < len(text):
        parts.append((text[last_idx:], False, False, False))
    return parts


def make_inline_paragraph(doc, text, style=None, alignment=None, before=0, after=0,
                          font_size=10.5, color=None, font_cn="宋体"):
    """Add a paragraph with inline formatting support."""
    para = doc.add_paragraph()
    if style:
        para.style = style
    if alignment:
        para.alignment = alignment
    set_paragraph_spacing(para, before, after)

    parts = parse_inline(text)
    for ptext, bold, italic, is_code in parts:
        if not ptext:
            continue
        run = para.add_run(ptext)
        if is_code:
            set_font(run, "Consolas", "Consolas", font_size - 1, False, RGBColor(0x1A, 0x1A, 0x2E))
        else:
            set_font(run, font_cn, "Calibri", font_size, bold, color)
        if italic:
            run.font.italic = True
    return para


def markdown_table_to_word(doc, md_table, table_index):
    """Convert a Markdown table to a Word table."""
    lines = md_table.strip().split('\n')
    # Find the real table lines (skip separator)
    rows_data = []
    for line in lines:
        stripped = line.strip()
        if not stripped or re.match(r'^[\s\|:\-]+$', stripped):
            continue
        cells = [c.strip() for c in stripped.split('|')]
        # Remove empty first/last if pipe-based
        if cells and cells[0] == '':
            cells = cells[1:]
        if cells and cells[-1] == '':
            cells = cells[:-1]
        if cells:
            rows_data.append(cells)

    if not rows_data:
        return

    num_cols = max(len(r) for r in rows_data)
    num_rows = len(rows_data)
    table = doc.add_table(rows=num_rows, cols=num_cols)
    table.alignment = WD_TABLE_ALIGNMENT.CENTER
    table.style = 'Table Grid'

    # Set table to auto-fit
    for i, row_data in enumerate(rows_data):
        row = table.rows[i]
        for j, cell_text in enumerate(row_data):
            if j >= num_cols:
                break
            cell = row.cells[j]
            cell.text = ''
            para = cell.paragraphs[0]
            set_paragraph_spacing(para, before=1, after=1, line_spacing=1.1)
            run = para.add_run(cell_text)
            size = 9 if i == 0 else 8.5
            bold = i == 0
            set_font(run, "宋体", "Calibri", size, bold)
            if i == 0:
                set_cell_shading(cell, "2F5496")
                run.font.color.rgb = RGBColor(0xFF, 0xFF, 0xFF)
                para.alignment = WD_ALIGN_PARAGRAPH.CENTER

    doc.add_paragraph()  # spacing after table


def read_markdown(filepath):
    """Read markdown file, return lines."""
    with open(filepath, 'r', encoding='utf-8') as f:
        return f.read()


def process_markdown(md_text, doc):
    """Process markdown content and populate doc."""
    lines = md_text.split('\n')
    i = 0
    n = len(lines)
    in_table = False
    table_buffer = []
    in_code = False
    in_list = False

    # Styles
    heading_styles = {}

    while i < n:
        line = lines[i]

        # Handle code blocks
        if line.strip().startswith('```'):
            if not in_code:
                in_code = True
                code_lines = []
            else:
                in_code = False
                # Write code block
                code_text = '\n'.join(code_lines)
                para = doc.add_paragraph()
                set_paragraph_spacing(para, before=3, after=3, line_spacing=1.0)
                run = para.add_run(code_text)
                set_font(run, "Consolas", "Consolas", 8, False, RGBColor(0x1A, 0x1A, 0x2E))
            i += 1
            continue

        if in_code:
            code_lines.append(line.rstrip())
            i += 1
            continue

        stripped = line.strip()

        # Handle tables
        if '|' in stripped and '---' not in stripped and not stripped.startswith('>'):
            in_table = True
            table_buffer.append(line)
            i += 1
            continue
        elif in_table:
            # End of table
            if table_buffer:
                md_table = '\n'.join(table_buffer)
                markdown_table_to_word(doc, md_table, 0)
                table_buffer = []
            in_table = False

        # Empty line
        if not stripped:
            if in_list:
                in_list = False
            i += 1
            continue

        # Heading
        h_match = re.match(r'^(#{1,3})\s+(.+)$', stripped)
        if h_match:
            level = len(h_match.group(1))
            text = h_match.group(2)
            # Clean up formatting in heading
            text = re.sub(r'[\*\`]', '', text)

            if level == 1:
                p = add_formatted_paragraph(
                    doc, text, font_size=22, bold=True,
                    color=RGBColor(0x1F, 0x38, 0x64),
                    before=18, after=8, font_cn="黑体",
                    alignment=WD_ALIGN_PARAGRAPH.LEFT
                )
                # Add bottom border to heading
                pPr = p._element.get_or_add_pPr()
                pBdr = parse_xml(
                    f'<w:pBdr {nsdecls("w")}>'
                    f'  <w:bottom w:val="single" w:sz="8" w:space="4" w:color="2F5496"/>'
                    f'</w:pBdr>'
                )
                pPr.append(pBdr)
            elif level == 2:
                add_formatted_paragraph(
                    doc, text, font_size=16, bold=True,
                    color=RGBColor(0x2F, 0x54, 0x96),
                    before=14, after=6, font_cn="黑体"
                )
            elif level == 3:
                add_formatted_paragraph(
                    doc, text, font_size=13, bold=True,
                    color=RGBColor(0x37, 0x61, 0xB0),
                    before=10, after=4, font_cn="黑体"
                )
            in_list = False
            i += 1
            continue

        # Horizontal rule (treated as section break)
        if re.match(r'^---+\s*$', stripped):
            add_formatted_paragraph(doc, '', before=6, after=6)
            i += 1
            continue

        # Unordered list
        ul_match = re.match(r'^[\s]*[-*+]\s+(.+)$', stripped)
        if ul_match:
            in_list = True
            text = ul_match.group(1)
            indent = len(line) - len(line.lstrip())
            # Parse **text** in list items
            make_inline_paragraph(
                doc, f"•  {text}",
                before=1, after=1,
                font_size=10.5
            )
            i += 1
            continue

        # Ordered list
        ol_match = re.match(r'^[\s]*(\d+)\.\s+(.+)$', stripped)
        if ol_match:
            in_list = True
            num = ol_match.group(1)
            text = ol_match.group(2)
            make_inline_paragraph(
                doc, f"  {num}. {text}",
                before=1, after=1,
                font_size=10.5
            )
            i += 1
            continue

        # Blockquote
        if stripped.startswith('>'):
            text = re.sub(r'^>\s*', '', stripped)
            para = doc.add_paragraph()
            set_paragraph_spacing(para, before=3, after=3)
            run = para.add_run(text)
            set_font(run, "楷体", "Calibri", 10, False, RGBColor(0x59, 0x56, 0x59))
            run.font.italic = True
            # Left border
            pPr = para._element.get_or_add_pPr()
            pBdr = parse_xml(
                f'<w:pBdr {nsdecls("w")}>'
                f'  <w:left w:val="single" w:sz="12" w:space="6" w:color="7F8C8D"/>'
                f'</w:pBdr>'
            )
            pPr.append(pBdr)
            i += 1
            continue

        # Normal paragraph
        make_inline_paragraph(doc, stripped, before=0, after=2, font_size=10.5)
        in_list = False
        i += 1

    # Flush table buffer if needed
    if table_buffer:
        md_table = '\n'.join(table_buffer)
        markdown_table_to_word(doc, md_table, 0)


def set_page_margins(doc, top=2.54, bottom=2.54, left=3.18, right=3.18):
    """Set page margins in cm."""
    for section in doc.sections:
        section.top_margin = Cm(top)
        section.bottom_margin = Cm(bottom)
        section.left_margin = Cm(left)
        section.right_margin = Cm(right)


def add_title_page(doc):
    """Add a professional title page."""
    # Empty space
    for _ in range(6):
        add_formatted_paragraph(doc, '', before=0, after=0)

    # Title
    add_formatted_paragraph(doc, "Huayan 场景竞品分析报告",
                            font_size=28, bold=True,
                            color=RGBColor(0x1F, 0x38, 0x64),
                            alignment=WD_ALIGN_PARAGRAPH.CENTER,
                            before=20, after=12,
                            font_cn="黑体")

    # Subtitle
    add_formatted_paragraph(doc, "工业场景拆解及竞品情报 | 内部资料",
                            font_size=16,
                            color=RGBColor(0x2F, 0x54, 0x96),
                            alignment=WD_ALIGN_PARAGRAPH.CENTER,
                            before=0, after=6,
                            font_cn="黑体")

    # Decorative line
    para = doc.add_paragraph()
    para.alignment = WD_ALIGN_PARAGRAPH.CENTER
    run = para.add_run("━" * 40)
    set_font(run, "宋体", "Calibri", 10, False, RGBColor(0x2F, 0x54, 0x96))

    # Empty space
    for _ in range(4):
        add_formatted_paragraph(doc, '', before=0, after=0)

    # Metadata table
    meta_items = [
        ("文档版本", "V1.0"),
        ("编制日期", "2026年5月"),
        ("文档密级", "内部资料"),
        ("覆盖范围", "行业层(P0-P2) + 能力层"),
        ("文档页数", "—"),
    ]
    meta_table = doc.add_table(rows=len(meta_items), cols=2)
    meta_table.alignment = WD_TABLE_ALIGNMENT.CENTER
    for idx, (key, val) in enumerate(meta_items):
        row = meta_table.rows[idx]
        # Key cell
        cell0 = row.cells[0]
        cell0.text = ''
        p0 = cell0.paragraphs[0]
        p0.alignment = WD_ALIGN_PARAGRAPH.RIGHT
        r0 = p0.add_run(key + "：")
        set_font(r0, "宋体", "Calibri", 11, True, RGBColor(0x2F, 0x54, 0x96))
        set_cell_shading(cell0, "F0F4F8")
        # Value cell
        cell1 = row.cells[1]
        cell1.text = ''
        p1 = cell1.paragraphs[0]
        r1 = p1.add_run(val)
        set_font(r1, "宋体", "Calibri", 11, False)

    # Page break
    doc.add_page_break()


def main():
    # Paths - script is at huayan/tools/doc-gen/md2docx.py
    script_dir = os.path.dirname(os.path.abspath(__file__))      # .../tools/doc-gen/
    project_root = os.path.dirname(os.path.dirname(script_dir))  # huayan/
    md_path = os.path.join(project_root, "docs", "01-product",
                           "competitor-intelligence", "formal-report.md")
    output_dir = os.path.join(project_root, "docs", "01-product",
                              "competitor-intelligence")
    output_path = os.path.join(output_dir, "Huayan场景竞品分析报告_V1.0.docx")

    # Verify input exists
    if not os.path.exists(md_path):
        print(f"ERROR: Markdown file not found: {md_path}")
        return

    # Create document
    doc = Document()

    # Page setup
    set_page_margins(doc, top=2.54, bottom=2.54, left=3.18, right=3.18)

    # Set default font
    style = doc.styles['Normal']
    font = style.font
    font.name = 'Calibri'
    font.size = Pt(10.5)
    style.element.rPr.rFonts.set(qn('w:eastAsia'), '宋体')

    # Title page
    add_title_page(doc)

    # Table of contents placeholder
    add_formatted_paragraph(doc, "目 录", font_size=18, bold=True,
                            color=RGBColor(0x1F, 0x38, 0x64),
                            alignment=WD_ALIGN_PARAGRAPH.CENTER,
                            before=0, after=12, font_cn="黑体")
    add_formatted_paragraph(doc, '（请在 Word 中按 Ctrl+A → F9 → 右键选择"更新域"以生成目录）',
                            font_size=9,
                            color=RGBColor(0x7F, 0x8C, 0x8D),
                            alignment=WD_ALIGN_PARAGRAPH.CENTER,
                            before=0, after=6)
    doc.add_page_break()

    # Read and process markdown
    md_content = read_markdown(md_path)
    process_markdown(md_content, doc)

    # Save
    doc.save(output_path)
    print(f"[OK] Word document generated: {output_path}")
    print(f"   File size: {os.path.getsize(output_path) / 1024:.1f} KB")


if __name__ == '__main__':
    main()

#!/usr/bin/env python3
"""
Huayan 场景竞品分析报告 · Word 编排器
━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
不是 Markdown 转换器。本脚本先从 MD 文件读取内容，
再以专业 Word 编排的手法逐节构建 docx 文档。

工作流程:
  1. read_md()     — 将 MD 解析为结构化内容树 (Section → Block)
  2. compose()     — 将内容树编排为专业 Word 文档
  3. output → docs/01-product/competitor-intelligence/

技术要求:
  python-docx / pandas / lxml
━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
"""

import re, os, json
from dataclasses import dataclass, field
from typing import List, Optional

from docx import Document
from docx.shared import Pt, Cm, RGBColor, Emu
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.enum.table import WD_TABLE_ALIGNMENT
from docx.oxml.ns import qn, nsdecls
from docx.oxml import parse_xml, OxmlElement


# ═══════════════════════════════════════════════
# 第一阶段：MD 结构化解析
# ═══════════════════════════════════════════════

@dataclass
class Block:
    """内容块 — Word 文档的最小编排单元."""
    type: str         # h1|h2|h3|p|table|ul|ol|code|quote|hr
    text: str = ""
    rows: List[List[str]] = field(default_factory=list)  # for table
    items: List[str] = field(default_factory=list)       # for list ul/ol
    inline: List[tuple] = field(default_factory=list)    # [(text,bold,italic,code),...]


@dataclass
class Section:
    """文档章节."""
    level: int
    title: str
    blocks: List[Block] = field(default_factory=list)
    subsections: List['Section'] = field(default_factory=list)


def strip_heading_number(text, level):
    """去除标题中的硬编码编号，让 Word 自动编号接管.
    
    "第一部分 前言与框架" → "前言与框架"
    "1.1 报告目的"       → "报告目的"
    "2.0.1 行业规模"     → "行业规模"
    """
    if level == 1:
        # H1: "第X部分" (X=Chinese numeral) or "# Huayan ..." document title
        m = re.match(r'^第[一二三四五六七八九十百零]+部分\s+', text)
        if m:
            return text[m.end():]
    # Any level: "X.X.X" or "X.X" prefix
    m = re.match(r'^(\d+\.)+\d+\s+', text)
    if m:
        return text[m.end():]
    return text


def parse_inline(text):
    """将内联标记解析为 [(text, bold, italic, code, url), ...] 结构.
    返回: (text, bold, italic, is_code, url) 元组列表.
    """
    parts = []
    pos = 0
    # 优先匹配 Markdown 链接 [text](url)，再匹配其他内联标记
    for m in re.finditer(r'\[([^\]]+)\]\(([^)]+)\)'
                         r'|(\*\*(.+?)\*\*)'
                         r'|\*(.+?)\*'
                         r'|`(.+?)`', text):
        if m.start() > pos:
            parts.append((text[pos:m.start()], False, False, False, None))
        if m.group(1) and m.group(2):   # [text](url)
            parts.append((m.group(1), False, False, False, m.group(2)))
        elif m.group(4):                # **bold**
            parts.append((m.group(4), True, False, False, None))
        elif m.group(5):                # *italic*
            parts.append((m.group(5), False, True, False, None))
        elif m.group(6):                # `code`
            parts.append((m.group(6), False, False, True, None))
        pos = m.end()
    if pos < len(text):
        parts.append((text[pos:], False, False, False, None))
    return parts if parts else [(text, False, False, False, None)]


def parse_table_rows(raw_lines):
    """解析 MD 表格行."""
    rows = []
    for ln in raw_lines:
        s = ln.strip()
        if not s or re.match(r'^[\s\|:\-]+$', s):
            continue
        cells = [c.strip() for c in s.split('|')]
        if cells and cells[0] == '':
            cells = cells[1:]
        if cells and cells[-1] == '':
            cells = cells[:-1]
        if cells:
            rows.append(cells)
    return rows


def chunk_parse(md_text):
    """将 MD 全文解析为章节树 (List[Section])."""
    lines = md_text.split('\n')
    N = len(lines)
    i = 0

    # 根级悬空章节
    root = Section(level=0, title="")
    stack = [root]  # 章节栈: [root, ...current_section]
    current = root

    in_code = False
    code_lines = []
    in_table = False
    table_lines = []
    list_items = []
    in_list_type = None  # 'ul' or 'ol'

    def flush_block():
        """将缓冲区中的内容刷入当前章节的 blocks."""
        nonlocal in_code, code_lines, in_table, table_lines, list_items, in_list_type
        if in_code and code_lines:
            current.blocks.append(Block(type='code', text='\n'.join(code_lines)))
            code_lines = []
            in_code = False
        if in_table and table_lines:
            rows = parse_table_rows(table_lines)
            if len(rows) >= 2:
                current.blocks.append(Block(type='table', rows=rows))
            table_lines = []
            in_table = False
        if list_items:
            if in_list_type == 'ul':
                current.blocks.append(Block(type='ul', items=list_items))
            elif in_list_type == 'ol':
                # ol items 保留序号前缀
                current.blocks.append(Block(type='ol', items=list_items))
            list_items = []
            in_list_type = None

    while i < N:
        raw = lines[i]
        s = raw.strip()

        # ── 代码块 ──
        if s.startswith('```'):
            if in_code:
                # 关闭代码块 → 先输出积累的代码内容
                if code_lines:
                    current.blocks.append(Block(type='code',
                        text='\n'.join(code_lines)))
                in_code = False
                code_lines = []
            else:
                # 打开新代码块 → 先刷出此前积压的非代码内容
                flush_block()
                in_code = True
                code_lines = []
            i += 1
            continue
        if in_code:
            code_lines.append(raw)
            i += 1
            continue
        if in_code:
            code_lines.append(raw)
            i += 1
            continue

        # ── 表格 ──
        if '|' in s:
            if in_table:
                # 已在表格中
                if '---' not in s:
                    table_lines.append(raw)  # 数据行 → 追加
                    i += 1
                    continue
                else:
                    i += 1  # 分隔行 → 跳过
                    continue
            else:
                # 不在表格中 → 可能是表头
                if '---' not in s:
                    flush_block()
                    in_table = True
                    table_lines = [raw]
                    i += 1
                    continue
        if in_table:
            flush_block()  # 非表格行 → 结束表格

        # ── 空行 ──
        if not s:
            flush_block()
            i += 1
            continue

        # ── 标题 (h1-h4) ──
        hm = re.match(r'^(#{1,4})\s+(.+)$', s)
        if hm:
            flush_block()
            level = len(hm.group(1))
            text = re.sub(r'[\*\`]', '', hm.group(2))
            # 构建章节树
            sec = Section(level=level, title=text)
            # 所有层级通用逻辑：弹出 >= 当前层级的栈顶，追加到新父级
            while stack and stack[-1].level >= level:
                stack.pop()
            if not stack:
                stack.append(root)
            stack[-1].subsections.append(sec)
            stack.append(sec)
            current = sec
            i += 1
            continue

        # ── 列表 ──
        um = re.match(r'^[\s]*[-*+]\s+(.+)$', s)
        if um:
            if in_list_type != 'ul':
                flush_block()
                in_list_type = 'ul'
            list_items.append(um.group(1))
            i += 1
            continue
        om = re.match(r'^[\s]*(\d+)\.\s+(.+)$', s)
        if om:
            if in_list_type != 'ol':
                flush_block()
                in_list_type = 'ol'
            list_items.append(f"{om.group(1)}. {om.group(2)}")
            i += 1
            continue
        if list_items:
            flush_block()

        # ── 图片 ──
        img_m = re.match(r'^!\[([^\]]*)\]\(([^)]+)\)\s*$', s)
        if img_m:
            flush_block()
            current.blocks.append(Block(type='img', text=img_m.group(1),
                                        items=[img_m.group(2)]))
            i += 1
            continue

        # ── 引用块 ──
            flush_block()
            text = re.sub(r'^>\s*', '', s)
            current.blocks.append(Block(type='quote', inline=parse_inline(text)))
            i += 1
            continue

        # ── 分割线 ──
        if re.match(r'^-{3,}$', s):
            flush_block()
            current.blocks.append(Block(type='hr'))
            i += 1
            continue

        # ── 普通段落 ──
        flush_block()
        current.blocks.append(Block(type='p', inline=parse_inline(s)))
        i += 1

    flush_block()
    return root.subsections


# ═══════════════════════════════════════════════
# 第二阶段：Word 编排
# ═══════════════════════════════════════════════

# ── 工具函 ──

def _to_color(val):
    if val is None:
        return None
    if isinstance(val, RGBColor):
        return val
    s = str(val).lstrip('#')
    try:
        return RGBColor(int(s[0:2], 16), int(s[2:4], 16), int(s[4:6], 16))
    except (ValueError, IndexError):
        return None


def _set_run_font(run, font_cn="宋体", font_en="Times New Roman",
                  size=10.5, bold=False, italic=False, color=None):
    r = run._element
    rPr = r.get_or_add_rPr()
    rFonts = rPr.find(qn('w:rFonts'))
    if rFonts is None:
        rFonts = OxmlElement('w:rFonts')
        rPr.insert(0, rFonts)
    rFonts.set(qn('w:ascii'), font_en)
    rFonts.set(qn('w:hAnsi'), font_en)
    rFonts.set(qn('w:eastAsia'), font_cn)
    rFonts.set(qn('w:cs'), font_en)
    run.font.name = font_en
    run.font.size = Pt(size)
    run.bold = bold
    run.italic = italic
    c = _to_color(color)
    if c is not None:
        run.font.color.rgb = c


def _set_para(para, before=0, after=0, line_spacing=1.5):
    pf = para.paragraph_format
    pf.space_before = Pt(before)
    pf.space_after = Pt(after)
    pf.line_spacing = line_spacing


def _add_border_bottom(para, color="2F5496"):
    pPr = para._element.get_or_add_pPr()
    pBdr = parse_xml(
        f'<w:pBdr {nsdecls("w")}>'
        f'  <w:bottom w:val="single" w:sz="8" w:space="4" w:color="{color}"/>'
        f'</w:pBdr>'
    )
    pPr.append(pBdr)


def _add_field(para, field_name):
    for val in ['begin', 'separate', 'end']:
        run = para.add_run()
        fc = OxmlElement('w:fldChar')
        fc.set(qn('w:fldCharType'), val)
        run._element.append(fc)
        if val == 'separate':
            run2 = para.add_run()
            instr = OxmlElement('w:instrText')
            instr.set(qn('xml:space'), 'preserve')
            instr.text = f' {field_name} '
            run2._element.append(instr)
            _set_run_font(run2, "宋体", "Times New Roman", 9, color="595959")


def _set_cell_margins(cell, top=50, bottom=50, left=80, right=80):
    tc = cell._tc
    tcPr = tc.get_or_add_tcPr()
    tcMar = OxmlElement('w:tcMar')
    for edge, val in [('top', top), ('bottom', bottom), ('left', left), ('right', right)]:
        el = OxmlElement(f'w:{edge}')
        el.set(qn('w:w'), str(val))
        el.set(qn('w:type'), 'dxa')
        tcMar.append(el)
    tcPr.append(tcMar)


# ── 编排函数 ──

def compose_inline_para(doc, parts, before=0, after=0,
                        first_indent=24, alignment=None):
    """编排一个段落（正文样式由 Normal Style 定义，Run 仅设置变体）."""
    p = doc.add_paragraph()
    p.style = doc.styles['Normal']
    if alignment:
        p.alignment = alignment
    if first_indent is not None:
        p.paragraph_format.first_line_indent = Pt(first_indent)
    for item in parts:
        text, bold, italic, is_code = item[0], item[1], item[2], item[3]
        url = item[4] if len(item) > 4 else None
        if not text:
            continue
        if url:
            r = p.add_run(text)
            r.font.color.rgb = RGBColor(0x05, 0x63, 0xC1)
            r.underline = True
        elif is_code:
            r = p.add_run(text)
            _set_run_font(r, "Consolas", "Consolas", 10, color="1A1A2E")
            r.font.italic = True
        else:
            r = p.add_run(text)
            if bold:
                r.bold = True
            if italic:
                r.italic = True
    return p


def compose_heading(doc, text, level):
    """编排标题（样式在 init_styles 中已定义，此处仅应用 Style + 设置文本）."""
    p = doc.add_paragraph()
    p.style = doc.styles[f'Heading {level}']
    # 去除硬编码编号，由 Word 自动编号接管
    clean = strip_heading_number(text, level)
    p.add_run(clean)
    if level == 1:
        _add_border_bottom(p, "2F5496")


def compose_table(doc, rows):
    """编排表格."""
    cols = max(len(r) for r in rows)
    tbl = doc.add_table(rows=len(rows), cols=cols)
    tbl.alignment = WD_TABLE_ALIGNMENT.CENTER
    tbl.style = 'Table Grid'

    # 设置列宽（比例分配）
    if cols <= 2:
        widths_pct = [30, 70] if cols == 2 else [100]
    elif cols == 3:
        widths_pct = [25, 40, 35]
    elif cols == 4:
        widths_pct = [20, 30, 30, 20]
    else:
        # 5+ 列：首列较宽(18%)，其余均分
        rem = 100 - 18
        each = rem // (cols - 1)
        widths_pct = [18] + [each] * (cols - 1)
        # 修正舍入误差
        diff = 100 - sum(widths_pct)
        if diff != 0:
            widths_pct[-1] += diff

    page_width = 14.66  # A4 可用宽度 (cm)
    col_widths_cm = [page_width * p / 100 for p in widths_pct]

    for ri, row_data in enumerate(rows):
        for cj in range(min(cols, len(row_data))):
            cell = tbl.rows[ri].cells[cj]
            cell.text = ''
            _set_cell_margins(cell, top=30, bottom=30, left=60, right=60)
            texts = parse_inline(row_data[cj])
            p = cell.paragraphs[0]
            p.style = doc.styles['Normal']
            p.paragraph_format.first_line_indent = Pt(0)
            p.paragraph_format.space_before = Pt(0)
            p.paragraph_format.space_after = Pt(0)
            for part in texts:
                t, b, it, cc = part[0], part[1], part[2], part[3]
                url = part[4] if len(part) > 4 else None
                r = p.add_run(t)
                sz = 9 if ri == 0 else 8.5
                if ri == 0:
                    # 表头
                    _set_run_font(r, "黑体", "Arial", sz, bold=True, color="FFFFFF")
                elif url:
                    _set_run_font(r, "宋体", "Times New Roman", sz, color="0563C1")
                    r.underline = True
                elif cc:
                    _set_run_font(r, "Consolas", "Consolas", sz - 0.5, color="1A1A2E")
                else:
                    _set_run_font(r, "宋体", "Times New Roman", sz,
                                  bold=b, italic=it)
            # 表头行着色
            if ri == 0:
                shd = OxmlElement('w:shd')
                shd.set(qn('w:val'), 'clear')
                shd.set(qn('w:color'), 'auto')
                shd.set(qn('w:fill'), '2F5496')
                cell._tc.get_or_add_tcPr().append(shd)
                p.alignment = WD_ALIGN_PARAGRAPH.CENTER
            elif ri % 2 == 0:
                shd = OxmlElement('w:shd')
                shd.set(qn('w:val'), 'clear')
                shd.set(qn('w:color'), 'auto')
                shd.set(qn('w:fill'), 'F5F7FA')
                cell._tc.get_or_add_tcPr().append(shd)

        # 跨页表头标记
        if ri == 0:
            trPr = tbl.rows[ri]._tr.find(qn('w:trPr'))
            if trPr is None:
                trPr = OxmlElement('w:trPr')
                tbl.rows[ri]._tr.insert(0, trPr)
            tblHeader = OxmlElement('w:tblHeader')
            tblHeader.set(qn('w:val'), 'true')
            existing = trPr.findall(qn('w:tblHeader'))
            for e in existing:
                trPr.remove(e)
            trPr.append(tblHeader)

    # 设置列宽（应用到所有行）
    for ri in range(len(rows)):
        for cj in range(min(cols, len(col_widths_cm))):
            tbl.rows[ri].cells[cj].width = Cm(col_widths_cm[cj])

    doc.add_paragraph().paragraph_format.space_after = Pt(4)


def compose_block(doc, block):
    """编排一个内容块."""
    if block.type == 'h1':
        compose_heading(doc, block.text, 1)
    elif block.type == 'h2':
        compose_heading(doc, block.text, 2)
    elif block.type == 'h3':
        compose_heading(doc, block.text, 3)
    elif block.type == 'h4':
        compose_heading(doc, block.text, 4)
    elif block.type == 'p':
        compose_inline_para(doc, block.inline)
    elif block.type == 'table':
        if block.rows:
            compose_table(doc, block.rows)
    elif block.type == 'ul':
        for item_text in block.items:
            parts = parse_inline(item_text)
            p = doc.add_paragraph()
            p.style = doc.styles['List Bullet']
            p.paragraph_format.left_indent = Cm(1.0)
            for part in parts:
                t, b, it, cc = part[0], part[1], part[2], part[3]
                url = part[4] if len(part) > 4 else None
                r = p.add_run(t)
                if url:
                    r.font.color.rgb = RGBColor(0x05, 0x63, 0xC1)
                    r.underline = True
                elif cc:
                    _set_run_font(r, "Consolas", "Consolas", 9.5, color="1A1A2E")
                else:
                    if b:
                        r.bold = True
                    if it:
                        r.italic = True
    elif block.type == 'ol':
        for item_text in block.items:
            parts = parse_inline(item_text)
            p = doc.add_paragraph()
            p.style = doc.styles['List Number']
            p.paragraph_format.left_indent = Cm(1.0)
            for part in parts:
                t, b, it, cc = part[0], part[1], part[2], part[3]
                url = part[4] if len(part) > 4 else None
                r = p.add_run(t)
                if url:
                    r.font.color.rgb = RGBColor(0x05, 0x63, 0xC1)
                    r.underline = True
                elif cc:
                    _set_run_font(r, "Consolas", "Consolas", 9.5, color="1A1A2E")
                else:
                    if b:
                        r.bold = True
                    if it:
                        r.italic = True
    elif block.type == 'quote':
        p = doc.add_paragraph()
        _set_para(p, before=4, after=4, line_spacing=1.3)
        for part in block.inline:
            t, b, it, cc = part[0], part[1], part[2], part[3]
            url = part[4] if len(part) > 4 else None
            r = p.add_run(t)
            if url:
                _set_run_font(r, "楷体", "Times New Roman", 10.5, italic=True,
                              color="0563C1")
                r.underline = True
            else:
                _set_run_font(r, "楷体", "Times New Roman", 10.5, italic=True,
                              color="595959")
        # left border
        pPr = p._element.get_or_add_pPr()
        pBdr = parse_xml(
            f'<w:pBdr {nsdecls("w")}>'
            f'  <w:left w:val="single" w:sz="12" w:space="6" w:color="7F8C8D"/>'
            f'</w:pBdr>'
        )
        pPr.append(pBdr)
    elif block.type == 'code':
        # 代码块改为正式引用块样式（灰底楷体，去除控制台感觉）
        p = doc.add_paragraph()
        _set_para(p, before=6, after=6, line_spacing=1.15)
        p.paragraph_format.left_indent = Cm(0.5)
        p.paragraph_format.first_line_indent = Pt(0)
        r = p.add_run(block.text)
        _set_run_font(r, "Consolas", "Consolas", 8.5, color="3D3D3D")
        pPr = p._element.get_or_add_pPr()
        shd = OxmlElement('w:shd')
        shd.set(qn('w:val'), 'clear')
        shd.set(qn('w:color'), 'auto')
        shd.set(qn('w:fill'), 'F5F5F0')
        pPr.append(shd)
        pBdr = parse_xml(
            f'<w:pBdr {nsdecls("w")}>'
            f'  <w:left w:val="single" w:sz="8" w:space="4" w:color="BFBFBF"/>'
            f'</w:pBdr>'
        )
        pPr.append(pBdr)

    elif block.type == 'img':
        # 嵌入图片（自适应页面宽度）
        img_path = block.items[0] if block.items else None
        if img_path:
            # 解析相对路径：相对于 MD 源文件目录
            script_dir = os.path.dirname(os.path.abspath(__file__))
            md_base = os.path.normpath(os.path.join(script_dir, '..', '..',
                                        'docs', '01-product', 'competitor-intelligence'))
            if not os.path.isabs(img_path):
                img_path = os.path.normpath(os.path.join(md_base, img_path))
            if os.path.isfile(img_path):
                try:
                    img = doc.add_picture(img_path)
                    # 缩放至页面可用宽度 ~14cm
                    page_w = 14.0 * 914400 / 2.54  # EMU
                    if img.width > page_w:
                        ratio = page_w / img.width
                        img.width = int(page_w)
                        img.height = int(img.height * ratio)
                    # 图片居中对齐
                    last_p = doc.paragraphs[-1]
                    last_p.alignment = WD_ALIGN_PARAGRAPH.CENTER
                except Exception as e:
                    print(f"    [!] 图片嵌入失败: {img_path} -> {e}")
        # add caption below image (alt text)
        if block.text:
            cap = doc.add_paragraph()
            cap.style = doc.styles['Normal']
            cap.alignment = WD_ALIGN_PARAGRAPH.CENTER
            cap.paragraph_format.space_before = Pt(2)
            cap.paragraph_format.space_after = Pt(8)
            run = cap.add_run(f"图: {block.text}")
            _set_run_font(run, "宋体", "Times New Roman", 9, color="808080")


def compose_section(doc, section):
    """编排一个章节及其所有子章节."""
    # 该章节的标题由父级负责输出（顶层 chapters 除外）
    for block in section.blocks:
        compose_block(doc, block)
    for sub in section.subsections:
        compose_heading(doc, sub.title, sub.level)
        compose_section(doc, sub)


# ═══════════════════════════════════════════════
# 文档结构构筑
# ═══════════════════════════════════════════════

def build_cover(doc):
    """封面页."""
    sec = doc.sections[0]
    sec.top_margin = Cm(3.0)
    sec.bottom_margin = Cm(2.54)
    sec.different_first_page_header_footer = True

    hdr = sec.header
    hdr.is_linked_to_previous = False
    for p in hdr.paragraphs:
        p.clear()
    ftr = sec.footer
    ftr.is_linked_to_previous = False
    for p in ftr.paragraphs:
        p.clear()

    # 空行
    for _ in range(5):
        p = doc.add_paragraph()
        p.style = doc.styles['Normal']
        p.paragraph_format.first_line_indent = Pt(0)
        _set_para(p, before=0, after=0, line_spacing=1.0)

    # 主标题
    p = doc.add_paragraph()
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    _set_para(p, before=10, after=6, line_spacing=1.3)
    r = p.add_run("Huayan 场景竞品分析报告")
    _set_run_font(r, "黑体", "Arial", 28, bold=True, color="1F3864")

    # 副标题
    p = doc.add_paragraph()
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    _set_para(p, before=0, after=4, line_spacing=1.2)
    r = p.add_run("工业场景拆解及竞品情报")
    _set_run_font(r, "黑体", "Arial", 16, color="2F5496")

    # 类型
    p = doc.add_paragraph()
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    _set_para(p, before=0, after=18, line_spacing=1.2)
    r = p.add_run("（正式竞品报告 · 内部资料）")
    _set_run_font(r, "宋体", "Times New Roman", 11, color="7F8C8D")

    # 装饰线（Word 段落底部边框，非 ASCII 字符）
    p = doc.add_paragraph()
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    _set_para(p, before=0, after=0, line_spacing=1.0)
    pPr = p._element.get_or_add_pPr()
    pBdr = parse_xml(
        f'<w:pBdr {nsdecls("w")}>'
        f'  <w:bottom w:val="single" w:sz="12" w:space="1" w:color="2F5496"/>'
        f'</w:pBdr>'
    )
    pPr.append(pBdr)

    for _ in range(3):
        p = doc.add_paragraph()
        p.style = doc.styles['Normal']
        p.paragraph_format.first_line_indent = Pt(0)
        _set_para(p, before=0, after=0, line_spacing=1.0)

    # 元数据表
    meta = [
        ("文档编号", "HY-RPT-001-2026"),
        ("文档版本", "V1.0"),
        ("编制日期", "2026年5月"),
        ("密级", "内部资料"),
        ("覆盖范围", "行业层 P0/P1/P2 + 平台能力层"),
        ("来源", "docs/01-product/competitor-intelligence/formal-report.md"),
    ]
    tbl = doc.add_table(rows=len(meta), cols=2)
    tbl.alignment = WD_TABLE_ALIGNMENT.CENTER
    tbl.style = 'Table Grid'
    for idx, (k, v) in enumerate(meta):
        c0, c1 = tbl.rows[idx].cells[0], tbl.rows[idx].cells[1]
        c0.text = ""
        p0 = c0.paragraphs[0]
        p0.alignment = WD_ALIGN_PARAGRAPH.RIGHT
        r0 = p0.add_run(f"{k}：")
        _set_run_font(r0, "宋体", "Times New Roman", 11, bold=True, color="2F5496")
        shd = OxmlElement('w:shd')
        shd.set(qn('w:val'), 'clear')
        shd.set(qn('w:color'), 'auto')
        shd.set(qn('w:fill'), 'F0F4F8')
        c0._tc.get_or_add_tcPr().append(shd)
        c1.text = ""
        p1 = c1.paragraphs[0]
        r1 = p1.add_run(v)
        _set_run_font(r1, "宋体", "Times New Roman", 11)

    doc.add_page_break()


def build_content_section(doc):
    """创建内容节（含页眉页脚，阿拉伯数字页码）."""
    doc.add_section()
    sec = doc.sections[-1]
    sec.top_margin = Cm(2.54)
    sec.bottom_margin = Cm(2.54)
    sec.left_margin = Cm(3.17)
    sec.right_margin = Cm(3.17)

    # 页码格式：阿拉伯数字
    sectPr = sec._sectPr
    pgNumType = OxmlElement('w:pgNumType')
    pgNumType.set(qn('w:fmt'), 'decimal')
    pgNumType.set(qn('w:start'), '1')
    sectPr.append(pgNumType)

    hdr = sec.header
    hdr.is_linked_to_previous = False
    p_h = hdr.paragraphs[0]
    p_h.alignment = WD_ALIGN_PARAGRAPH.CENTER
    r_h = p_h.add_run("Huayan 场景竞品分析报告")
    _set_run_font(r_h, "宋体", "Times New Roman", 9, color="7F8C8D")

    ftr = sec.footer
    ftr.is_linked_to_previous = False
    p_f = ftr.paragraphs[0]
    p_f.alignment = WD_ALIGN_PARAGRAPH.CENTER
    r0 = p_f.add_run("— 第 ")
    _set_run_font(r0, "宋体", "Times New Roman", 9, color="595959")
    _add_field(p_f, "PAGE")
    r2 = p_f.add_run(" 页 共 ")
    _set_run_font(r2, "宋体", "Times New Roman", 9, color="595959")
    _add_field(p_f, "NUMPAGES")
    r3 = p_f.add_run(" 页 —")
    _set_run_font(r3, "宋体", "Times New Roman", 9, color="595959")

    return sec


def build_toc(doc):
    """目录页."""
    p = doc.add_paragraph()
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    _set_para(p, before=0, after=16, line_spacing=1.3)
    r = p.add_run("目  录")
    _set_run_font(r, "黑体", "Arial", 22, bold=True, color="1F3864")
    _add_border_bottom(p, "2F5496")

    # TOC 域
    p = doc.add_paragraph()
    _add_field(p, 'TOC \\o "1-3" \\h \\z \\u')

    # 提示
    p = doc.add_paragraph()
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    _set_para(p, before=6, after=0, line_spacing=1.0)
    r = p.add_run("（请在 Word 中右键此区域 → 更新域 → 更新目录）")
    _set_run_font(r, "宋体", "Times New Roman", 9, color="BFBFBF")

    doc.add_page_break()


def build_disclaimer(doc):
    """报告说明."""
    p = doc.add_paragraph()
    _set_para(p, before=12, after=8, line_spacing=1.3)
    r = p.add_run("报告说明")
    _set_run_font(r, "黑体", "Arial", 18, bold=True, color="1F3864")
    _add_border_bottom(p, "2F5496")

    text = (
        "本报告基于行业公开信息、企业官方网站、上市公司年报及招股说明书、"
        "行业政策文件及公开技术资料整理汇编。竞品分析内容仅用于产品规划和策略参考，"
        "不作为对任何企业的直接评价。报告中涉及的商标和产品名称归各自所有者所有。"
    )
    p = doc.add_paragraph()
    _set_para(p, before=4, after=4, line_spacing=1.6)
    p.paragraph_format.first_line_indent = Pt(24)
    r = p.add_run(text)
    _set_run_font(r, "宋体", "Times New Roman", 11, color="595959")

    doc.add_page_break()


def build_revision_table(doc):
    """修订记录表."""
    compose_heading(doc, "修订记录", 1)

    rev_data = [
        ("V1.0", "2026年5月", "首次发布：场景拆解及竞品分析报告", "Huayan 产品组"),
    ]
    tbl = doc.add_table(rows=len(rev_data) + 1, cols=4)
    tbl.alignment = WD_TABLE_ALIGNMENT.CENTER
    tbl.style = 'Table Grid'

    headers = ["版本", "日期", "修订内容", "编制人"]
    for ci, h in enumerate(headers):
        cell = tbl.rows[0].cells[ci]
        cell.text = ""
        p = cell.paragraphs[0]
        p.alignment = WD_ALIGN_PARAGRAPH.CENTER
        p.style = doc.styles['Normal']
        p.paragraph_format.first_line_indent = Pt(0)
        r = p.add_run(h)
        _set_run_font(r, "黑体", "Arial", 9, bold=True, color="FFFFFF")
        shd = OxmlElement('w:shd')
        shd.set(qn('w:val'), 'clear')
        shd.set(qn('w:color'), 'auto')
        shd.set(qn('w:fill'), '2F5496')
        cell._tc.get_or_add_tcPr().append(shd)

    # 跨页表头
    trPr = tbl.rows[0]._tr.find(qn('w:trPr'))
    if trPr is None:
        trPr = OxmlElement('w:trPr')
        tbl.rows[0]._tr.insert(0, trPr)
    th = OxmlElement('w:tblHeader')
    th.set(qn('w:val'), 'true')
    trPr.append(th)

    for ri, (ver, dt, desc, author) in enumerate(rev_data, 1):
        for ci, val in enumerate([ver, dt, desc, author]):
            cell = tbl.rows[ri].cells[ci]
            cell.text = ""
            p = cell.paragraphs[0]
            p.style = doc.styles['Normal']
            p.paragraph_format.first_line_indent = Pt(0)
            r = p.add_run(val)
            _set_run_font(r, "宋体", "Times New Roman", 9)
            if ri % 2 == 0:
                shd = OxmlElement('w:shd')
                shd.set(qn('w:val'), 'clear')
                shd.set(qn('w:color'), 'auto')
                shd.set(qn('w:fill'), 'F5F7FA')
                cell._tc.get_or_add_tcPr().append(shd)

    doc.add_page_break()


def build_glossary(doc):
    """缩略语表."""
    compose_heading(doc, "缩略语", 1)

    terms = [
        ("AGV", "自动导引车（Automated Guided Vehicle）"),
        ("BAS", "楼宇自控系统（Building Automation System）"),
        ("DCS", "分布式控制系统（Distributed Control System）"),
        ("GIS", "地理信息系统（Geographic Information System）"),
        ("HMI", "人机界面（Human-Machine Interface）"),
        ("KTC", "天津华宁皮带集控系统系列"),
        ("MES", "制造执行系统（Manufacturing Execution System）"),
        ("MQTT", "消息队列遥测传输（Message Queuing Telemetry Transport）"),
        ("OPC UA", "开放平台通信统一架构（Open Platform Communications Unified Architecture）"),
        ("PID", "比例-积分-微分控制（Proportional-Integral-Derivative）"),
        ("PLC", "可编程逻辑控制器（Programmable Logic Controller）"),
        ("PTZ", "云台变焦（Pan-Tilt-Zoom）"),
        ("SAC", "支架电液控系统（天玛智控子系统）"),
        ("SAM", "综采自动化控制系统（天玛智控）"),
        ("SAP", "泵站控制系统（天玛智控子系统）"),
        ("SAV", "工作面视频系统（天玛智控子系统）"),
        ("SCADA", "监控与数据采集系统（Supervisory Control and Data Acquisition）"),
        ("SIP", "会话发起协议（Session Initiation Protocol）"),
        ("SIS", "安全仪表系统（Safety Instrumented System）"),
        ("TBM", "隧道掘进机（Tunnel Boring Machine）"),
        ("TOC", "目录（Table of Contents）"),
        ("VoIP", "基于 IP 的语音传输（Voice over IP）"),
        ("WCS", "仓储控制系统（Warehouse Control System）"),
        ("WMS", "仓储管理系统（Warehouse Management System）"),
    ]

    tbl = doc.add_table(rows=len(terms) + 1, cols=2)
    tbl.alignment = WD_TABLE_ALIGNMENT.CENTER
    tbl.style = 'Table Grid'

    headers = ["缩略语", "全称 / 说明"]
    for ci, h in enumerate(headers):
        cell = tbl.rows[0].cells[ci]
        cell.text = ""
        p = cell.paragraphs[0]
        p.alignment = WD_ALIGN_PARAGRAPH.CENTER
        p.style = doc.styles['Normal']
        p.paragraph_format.first_line_indent = Pt(0)
        r = p.add_run(h)
        _set_run_font(r, "黑体", "Arial", 9, bold=True, color="FFFFFF")
        shd = OxmlElement('w:shd')
        shd.set(qn('w:val'), 'clear')
        shd.set(qn('w:color'), 'auto')
        shd.set(qn('w:fill'), '2F5496')
        cell._tc.get_or_add_tcPr().append(shd)

    trPr = tbl.rows[0]._tr.find(qn('w:trPr'))
    if trPr is None:
        trPr = OxmlElement('w:trPr')
        tbl.rows[0]._tr.insert(0, trPr)
    th = OxmlElement('w:tblHeader')
    th.set(qn('w:val'), 'true')
    trPr.append(th)

    for ri, (abbr, full) in enumerate(terms, 1):
        for ci, val in enumerate([abbr, full]):
            cell = tbl.rows[ri].cells[ci]
            cell.text = ""
            p = cell.paragraphs[0]
            p.style = doc.styles['Normal']
            p.paragraph_format.first_line_indent = Pt(0)
            r = p.add_run(val)
            sz = 9 if ci == 0 else 8.5
            fn = "黑体" if ci == 0 else "宋体"
            _set_run_font(r, fn, "Times New Roman", sz, bold=(ci == 0))
            if ri % 2 == 0:
                shd = OxmlElement('w:shd')
                shd.set(qn('w:val'), 'clear')
                shd.set(qn('w:color'), 'auto')
                shd.set(qn('w:fill'), 'F5F7FA')
                cell._tc.get_or_add_tcPr().append(shd)

    doc.add_page_break()


# ═══════════════════════════════════════════════
# 第三阶段：样式初始化（Style 级定义）
# ═══════════════════════════════════════════════

def _set_style_font(style, ascii_font="Times New Roman", ea_font="宋体",
                    size=11, bold=False, italic=False, color=None):
    """设置 Word Style 的字体属性（包含 eastAsia 中文字体）."""
    style.font.name = ascii_font
    style.font.size = Pt(size)
    style.font.bold = bold
    style.font.italic = italic
    c = _to_color(color)
    if c is not None:
        style.font.color.rgb = c
    rPr = style.element.find(qn('w:rPr'))
    if rPr is None:
        rPr = OxmlElement('w:rPr')
        style.element.append(rPr)
    rFonts = rPr.find(qn('w:rFonts'))
    if rFonts is None:
        rFonts = OxmlElement('w:rFonts')
        rPr.insert(0, rFonts)
    rFonts.set(qn('w:ascii'), ascii_font)
    rFonts.set(qn('w:hAnsi'), ascii_font)
    rFonts.set(qn('w:eastAsia'), ea_font)
    rFonts.set(qn('w:cs'), ascii_font)


def _set_style_para(style, before=0, after=0, line_spacing=1.35,
                    alignment=None, first_indent=None, keep_with_next=True,
                    num_id=None, ilvl=None):
    """设置 Word Style 的段落属性."""
    pf = style.paragraph_format
    pf.space_before = Pt(before)
    pf.space_after = Pt(after)
    pf.line_spacing = line_spacing
    if alignment:
        pf.alignment = alignment
    if first_indent is not None:
        pf.first_line_indent = Pt(first_indent)
    if keep_with_next:
        pf.keep_with_next = True
    if num_id is not None and ilvl is not None:
        pPr = style.element.find(qn('w:pPr'))
        if pPr is None:
            pPr = OxmlElement('w:pPr')
            style.element.insert(0, pPr)
        numPr = OxmlElement('w:numPr')
        ilvl_el = OxmlElement('w:ilvl')
        ilvl_el.set(qn('w:val'), str(ilvl))
        numId_el = OxmlElement('w:numId')
        numId_el.set(qn('w:val'), str(num_id))
        numPr.append(ilvl_el)
        numPr.append(numId_el)
        pPr.append(numPr)


def init_numbering(doc):
    """创建多级列表绑定到 Heading 样式，实现标题自动编号.
    
    编号格式:
      Heading 1: "第一部分" "第二部分" ... (chineseCounting)
      Heading 2: "1.1" "1.2" ... (decimal)
      Heading 3: "1.1.1" "2.0.1" ... (decimal)
      Heading 4: "1.1.1.1" ... (decimal)
    """
    W_NS = 'xmlns:w="http://schemas.openxmlformats.org/wordprocessingml/2006/main"'
    
    numbering_part = doc.part.numbering_part
    numbering_el = numbering_part._element
    
    # 避免与 python-docx 默认 abstractNum(0-8) 冲突
    existing_ids = set()
    for ab in numbering_el.findall(qn('w:abstractNum')):
        aid = ab.get(qn('w:abstractNumId'))
        if aid is not None:
            existing_ids.add(int(aid))
    base_id = max(existing_ids) + 1 if existing_ids else 9
    
    ab_xml = f'''<w:abstractNum w:abstractNumId="{base_id}" {W_NS}>
      <w:multiLevelType w:val="multilevel"/>
      <w:lvl w:ilvl="0">
        <w:start w:val="1"/>
        <w:numFmt w:val="chineseCounting"/>
        <w:lvlText w:val="第%1部分"/>
        <w:lvlJc w:val="left"/>
        <w:pPr><w:ind w:left="0" w:hanging="420"/></w:pPr>
        <w:rPr>
          <w:rFonts w:ascii="Arial" w:eastAsia="黑体" w:hAnsi="Arial" w:cs="Arial"/>
          <w:sz w:val="44"/>
          <w:b/>
          <w:color w:val="1F3864"/>
        </w:rPr>
      </w:lvl>
      <w:lvl w:ilvl="1">
        <w:start w:val="1"/>
        <w:numFmt w:val="decimal"/>
        <w:lvlText w:val="%1.%2"/>
        <w:lvlJc w:val="left"/>
        <w:pPr><w:ind w:left="480" w:hanging="480"/></w:pPr>
        <w:rPr>
          <w:rFonts w:ascii="Arial" w:eastAsia="黑体" w:hAnsi="Arial" w:cs="Arial"/>
          <w:sz w:val="32"/>
          <w:b/>
          <w:color w:val="2F5496"/>
        </w:rPr>
      </w:lvl>
      <w:lvl w:ilvl="2">
        <w:start w:val="1"/>
        <w:numFmt w:val="decimal"/>
        <w:lvlText w:val="%1.%2.%3"/>
        <w:lvlJc w:val="left"/>
        <w:pPr><w:ind w:left="720" w:hanging="480"/></w:pPr>
        <w:rPr>
          <w:rFonts w:ascii="Arial" w:eastAsia="黑体" w:hAnsi="Arial" w:cs="Arial"/>
          <w:sz w:val="26"/>
          <w:b/>
          <w:color w:val="3761B0"/>
        </w:rPr>
      </w:lvl>
      <w:lvl w:ilvl="3">
        <w:start w:val="1"/>
        <w:numFmt w:val="decimal"/>
        <w:lvlText w:val="%1.%2.%3.%4"/>
        <w:lvlJc w:val="left"/>
        <w:pPr><w:ind w:left="960" w:hanging="480"/></w:pPr>
      </w:lvl>
    </w:abstractNum>'''
    
    ab_el = parse_xml(ab_xml)
    numbering_el.append(ab_el)
    
    NUM_ID = 10
    num_xml = f'''<w:num w:numId="{NUM_ID}" {W_NS}>
      <w:abstractNumId w:val="{base_id}"/>
    </w:num>'''
    num_el = parse_xml(num_xml)
    numbering_el.append(num_el)
    
    # 直接在每个 Heading Style 的 pPr 中创建/替换 numPr，
    # 不使用 python-docx 高 API (paragraph_format)，纯 XML 操作
    for idx, hlevel in enumerate(['Heading 1', 'Heading 2', 'Heading 3', 'Heading 4']):
        style = doc.styles[hlevel]
        pPr = style.element.find(qn('w:pPr'))
        if pPr is None:
            pPr = OxmlElement('w:pPr')
            style.element.insert(0, pPr)
        # 移除现有的 numPr（如果存在）
        old_numPr = pPr.find(qn('w:numPr'))
        if old_numPr is not None:
            pPr.remove(old_numPr)
        # 创建新的 numPr
        numPr = OxmlElement('w:numPr')
        ilvl_el = OxmlElement('w:ilvl')
        ilvl_el.set(qn('w:val'), str(idx))
        numId_el = OxmlElement('w:numId')
        numId_el.set(qn('w:val'), str(NUM_ID))
        numPr.append(ilvl_el)
        numPr.append(numId_el)
        pPr.append(numPr)


def init_styles(doc):
    """初始化所有使用的 Word 样式（Style 级定义，非 Run 级覆盖）."""
    # ── Normal (正文) ──
    ns = doc.styles['Normal']
    _set_style_font(ns, "Times New Roman", "宋体", 11)
    _set_style_para(ns, before=0, after=4, line_spacing=1.35,
                    first_indent=24, keep_with_next=False)

    # ── Heading 1 (auto-number: "第一部分") ──
    h1 = doc.styles['Heading 1']
    _set_style_font(h1, "Arial", "黑体", 22, bold=True, color="1F3864")
    _set_style_para(h1, before=26, after=12, line_spacing=1.3)
    # heading 1 底部装饰线通过 compose_heading 中的 _add_border_bottom 实现

    # ── Heading 2 (auto-number: "1.1") ──
    h2 = doc.styles['Heading 2']
    _set_style_font(h2, "Arial", "黑体", 16, bold=True, color="2F5496")
    _set_style_para(h2, before=20, after=8, line_spacing=1.25)

    # ── Heading 3 (auto-number: "1.1.1") ──
    h3 = doc.styles['Heading 3']
    _set_style_font(h3, "Arial", "黑体", 13, bold=True, color="3761B0")
    _set_style_para(h3, before=14, after=6, line_spacing=1.2)

    # ── Heading 4 ──
    h4 = doc.styles['Heading 4']
    _set_style_font(h4, "Arial", "黑体", 11.5, bold=True, color="2F5496")
    _set_style_para(h4, before=10, after=4, line_spacing=1.15)

    # ── List Bullet ──
    lb = doc.styles['List Bullet']
    _set_style_font(lb, "Times New Roman", "宋体", 10.5)
    _set_style_para(lb, before=1, after=1, line_spacing=1.4,
                    first_indent=None)

    # ── List Number ──
    ln = doc.styles['List Number']
    _set_style_font(ln, "Times New Roman", "宋体", 10.5)
    _set_style_para(ln, before=1, after=1, line_spacing=1.4,
                    first_indent=None)


# ═══════════════════════════════════════════════
# 主入口
# ═══════════════════════════════════════════════

def main():
    script_dir = os.path.dirname(os.path.abspath(__file__))
    project_root = os.path.dirname(os.path.dirname(script_dir))

    md_path = os.path.join(project_root, "docs", "01-product",
                           "competitor-intelligence", "formal-report.md")
    output_dir = os.path.join(project_root, "docs", "01-product",
                              "competitor-intelligence")
    os.makedirs(output_dir, exist_ok=True)
    output_path = os.path.join(output_dir, "Huayan场景竞品分析报告_V1.0.docx")

    # ── Step 1: 读取 MD，解析为内容树 ──
    md_text = open(md_path, 'r', encoding='utf-8').read()
    chapters = chunk_parse(md_text)
    # 如果顶层只有 H1（文档标题），取它的子章节作为真正的"章"
    if len(chapters) == 1 and chapters[0].level == 1:
        chapters = chapters[0].subsections
    print(f"[*] 内容解析完成: {len(chapters)} 个章节")

    # ── Step 2: 创建空白文档 + 初始化样式 + 多级编号 ──
    doc = Document()
    init_styles(doc)
    init_numbering(doc)

    # 文档属性
    doc.core_properties.title = "Huayan 场景竞品分析报告"
    doc.core_properties.subject = "工业场景拆解及竞品情报"
    doc.core_properties.author = "Huayan 产品组"
    doc.core_properties.category = "正式竞品报告"

    # ── Step 3: 编排封面 + 内容节 ──
    build_cover(doc)
    content_sec = build_content_section(doc)

    # ── Step 4: 目录页 ──
    build_toc(doc)

    # ── Step 5: 报告说明 ──
    build_disclaimer(doc)

    # ── Step 6: 修订记录表 ──
    build_revision_table(doc)

    # ── Step 7: 缩略语表 ──
    build_glossary(doc)

    # ── Step 8: 编排各章节 ──
    for chapter in chapters:
        compose_heading(doc, chapter.title, chapter.level)
        compose_section(doc, chapter)

    # 如果输出文件被锁定，保存到临时文件并复制
    if os.path.exists(output_path):
        try:
            os.remove(output_path)
        except PermissionError:
            pass

    # Always try direct save first
    try:
        doc.save(output_path)
    except PermissionError:
        # 被锁定（如 Word 打开中）→ 改用新文件名
        base = os.path.splitext(output_path)[0]
        import datetime
        ts = datetime.datetime.now().strftime('%Y%m%d_%H%M%S')
        output_path = f"{base}_{ts}.docx"
        doc.save(output_path)
        print(f"[!] 原始文件名被锁定，已输出至: {os.path.basename(output_path)}")


if __name__ == '__main__':
    main()

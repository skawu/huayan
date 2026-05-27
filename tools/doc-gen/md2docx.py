#!/usr/bin/env python3
"""
Huayan 正式竞品报告 Word 生成器
生成专业 Word 文档：封面 / 目录(域) / 页眉页脚 / 专业字体 / 表格式 / 代码块

用法: python md2docx.py
输出: docs/01-product/competitor-intelligence/Huayan场景竞品分析报告_V2.0.docx
"""

import re, os, textwrap
from docx import Document
from docx.shared import Pt, Cm, RGBColor, Emu
from docx.enum.text import WD_ALIGN_PARAGRAPH, WD_LINE_SPACING
from docx.enum.table import WD_TABLE_ALIGNMENT
from docx.enum.section import WD_ORIENT
from docx.oxml.ns import qn, nsdecls
from docx.oxml import parse_xml
from docx.oxml import OxmlElement


# ═══════════════════════════════════════════════
# 工具函数
# ═══════════════════════════════════════════════

def _make_rpr(font_cn="宋体", font_en="Times New Roman", size=12, bold=False,
              italic=False, color=None):
    """构造 rPr XML 元素，适用于手动创建 run 时嵌入."""
    xml = f'<w:rPr {nsdecls("w")}>' \
          f'  <w:rFonts w:ascii="{font_en}" w:hAnsi="{font_en}" w:eastAsia="{font_cn}" w:cs="{font_en}"/>' \
          f'  <w:sz w:val="{int(size * 2)}"/>' \
          f'  <w:szCs w:val="{int(size * 2)}"/>'
    if bold:
        xml += '<w:b/><w:bCs/>'
    if italic:
        xml += '<w:i/><w:iCs/>'
    if color:
        xml += f'<w:color w:val="{color}"/>'
    xml += '</w:rPr>'
    return xml


def _to_color(val):
    """将字符串色号 '#XXXXXX' / 'XXXXXX' 转为 RGBColor，None 透传."""
    if val is None:
        return None
    if isinstance(val, RGBColor):
        return val
    s = str(val).lstrip('#')
    try:
        return RGBColor(int(s[0:2], 16), int(s[2:4], 16), int(s[4:6], 16))
    except (ValueError, IndexError):
        return None


def set_font(run, font_cn="宋体", font_en="Times New Roman", size=10.5,
             bold=False, italic=False, color=None):
    """统一设置 run 字体属性."""
    run.font.name = font_en
    run.font.size = Pt(size)
    run.bold = bold
    run.italic = italic
    c = _to_color(color)
    if c is not None:
        run.font.color.rgb = c
    rPr = run._element.get_or_add_rPr()
    rFonts = rPr.find(qn('w:rFonts'))
    if rFonts is None:
        rFonts = OxmlElement('w:rFonts')
        rPr.insert(0, rFonts)
    rFonts.set(qn('w:ascii'), font_en)
    rFonts.set(qn('w:hAnsi'), font_en)
    rFonts.set(qn('w:eastAsia'), font_cn)
    rFonts.set(qn('w:cs'), font_en)


def add_para(doc, text="", font_cn="宋体", font_en="Times New Roman",
             size=12, bold=False, italic=False, color=None,
             alignment=None, before=0, after=0, line_spacing=1.5,
             first_line_indent=None):
    """添加一个段落 + 一个 run."""
    para = doc.add_paragraph()
    _apply_spacing(para, before, after, line_spacing)
    if alignment:
        para.alignment = alignment
    if first_line_indent:
        para.paragraph_format.first_line_indent = Pt(first_line_indent)
    if text:
        run = para.add_run(text)
        set_font(run, font_cn, font_en, size, bold, italic, color)
    return para


def _apply_spacing(para, before=0, after=0, line_spacing=1.5):
    pf = para.paragraph_format
    pf.space_before = Pt(before)
    pf.space_after = Pt(after)
    pf.line_spacing = line_spacing


def add_heading_styled(doc, text, level=1):
    """用 Word 内建 Heading 样式，确保目录和导航窗格能识别."""
    para = doc.add_paragraph()
    para.style = doc.styles[f'Heading {level}']
    run = para.add_run(text)
    if level == 1:
        set_font(run, "黑体", "Arial", 22, bold=True, color="1F3864")
        _apply_spacing(para, before=24, after=10, line_spacing=1.3)
        _add_bottom_border(para, "2F5496")
    elif level == 2:
        set_font(run, "黑体", "Arial", 16, bold=True, color="2F5496")
        _apply_spacing(para, before=18, after=8, line_spacing=1.25)
    elif level == 3:
        set_font(run, "黑体", "Arial", 13, bold=True, color="3761B0")
        _apply_spacing(para, before=14, after=6, line_spacing=1.2)
    return para


def _add_bottom_border(para, color="2F5496"):
    pPr = para._element.get_or_add_pPr()
    pBdr = parse_xml(
        f'<w:pBdr {nsdecls("w")}>'
        f'  <w:bottom w:val="single" w:sz="8" w:space="4" w:color="{color}"/>'
        f'</w:pBdr>'
    )
    pPr.append(pBdr)


def add_page_number_footer(footer):
    """在页脚添加 '第 X 页 共 Y 页'."""
    para = footer.paragraphs[0]
    para.alignment = WD_ALIGN_PARAGRAPH.CENTER
    para.paragraph_format.space_before = Pt(0)
    para.paragraph_format.space_after = Pt(0)

    r0 = para.add_run("— 第 ")
    set_font(r0, "宋体", "Times New Roman", 9, color="595959")
    _add_field(para, "PAGE")
    r2 = para.add_run(" 页 共 ")
    set_font(r2, "宋体", "Times New Roman", 9, color="595959")
    _add_field(para, "NUMPAGES")
    r3 = para.add_run(" 页 —")
    set_font(r3, "宋体", "Times New Roman", 9, color="595959")


def _add_field(para, field_name):
    """添加 Word 域代码 (PAGE / NUMPAGES / TOC)."""
    run = para.add_run()
    fc = OxmlElement('w:fldChar')
    fc.set(qn('w:fldCharType'), 'begin')
    run._element.append(fc)

    run2 = para.add_run()
    instr = OxmlElement('w:instrText')
    instr.set(qn('xml:space'), 'preserve')
    instr.text = f' {field_name} '
    run2._element.append(instr)

    run3 = para.add_run()
    fc2 = OxmlElement('w:fldChar')
    fc2.set(qn('w:fldCharType'), 'separate')
    run3._element.append(fc2)

    run4 = para.add_run("1")
    set_font(run4, "宋体", "Times New Roman", 9, color="595959")

    run5 = para.add_run()
    fc3 = OxmlElement('w:fldChar')
    fc3.set(qn('w:fldCharType'), 'end')
    run5._element.append(fc3)


# ═══════════════════════════════════════════════
# Markdown → Word 解析器
# ═══════════════════════════════════════════════

class MarkdownParser:
    """将 MD 文本追加到 doc 对象，按专业格式输出."""

    def __init__(self, doc):
        self.doc = doc
        self.in_code = False
        self.code_lines = []
        self.in_table = False
        self.table_buffer = []
        self.table_count = 0

    def parse(self, md_text):
        lines = md_text.split('\n')
        i = 0
        n = len(lines)
        in_list = False

        while i < n:
            raw = lines[i]
            s = raw.strip()

            # ── 代码块 ──
            if s.startswith('```'):
                if not self.in_code:
                    self.in_code = True
                    self.code_lines = []
                else:
                    self.in_code = False
                    self._emit_code_block()
                i += 1
                continue

            if self.in_code:
                self.code_lines.append(raw)
                i += 1
                continue

            # ── 表格 ──
            if '|' in s and '---' not in s and not s.startswith('>') and not s.startswith('```'):
                if not self.in_table:
                    self.in_table = True
                    self.table_buffer = []
                self.table_buffer.append(raw)
                i += 1
                continue
            if self.in_table:
                self._emit_table()
                self.in_table = False

            # ── 空行 ──
            if not s:
                in_list = False
                i += 1
                continue

            # ── 标题 ──
            hm = re.match(r'^(#{1,3})\s+(.+)$', s)
            if hm:
                level = len(hm.group(1))
                text = re.sub(r'[\*\`]', '', hm.group(2))
                add_heading_styled(self.doc, text, level)
                in_list = False
                i += 1
                continue

            # ── 分割线 ──
            if re.match(r'^-{3,}$', s):
                i += 1
                continue

            # ── 列表 ──
            um = re.match(r'^[\s]*[-*+]\s+(.+)$', s)
            if um:
                text = self._parse_inline(um.group(1))
                p = self.doc.add_paragraph()
                _apply_spacing(p, before=1, after=1, line_spacing=1.4)
                p.paragraph_format.left_indent = Cm(1.0)
                # bullet char
                r0 = p.add_run("\u2022  ")
                set_font(r0, "宋体", "Times New Roman", 10.5)
                for t, b, it, cc in text:
                    r = p.add_run(t)
                    set_font(r, "宋体", "Times New Roman", 10.5, bold=b, italic=it,
                             color="1A1A2E" if cc else None)
                i += 1
                continue

            # ── 有序列表 ──
            om = re.match(r'^[\s]*(\d+)\.\s+(.+)$', s)
            if om:
                num, rest = om.group(1), om.group(2)
                text = self._parse_inline(rest)
                p = self.doc.add_paragraph()
                _apply_spacing(p, before=1, after=1, line_spacing=1.4)
                p.paragraph_format.left_indent = Cm(1.0)
                r0 = p.add_run(f" {num}. ")
                set_font(r0, "宋体", "Times New Roman", 10.5)
                for t, b, it, cc in text:
                    r = p.add_run(t)
                    set_font(r, "宋体", "Times New Roman", 10.5, bold=b, italic=it,
                             color="1A1A2E" if cc else None)
                i += 1
                continue

            # ── 引用块 ──
            if s.startswith('>'):
                text = re.sub(r'^>\s*', '', s)
                p = self.doc.add_paragraph()
                _apply_spacing(p, before=4, after=4, line_spacing=1.3)
                r = p.add_run(text)
                set_font(r, "楷体", "Times New Roman", 10.5, color="595959")
                # left border
                pPr = p._element.get_or_add_pPr()
                pBdr = parse_xml(
                    f'<w:pBdr {nsdecls("w")}>'
                    f'  <w:left w:val="single" w:sz="12" w:space="6" w:color="7F8C8D"/>'
                    f'</w:pBdr>'
                )
                pPr.append(pBdr)
                i += 1
                continue

            # ── 普通段落 ──
            text = self._parse_inline(s)
            p = self.doc.add_paragraph()
            _apply_spacing(p, before=0, after=3, line_spacing=1.5)
            p.paragraph_format.first_line_indent = Pt(24)  # 首行缩进 2 字符
            for t, b, it, cc in text:
                r = p.add_run(t)
                set_font(r, "宋体", "Times New Roman", 11, bold=b, italic=it,
                         color="1A1A2E" if cc else None)
            in_list = False
            i += 1

        # flush
        if self.in_table and self.table_buffer:
            self._emit_table()

    # --- helpers ---

    def _parse_inline(self, text):
        """解析 **bold** *italic* `code` 返回 [(text,bold,italic,is_code),...]."""
        pat = r'(\*\*(.+?)\*\*|\*(.+?)\*|`(.+?)`)'
        parts = []
        pos = 0
        for m in re.finditer(pat, text):
            if m.start() > pos:
                parts.append((text[pos:m.start()], False, False, False))
            if m.group(2):
                parts.append((m.group(2), True, False, False))
            elif m.group(3):
                parts.append((m.group(3), False, True, False))
            elif m.group(4):
                parts.append((m.group(4), False, False, True))
            pos = m.end()
        if pos < len(text):
            parts.append((text[pos:], False, False, False))
        return parts if parts else [(text, False, False, False)]

    def _emit_code_block(self):
        text = '\n'.join(self.code_lines)
        if not text.strip():
            return
        p = self.doc.add_paragraph()
        _apply_spacing(p, before=6, after=6, line_spacing=1.0)
        r = p.add_run(text)
        set_font(r, "Consolas", "Consolas", 8.5, color="1A1A2E")
        # gray background shading
        pPr = p._element.get_or_add_pPr()
        shd = OxmlElement('w:shd')
        shd.set(qn('w:val'), 'clear')
        shd.set(qn('w:color'), 'auto')
        shd.set(qn('w:fill'), 'F0F0F0')
        pPr.append(shd)

    def _set_cell_margins(self, cell, top=40, bottom=40, left=60, right=60):
        """设置单元格内边距（单位：EMU / 1pt=12700 EMU）."""
        tc = cell._tc
        tcPr = tc.get_or_add_tcPr()
        tcMar = OxmlElement('w:tcMar')
        for edge, val in [('top', top), ('bottom', bottom),
                          ('left', left), ('right', right)]:
            el = OxmlElement(f'w:{edge}')
            el.set(qn('w:w'), str(val))
            el.set(qn('w:type'), 'dxa')
            tcMar.append(el)
        tcPr.append(tcMar)

    def _emit_table(self):
        raw = '\n'.join(self.table_buffer)
        self.table_buffer = []
        self.table_count += 1
        rows_data = []
        for ln in raw.strip().split('\n'):
            sl = ln.strip()
            if not sl or re.match(r'^[\s\|:\-]+$', sl):
                continue
            cells = [c.strip() for c in sl.split('|')]
            if cells and cells[0] == '':
                cells = cells[1:]
            if cells and cells[-1] == '':
                cells = cells[:-1]
            if cells:
                rows_data.append(cells)
        if len(rows_data) < 2:
            return

        cols = max(len(r) for r in rows_data)
        rows = len(rows_data)
        table = self.doc.add_table(rows=rows, cols=cols)
        table.alignment = WD_TABLE_ALIGNMENT.CENTER
        table.style = 'Table Grid'

        for ri, row_data in enumerate(rows_data):
            row = table.rows[ri]
            for cj in range(min(cols, len(row_data))):
                cell = row.cells[cj]
                cell.text = ''
                # 单元格内边距
                self._set_cell_margins(cell, top=50, bottom=50, left=80, right=80)
                # 解析内联标记
                texts = self._parse_inline(row_data[cj])
                p = cell.paragraphs[0]
                _apply_spacing(p, before=1, after=1, line_spacing=1.1)
                for t, b, it, cc in texts:
                    r = p.add_run(t)
                    sz = 9 if ri == 0 else 8.5
                    fn = "黑体" if ri == 0 else "宋体"
                    set_font(r, fn, "Calibri", sz, bold=(b or ri == 0),
                             color="FFFFFF" if ri == 0 else "1A1A2E")
                # header row
                if ri == 0:
                    shading = OxmlElement('w:shd')
                    shading.set(qn('w:val'), 'clear')
                    shading.set(qn('w:color'), 'auto')
                    shading.set(qn('w:fill'), '2F5496')
                    cell._tc.get_or_add_tcPr().append(shading)
                    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
                else:
                    # alternating rows
                    if ri % 2 == 0:
                        shading = OxmlElement('w:shd')
                        shading.set(qn('w:val'), 'clear')
                        shading.set(qn('w:color'), 'auto')
                        shading.set(qn('w:fill'), 'F5F7FA')
                        cell._tc.get_or_add_tcPr().append(shading)

        self.doc.add_paragraph().paragraph_format.space_after = Pt(4)


# ═══════════════════════════════════════════════
# 文档构建
# ═══════════════════════════════════════════════

def build_cover(doc):
    """封面 — 独立节，无页眉页脚."""
    section = doc.sections[0]
    section.top_margin = Cm(3.0)
    section.bottom_margin = Cm(2.54)
    section.left_margin = Cm(3.17)
    section.right_margin = Cm(3.17)
    # 封面无页眉页脚
    header = section.header
    header.is_linked_to_previous = False
    for p in header.paragraphs:
        p.clear()
    footer = section.footer
    footer.is_linked_to_previous = False
    for p in footer.paragraphs:
        p.clear()

    # 空行
    for _ in range(5):
        add_para(doc, "", before=0, after=0, line_spacing=1.0)

    # ── 主标题 ──
    add_para(doc, "Huayan 场景竞品分析报告",
             "黑体", "Arial", 28, bold=True, color="1F3864",
             alignment=WD_ALIGN_PARAGRAPH.CENTER, before=10, after=6,
             line_spacing=1.3)

    # ── 副标题 ──
    add_para(doc, "工业场景拆解及竞品情报",
             "黑体", "Arial", 16, color="2F5496",
             alignment=WD_ALIGN_PARAGRAPH.CENTER, before=0, after=4,
             line_spacing=1.2)

    # ── 类型信息 ──
    add_para(doc, "（正式竞品报告·内部资料）",
             "宋体", "Times New Roman", 11, color="7F8C8D",
             alignment=WD_ALIGN_PARAGRAPH.CENTER, before=0, after=18,
             line_spacing=1.2)

    # ── 装饰线 ──
    p = doc.add_paragraph()
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    r = p.add_run("━" * 50)
    set_font(r, "宋体", "Times New Roman", 8, color="2F5496")

    for _ in range(3):
        add_para(doc, "", before=0, after=0, line_spacing=1.0)

    # ── 元数据表 ──
    meta = [
        ("文档版本", "V2.0"),
        ("编制日期", "2026年5月"),
        ("文档密级", "内部资料"),
        ("覆盖范围", "行业层 P0/P1/P2 + 平台能力层"),
        ("文档来源", "docs/01-product/competitor-intelligence/formal-report.md"),
        ("场景框架", "三层场景框架 (行业/能力/部署)"),
    ]
    tbl = doc.add_table(rows=len(meta), cols=2)
    tbl.alignment = WD_TABLE_ALIGNMENT.CENTER
    for idx, (k, v) in enumerate(meta):
        c0, c1 = tbl.rows[idx].cells[0], tbl.rows[idx].cells[1]
        c0.text = ""
        p0 = c0.paragraphs[0]
        p0.alignment = WD_ALIGN_PARAGRAPH.RIGHT
        r0 = p0.add_run(f"{k}：")
        set_font(r0, "宋体", "Times New Roman", 11, bold=True, color="2F5496")
        shd = OxmlElement('w:shd')
        shd.set(qn('w:val'), 'clear')
        shd.set(qn('w:color'), 'auto')
        shd.set(qn('w:fill'), 'F0F4F8')
        c0._tc.get_or_add_tcPr().append(shd)

        c1.text = ""
        p1 = c1.paragraphs[0]
        r1 = p1.add_run(v)
        set_font(r1, "宋体", "Times New Roman", 11)
    add_para(doc, "", before=0, after=0, line_spacing=1.0)

    # 分节 — 内容页从此开始
    doc.add_section()
    new_section = doc.sections[-1]
    new_section.top_margin = Cm(2.54)
    new_section.bottom_margin = Cm(2.54)
    new_section.left_margin = Cm(3.17)
    new_section.right_margin = Cm(3.17)
    return new_section


def build_toc(doc, section):
    """目录页."""
    hdr = section.header
    hdr.is_linked_to_previous = False
    p_h = hdr.paragraphs[0]
    p_h.alignment = WD_ALIGN_PARAGRAPH.CENTER
    r_h = p_h.add_run("Huayan 场景竞品分析报告")
    set_font(r_h, "宋体", "Times New Roman", 9, color="7F8C8D")

    ftr = section.footer
    ftr.is_linked_to_previous = False
    add_page_number_footer(ftr)

    add_para(doc, "目  录", "黑体", "Arial", 22, bold=True,
             color="1F3864", alignment=WD_ALIGN_PARAGRAPH.CENTER,
             before=0, after=16, line_spacing=1.3)
    _add_bottom_border(doc.paragraphs[-1], "2F5496")

    # TOC field
    p = doc.add_paragraph()
    p.alignment = WD_ALIGN_PARAGRAPH.LEFT
    _add_field(p, 'TOC \\o "1-3" \\h \\z \\u')

    # 提示文字
    add_para(doc, "（请在 Word 中右键此区域 → 更新域 → 更新目录以显示完整目录）",
             "宋体", "Times New Roman", 9, color="BFBFBF",
             alignment=WD_ALIGN_PARAGRAPH.CENTER, before=6, after=0,
             line_spacing=1.0)

    doc.add_page_break()


def build_disclaimer(doc):
    """报告说明."""
    add_para(doc, "报告说明", "黑体", "Arial", 18, bold=True,
             color="1F3864", before=12, after=8, line_spacing=1.3)
    _add_bottom_border(doc.paragraphs[-1], "2F5496")

    text = (
        "本报告基于行业公开信息、企业官方网站、上市公司年报及招股说明书、"
        "行业政策文件及公开技术资料整理汇编。竞品分析内容仅用于产品规划和策略参考，"
        "不作为对任何企业的直接评价。报告中涉及的商标和产品名称归各自所有者所有。"
    )
    p = doc.add_paragraph()
    _apply_spacing(p, before=4, after=4, line_spacing=1.6)
    p.paragraph_format.first_line_indent = Pt(24)
    r = p.add_run(text)
    set_font(r, "宋体", "Times New Roman", 11, color="595959")

    doc.add_page_break()


# ═══════════════════════════════════════════════
# 主入口
# ═══════════════════════════════════════════════

def main():
    script_dir = os.path.dirname(os.path.abspath(__file__))
    project_root = os.path.dirname(os.path.dirname(script_dir))
    md_path = os.path.join(project_root, "docs", "01-product",
                           "competitor-intelligence", "formal-report.md")
    # 输出到 dist/ 目录（符合 office-deliverable.md 要求）
    output_dir = os.path.join(project_root, "dist")
    if not os.path.exists(output_dir):
        os.makedirs(output_dir, exist_ok=True)
    output_path = os.path.join(output_dir, "Huayan场景竞品分析报告_V3.0.docx")

    if not os.path.exists(md_path):
        raise FileNotFoundError(f"Markdown not found: {md_path}")

    doc = Document()

    # ── 1. 封面 ──
    content_section = build_cover(doc)

    # ── 2. 目录 ──
    build_toc(doc, content_section)

    # ── 3. 说明 ──
    build_disclaimer(doc)

    # ── 4. 正文 ──
    parser = MarkdownParser(doc)
    md_content = open(md_path, encoding='utf-8').read()
    parser.parse(md_content)

    doc.save(output_path)
    kb = os.path.getsize(output_path) / 1024
    print(f"[OK] Huayan场景竞品分析报告_V3.0.docx 已生成")
    print(f"     路径: {output_path}")
    print(f"     大小: {kb:.1f} KB")


if __name__ == '__main__':
    main()

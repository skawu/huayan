# -*- coding: utf-8 -*-
"""Huayan 产品设计文档 v2 —— 视觉重做（精修 Word 版）。

落地一套"文档设计系统"：品牌封面、章节分隔页、带色条标题、表头填充+隔行底纹表格、
原则/边界/风险提示框、图表边框+图注、页码页脚、可自动更新目录。
内容沿用已确认稿（设计意图视角、中文化书面语、标题无括号）。
"""
import os
from datetime import date

from docx import Document
from docx.shared import Pt, RGBColor, Cm
from docx.enum.text import WD_ALIGN_PARAGRAPH, WD_TAB_ALIGNMENT
from docx.enum.table import WD_TABLE_ALIGNMENT
from docx.enum.section import WD_ORIENT
from docx.oxml.ns import qn
from docx.oxml import OxmlElement

BASE = r'F:/workspace/scada/workbuddy/huayan'
CHART_DIR = os.path.join(BASE, 'product_design_charts')
OUT_DOC = os.path.join(BASE, 'Huayan产品设计文档_v3.docx')

# ---- 文档设计系统色板 ----
C_MAIN = RGBColor(0x1F, 0x3A, 0x5F)
C_AUX = RGBColor(0x2E, 0x6E, 0x8E)
C_WARN = RGBColor(0xC8, 0x86, 0x0D)
C_RISK = RGBColor(0xC0, 0x39, 0x2B)
C_TEXT = RGBColor(0x1A, 0x1A, 0x1A)
C_GRAY = RGBColor(0x5B, 0x64, 0x70)
C_MUTED = RGBColor(0x8A, 0x94, 0xA6)
C_HEAD = '1F3A5F'
C_ALTROW = 'E9EFF4'
C_LINE = 'C9D3DC'
C_WHITE = 'FFFFFF'

# 提示框浅底
TINT_MAIN = 'EAF1F6'
TINT_AUX = 'E7EEF4'
TINT_WARN = 'FBF3E2'
TINT_RISK = 'FBEAE8'
TINT_INFO = 'F4F8FB'

FONT_CN = 'Microsoft YaHei'
FONT_EN = 'Arial'
FONT_CODE = 'Consolas'

doc = Document()

# ---------- 默认样式 ----------
normal = doc.styles['Normal']
normal.font.name = FONT_EN
normal.font.size = Pt(10.5)
normal._element.get_or_add_rPr().append(OxmlElement('w:rFonts'))
rfonts = normal._element.rPr.find(qn('w:rFonts'))
rfonts.set(qn('w:ascii'), FONT_EN)
rfonts.set(qn('w:hAnsi'), FONT_EN)
rfonts.set(qn('w:eastAsia'), FONT_CN)
pf = normal.paragraph_format
pf.line_spacing = 1.6
pf.space_after = Pt(4)
pf.space_before = Pt(2)
pf.alignment = WD_ALIGN_PARAGRAPH.JUSTIFY

# 标题样式
for st_name, sz, color, bar in [('Heading 1', 20, C_MAIN, None),
                                ('Heading 2', 14, C_MAIN, C_HEAD),
                                ('Heading 3', 12, C_TEXT, '2E6E8E')]:
    st = doc.styles[st_name]
    st.font.name = FONT_EN
    st.font.size = Pt(sz)
    st.font.bold = True
    st.font.color.rgb = color
    rpr = st.element.get_or_add_rPr()
    rf = rpr.find(qn('w:rFonts'))
    if rf is None:
        rf = OxmlElement('w:rFonts'); rpr.append(rf)
    rf.set(qn('w:ascii'), FONT_EN); rf.set(qn('w:hAnsi'), FONT_EN)
    rf.set(qn('w:eastAsia'), FONT_CN)
    sp = st.paragraph_format
    sp.space_before = Pt(16 if st_name == 'Heading 1' else 12)
    sp.space_after = Pt(6)
    sp.alignment = WD_ALIGN_PARAGRAPH.LEFT
    if bar:
        pPr = st.element.get_or_add_pPr()
        pbdr = OxmlElement('w:pBdr')
        left = OxmlElement('w:left')
        left.set(qn('w:val'), 'single'); left.set(qn('w:sz'), '18')
        left.set(qn('w:space'), '6'); left.set(qn('w:color'), bar)
        pbdr.append(left); pPr.append(pbdr)

# ---------- 页面 ----------
sec = doc.sections[0]
sec.orientation = WD_ORIENT.PORTRAIT
sec.page_width = Cm(21.0)
sec.page_height = Cm(29.7)
sec.top_margin = Cm(2.5)
sec.bottom_margin = Cm(2.0)
sec.left_margin = Cm(2.5)
sec.right_margin = Cm(2.0)
CONTENT_W = 21.0 - 2.5 - 2.0  # 16.5 cm


# ---------- 基础工具 ----------
def style_run(run, cn=FONT_CN, en=FONT_EN, size=10.5, bold=False,
              color=C_TEXT, italic=False, code=False):
    run.font.size = Pt(size)
    run.font.bold = bold
    run.font.italic = italic
    run.font.color.rgb = color
    use_en = FONT_CODE if code else en
    use_cn = FONT_CN if not code else FONT_CODE
    run.font.name = use_en
    rpr = run._element.get_or_add_rPr()
    rf = rpr.find(qn('w:rFonts'))
    if rf is None:
        rf = OxmlElement('w:rFonts'); rpr.append(rf)
    rf.set(qn('w:ascii'), use_en); rf.set(qn('w:hAnsi'), use_en)
    rf.set(qn('w:eastAsia'), use_cn)


def add_para(text='', size=10.5, bold=False, color=C_TEXT, align='justify',
             space_before=2, space_after=4, italic=False, code=False):
    p = doc.add_paragraph()
    p.paragraph_format.space_before = Pt(space_before)
    p.paragraph_format.space_after = Pt(space_after)
    if align == 'center':
        p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    elif align == 'right':
        p.alignment = WD_ALIGN_PARAGRAPH.RIGHT
    elif align == 'left':
        p.alignment = WD_ALIGN_PARAGRAPH.LEFT
    if text:
        r = p.add_run(text)
        style_run(r, size=size, bold=bold, color=color, italic=italic, code=code)
    return p


def add_runs(segments, size=10.5, align='justify', space_before=2, space_after=4):
    p = doc.add_paragraph()
    p.paragraph_format.space_before = Pt(space_before)
    p.paragraph_format.space_after = Pt(space_after)
    if align == 'center':
        p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    for text, code in segments:
        r = p.add_run(text)
        style_run(r, size=size, code=code)
    return p


def add_bullet(text, size=10.5):
    p = doc.add_paragraph(style='List Bullet')
    p.paragraph_format.space_before = Pt(2)
    p.paragraph_format.space_after = Pt(2)
    p.paragraph_format.line_spacing = 1.5
    r = p.add_run(text)
    style_run(r, size=size)
    return p


def add_heading(num, title, level):
    p = doc.add_paragraph(style=f'Heading {level}')
    if level == 1:
        r = p.add_run(title)
        style_run(r, size=20, bold=True, color=C_MAIN)
    elif level == 2:
        r = p.add_run(f'{num}　')
        style_run(r, size=14, bold=True, color=C_MAIN)
        r = p.add_run(title)
        style_run(r, size=14, bold=True, color=C_MAIN)
    else:
        r = p.add_run(f'{num}　')
        style_run(r, size=12, bold=True, color=C_TEXT)
        r = p.add_run(title)
        style_run(r, size=12, bold=True, color=C_TEXT)
    return p


def add_rule(color=C_HEAD, sz=14, before=2, after=8):
    if not isinstance(color, str):
        color = '%02X%02X%02X' % tuple(color)
    p = doc.add_paragraph()
    p.paragraph_format.space_before = Pt(before)
    p.paragraph_format.space_after = Pt(after)
    pPr = p._p.get_or_add_pPr()
    pbdr = OxmlElement('w:pBdr')
    bottom = OxmlElement('w:bottom')
    bottom.set(qn('w:val'), 'single'); bottom.set(qn('w:sz'), str(sz))
    bottom.set(qn('w:space'), '1'); bottom.set(qn('w:color'), color)
    pbdr.append(bottom); pPr.append(pbdr)
    return p


def set_cell_margins(cell, top=60, bottom=60, left=90, right=90):
    tcPr = cell._tc.get_or_add_tcPr()
    m = OxmlElement('w:tcMar')
    for tag, val in (('top', top), ('bottom', bottom), ('start', left), ('end', right)):
        e = OxmlElement(f'w:{tag}')
        e.set(qn('w:w'), str(val)); e.set(qn('w:type'), 'dxa')
        m.append(e)
    tcPr.append(m)


def shade(cell, fill):
    tcPr = cell._tc.get_or_add_tcPr()
    shd = OxmlElement('w:shd')
    shd.set(qn('w:val'), 'clear'); shd.set(qn('w:color'), 'auto')
    shd.set(qn('w:fill'), fill)
    tcPr.append(shd)


def set_table_borders(table, edges=('top', 'left', 'bottom', 'right', 'insideH', 'insideV'),
                      color=C_LINE, sz=4):
    tblPr = table._tbl.tblPr
    borders = OxmlElement('w:tblBorders')
    for edge in ('top', 'left', 'bottom', 'right', 'insideH', 'insideV'):
        e = OxmlElement(f'w:{edge}')
        if edge in edges:
            e.set(qn('w:val'), 'single'); e.set(qn('w:sz'), str(sz))
            e.set(qn('w:space'), '0'); e.set(qn('w:color'), color)
        else:
            e.set(qn('w:val'), 'none')
        borders.append(e)
    tblPr.append(borders)


def add_table(headers, rows, widths=None, code_cols=None):
    code_cols = code_cols or set()
    table = doc.add_table(rows=1, cols=len(headers))
    table.alignment = WD_TABLE_ALIGNMENT.CENTER
    table.autofit = False
    # header
    hdr = table.rows[0].cells
    for i, h in enumerate(headers):
        shade(hdr[i], C_HEAD)
        set_cell_margins(hdr[i])
        p = hdr[i].paragraphs[0]
        p.alignment = WD_ALIGN_PARAGRAPH.CENTER
        r = p.add_run(h)
        style_run(r, size=9.5, bold=True, color=RGBColor(0xFF, 0xFF, 0xFF))
    table.rows[0]._tr.get_or_add_trPr().append(OxmlElement('w:tblHeader'))
    # body
    for ri, row_data in enumerate(rows):
        row = table.add_row()
        cells = row.cells
        for i, val in enumerate(row_data):
            if ri % 2 == 1:
                shade(cells[i], C_ALTROW)
            set_cell_margins(cells[i])
            p = cells[i].paragraphs[0]
            p.alignment = WD_ALIGN_PARAGRAPH.LEFT
            r = p.add_run(str(val))
            style_run(r, size=9.5, code=(i in code_cols))
        row._tr.get_or_add_trPr().append(OxmlElement('w:cantSplit'))
    if widths:
        for i, w in enumerate(widths):
            for row in table.rows:
                row.cells[i].width = Cm(w)
    set_table_borders(table)
    add_para('', space_before=0, space_after=2)
    return table


def add_callout(kind, body, color=None):
    KIND = {
        '原则': (TINT_MAIN, C_MAIN, '1F3A5F', '原则'),
        '边界': (TINT_AUX, C_AUX, '2E6E8E', '边界'),
        '风险': (TINT_RISK, C_RISK, 'C0392B', '风险'),
        '提示': (TINT_WARN, C_WARN, 'C8860D', '提示'),
        '说明': (TINT_INFO, C_GRAY, '5B6470', '说明'),
    }
    tint, accent, hexaccent, label = KIND.get(kind, (TINT_INFO, C_GRAY, '5B6470', kind))
    table = doc.add_table(rows=1, cols=1)
    table.alignment = WD_TABLE_ALIGNMENT.CENTER
    cell = table.rows[0].cells[0]
    shade(cell, tint)
    set_cell_margins(cell, top=80, bottom=80, left=140, right=100)
    p = cell.paragraphs[0]
    p.paragraph_format.space_after = Pt(0)
    r = p.add_run(f'{label}　')
    style_run(r, size=10, bold=True, color=accent)
    r = p.add_run(body)
    style_run(r, size=10, color=C_TEXT)
    set_table_borders(table, edges=('top', 'left', 'bottom', 'right'), color=C_LINE, sz=4)
    # 左侧加粗强调条（单元格左边框）
    tcPr = cell._tc.get_or_add_tcPr()
    tcBorders = OxmlElement('w:tcBorders')
    left = OxmlElement('w:left')
    left.set(qn('w:val'), 'single'); left.set(qn('w:sz'), '24')
    left.set(qn('w:space'), '0'); left.set(qn('w:color'), hexaccent)
    tcBorders.append(left); tcPr.append(tcBorders)
    add_para('', space_before=0, space_after=4)
    return table


def add_figure(fig_name, caption):
    table = doc.add_table(rows=1, cols=1)
    table.alignment = WD_TABLE_ALIGNMENT.CENTER
    cell = table.rows[0].cells[0]
    shade(cell, C_WHITE)
    set_cell_margins(cell, top=60, bottom=60, left=60, right=60)
    p = cell.paragraphs[0]
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    path = os.path.join(CHART_DIR, fig_name)
    if os.path.exists(path):
        run = p.add_run()
        run.add_picture(path, width=Cm(15.2))
    set_table_borders(table, edges=('top', 'left', 'bottom', 'right'), color=C_LINE, sz=4)
    cp = doc.add_paragraph()
    cp.alignment = WD_ALIGN_PARAGRAPH.CENTER
    cp.paragraph_format.space_after = Pt(10)
    r = cp.add_run(caption)
    style_run(r, size=9, color=C_GRAY, italic=True)
    return table


def add_page_break():
    # 用段落 page_break_before 而非末尾分页符，避免上一页底部产生多余空页
    p = doc.add_paragraph()
    p.paragraph_format.page_break_before = True
    p.paragraph_format.space_before = Pt(0)
    p.paragraph_format.space_after = Pt(0)
    return p


def add_field(paragraph, field):
    run = paragraph.add_run()
    b = OxmlElement('w:fldChar'); b.set(qn('w:fldCharType'), 'begin')
    instr = OxmlElement('w:instrText'); instr.set(qn('xml:space'), 'preserve')
    instr.text = f' {field} '
    e = OxmlElement('w:fldChar'); e.set(qn('w:fldCharType'), 'end')
    run._r.append(b); run._r.append(instr); run._r.append(e)


def set_update_fields():
    settings = doc.settings.element
    u = OxmlElement('w:updateFields'); u.set(qn('w:val'), 'true')
    settings.append(u)


# ---------- 页眉页脚 ----------
def setup_header_footer():
    sec.different_first_page_header_footer = True
    hp = sec.header.paragraphs[0]
    hp.paragraph_format.tab_stops.add_tab_stop(Cm(CONTENT_W), WD_TAB_ALIGNMENT.RIGHT)
    r = hp.add_run('Huayan 产品设计文档（内部版）\tInternal 内部')
    style_run(r, size=9, color=C_GRAY)
    fp = sec.footer.paragraphs[0]
    fp.alignment = WD_ALIGN_PARAGRAPH.CENTER
    r = fp.add_run('第 '); style_run(r, size=9, color=C_GRAY)
    add_field(fp, 'PAGE')
    r = fp.add_run(' 页 / 共 '); style_run(r, size=9, color=C_GRAY)
    add_field(fp, 'NUMPAGES')
    r = fp.add_run(' 页'); style_run(r, size=9, color=C_GRAY)


# ---------- 封面 ----------
def build_cover():
    add_para('', space_after=6)
    # 顶部标签
    p = doc.add_paragraph(); p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    p.paragraph_format.space_after = Pt(10)
    table = doc.add_table(rows=1, cols=1); table.alignment = WD_TABLE_ALIGNMENT.CENTER
    c = table.rows[0].cells[0]; shade(c, TINT_MAIN); set_cell_margins(c, 40, 40, 200, 200)
    pp = c.paragraphs[0]; pp.alignment = WD_ALIGN_PARAGRAPH.CENTER
    r = pp.add_run('模型驱动工业应用平台'); style_run(r, size=10.5, bold=True, color=C_MAIN)
    set_table_borders(table, edges=(), color=C_LINE, sz=4)
    # 大字标
    add_para('Huayan', size=34, bold=True, color=C_MAIN, align='center', space_before=6, space_after=0)
    add_para('华颜', size=24, bold=True, color=C_MAIN, align='center', space_before=0, space_after=6)
    add_para('产品设计文档', size=22, bold=True, color=C_TEXT, align='center', space_before=0, space_after=10)
    add_rule(C_MAIN, sz=18, before=4, after=12)
    # 信息表
    info = [
        ['副标题', '模型驱动工业应用平台 · 产品设计总览（内部版）'],
        ['版本', 'v1.0（编制稿）'],
        ['状态', '编制稿 · 待评审'],
        ['密级', 'Internal（内部）'],
        ['编制日期', date.today().isoformat()],
        ['归属', '独立交付物（参考 canonical，不进 docs/ 治理、不带 doc_id）'],
        ['受众', '研发 / 体验设计 / 测试 / 产品 / 交付 / 运维'],
    ]
    t = doc.add_table(rows=0, cols=2); t.alignment = WD_TABLE_ALIGNMENT.CENTER
    for k, v in info:
        cells = t.add_row().cells
        shade(cells[0], TINT_INFO); set_cell_margins(cells[0]); set_cell_margins(cells[1])
        rp = cells[0].paragraphs[0]; rr = rp.add_run(k); style_run(rr, size=10, bold=True, color=C_AUX)
        vp = cells[1].paragraphs[0]; vr = vp.add_run(v); style_run(vr, size=10, color=C_TEXT)
    for i, w in enumerate([3.2, 12.3]):
        for row in t.rows:
            row.cells[i].width = Cm(w)
    set_table_borders(t, edges=('top', 'left', 'bottom', 'right'), color=C_LINE, sz=4)
    add_para('本文为产品设计意图（应然），不替代已生效 canonical 文档，亦不构成版本承诺。',
             size=9, color=C_GRAY, align='center', space_before=8, space_after=4)


# ---------- 目录（静态生成，任何阅读器均不空白） ----------
def build_toc():
    add_page_break()
    add_para('目录', size=18, bold=True, color=C_MAIN, align='left', space_before=0, space_after=12)
    chapters = [
        (1, '产品概述'), (2, '目标用户与角色'), (3, '产品原则与边界'),
        (4, '产品架构'), (5, '核心能力设计'), (6, '关键流程与工作流'),
        (7, '体验设计'), (8, '行业场景与方案'), (9, '产品演进原则'),
        (10, '产品成功标准'), (11, '产品设计风险与开放问题'),
    ]
    for num, title in chapters:
        p = doc.add_paragraph()
        p.paragraph_format.space_after = Pt(7)
        p.paragraph_format.left_indent = Cm(0.2)
        r = p.add_run(f'第{num:02d}章　'); style_run(r, size=11, bold=True, color=C_AUX)
        r = p.add_run(title); style_run(r, size=11, color=C_TEXT)
    add_para('', space_before=4, space_after=2)
    add_para('附录', size=13, bold=True, color=C_MAIN, space_before=8, space_after=6)
    for label, title in [('A', '术语表'), ('B', '参考文档索引'), ('C', '修订记录')]:
        p = doc.add_paragraph()
        p.paragraph_format.space_after = Pt(5)
        p.paragraph_format.left_indent = Cm(0.6)
        r = p.add_run(f'{label}　'); style_run(r, size=11, bold=True, color=C_AUX)
        r = p.add_run(title); style_run(r, size=11, color=C_TEXT)
    add_para('本文为产品设计意图总览，共 11 章与附录 A/B/C；在 Word 中可使用左侧导航窗格快速跳转。',
             size=9, color=C_GRAY, space_before=8)


# ---------- 章节分隔 ----------
def add_chapter(num, title, lead):
    add_page_break()
    add_para('', space_after=4)
    # 大号章节数字（浅色锚点）
    p = doc.add_paragraph(); p.alignment = WD_ALIGN_PARAGRAPH.LEFT
    p.paragraph_format.space_after = Pt(0)
    r = p.add_run(f'{num:02d}'); style_run(r, size=54, bold=True, color=RGBColor(0xC5, 0xD8, 0xE8))
    add_para(f'第 {num} 章', size=11, bold=True, color=C_AUX, align='left', space_before=0, space_after=2)
    h = doc.add_paragraph(style='Heading 1')
    r = h.add_run(title); style_run(r, size=20, bold=True, color=C_MAIN)
    add_rule(C_MAIN, sz=16, before=4, after=8)
    add_para(lead, size=10.5, color=C_GRAY, align='left', space_before=0, space_after=6, italic=True)


# ---------- 第1章 ----------
def build_ch1():
    add_chapter(1, '产品概述', '明确定位、要解决的问题、五大核心价值，以及从场景到复用的产品主链；并区分"入场券"与"真差异"。')
    add_para('本章明确 Huayan 的定位、要解决的核心问题、五大核心价值与从场景到复用的产品主链，'
             '并区分"入场券"与"真差异"，避免把行业通行能力误认为独占卖点。', space_before=0)
    add_heading('1.1', '我们解决什么问题', 2)
    add_para('工业应用长期在"一次性项目配置"与"可复用工程资产"之间断裂：画面、配置、运行逻辑与交付资料彼此分叉，'
             '现场接入与运行验证难以追踪，行业经验难以沉淀。Huayan 要解决的核心问题是：'
             '如何让工业应用从场景与需求出发，经由统一工程模型进入设计、运行和验证，并最终沉淀为可复用、'
             '可诊断、可交付的工程资产。', space_before=0)
    add_para('产品主链为：工业场景与需求 → 工程模型 → 设计与配置 → Runtime 执行与验证 → 发布交付 → 资产复用。'
             '任何进入产品主线的能力都应能落到上述链路中的明确位置，并具有模型承载、运行语义、验证方式或交付价值；'
             '不能形成闭环的孤立功能不作为平台核心能力。')
    add_heading('1.2', '产品定位与差异化', 2)
    add_para('Huayan 是面向工业现场与工程交付的开源、轻量、本地优先的模型驱动工业应用平台。'
             '它以结构化工程模型为核心，把工业应用的建模、界面与资产编排、数据与事件组织、运行执行、'
             '服务集成、验证和交付连接为一条可追踪的工程链。SCADA/HMI 是平台可以承载的运行展示、'
             '监控交互和工程交付形态之一，不是 Huayan 的上位定义，也不构成平台的全部边界。')
    add_callout('提示', '差异化纪律：模型驱动、拖拽组态、边缘+中心、开放 SDK、AI 辅助均属"入场券"——是参与市场的必要能力，'
                       '而非独占卖点；真差异来自"正式包含状态/命令/事件的工业模型 + 可版本化运行语义 + '
                       '设计端→发布→运行端共享模型 + 专业系统接入 + 资产晋升"的组合。')
    add_figure('fig1_1.png', '图1-1 产品定位与差异化：入场券与真差异的区分（来源：HY-PROD-DEF-001）')
    add_heading('1.3', '五大核心价值', 2)
    add_para('产品价值不以"功能数量"衡量，而以以下可验证结果衡量：')
    add_table(['价值', '定义'], [
        ['模型一致', 'Designer、Runtime 和平台服务围绕同一工程事实协作，减少画面、配置、运行逻辑和交付资料之间的分叉。'],
        ['工程可验证', '模型、数据、事件、动作和运行结果具有明确校验与诊断入口，使"能编辑"进一步成为"能运行、能证明"。'],
        ['本地可运行', '核心工程构建和运行不以持续连接云服务为前提，适应工业现场、边缘设备和受限网络环境。'],
        ['资产可复用', '页面、组件、模型、模板、适配器和交付规则可受控沉淀，降低同类工程重复建设成本。'],
        ['平台可扩展', '通过稳定模型、契约、适配边界和服务边界扩展行业能力，避免把项目特例固化为平台内核。'],
    ], widths=[3.0, 13.5])
    add_para('（来源：HY-PROD-DEF-001 核心价值）', size=9, color=C_GRAY, space_before=0, space_after=8)
    add_heading('1.4', '从场景到复用的产品主链', 2)
    add_para('产品主链把一次工业应用的完整生命周期串成可追踪闭环：场景与需求在统一工程模型中落地为设计与配置，'
             '经由 Runtime 执行与验证，再通过发布交付形成可部署产物，最后沉淀为可复用资产。')
    add_figure('fig1_2.png', '图1-2 从场景到复用的产品主链')
    add_para('为把抽象场景落到可工程化描述，Huayan 以"场景五问"作为场景定义与准入的统一检查：'
             '谁、什么工业对象、何种状态/事件/操作、Huayan 承担什么、如何验证与沉淀。'
             '产品语义框架以统一工程模型承载工业对象、状态、命令、事件，派生设计端配置与运行端投影。', space_before=6)
    add_figure('fig1_3.png', '图1-3 场景五问与产品语义框架（来源：HY-PROD-SCENE-001）')


# ---------- 第2章 ----------
def build_ch2():
    add_chapter(2, '目标用户与角色', '从"承担的用户任务"出发界定五类核心角色，并明确 AI Agent 作为受治理协作执行者的边界。')
    add_para('本章按"承担的用户任务"划分角色，而非按某家客户的部门名称。角色不等同于系统权限；'
             'AI Agent 是受治理的协作执行者，不是最终用户，也不能替代有批准责任的人类角色。', space_before=0)
    add_heading('2.1', '谁在用 Huayan', 2)
    add_para('Huayan 的用户群分为三类核心工程构建者与六类扩展角色，辅以关键利益相关方，'
             '共同构成从需求到复用的协作者网络。')
    add_heading('2.2', '三类工程构建者', 2)
    add_table(['角色', '核心任务', '主要接触面'], [
        ['工业应用工程师', '将场景与需求转化为可运行工程，组织模型、页面、数据、绑定和动作。', 'Designer、工程模型、模板与校验'],
        ['自动化工程师', '连接现场数据与控制边界，定义点位、质量、采样和受控写入关系。', 'Designer、适配能力、Runtime 诊断'],
        ['项目交付工程师', '将工程、资源、运行配置和验证材料形成可部署交付包。', '发布交付、配置、Runtime、部署运维文档'],
    ], widths=[3.4, 8.4, 4.7])
    add_para('上述三类角色共同构成第一用户群：工程构建者。Huayan 的基础体验首先应降低他们从需求到'
             '可运行、可验证工程的成本。', size=9, color=C_GRAY, space_before=0, space_after=8)
    add_figure('fig2_1.png', '图2-1 角色与利益相关方地图（来源：HY-PROD-ROLE-001）')
    add_heading('2.3', '扩展角色与利益相关方', 2)
    add_para('扩展角色在核心构建者之外覆盖模板沉淀、集成、调试、运行、验收与扩展开发；'
             '利益相关方负责产品事实源、边界裁决与质量治理。')
    add_table(['扩展角色', '核心任务'], [
        ['行业方案与模板构建者', '把行业对象、页面、规则和验收经验沉淀为受控资产。'],
        ['系统集成商', '将 Huayan 与控制系统、业务系统、设备和第三方平台集成。'],
        ['现场调试人员', '在现场完成安装、连接、联调、问题定位和交接。'],
        ['运行与运维人员', '使用 Runtime 观察和操作被授权的工业应用并处理异常。'],
        ['验收与质量人员', '按需求和交付基线验证工程及运行结果。'],
        ['平台扩展开发者', '开发组件、适配器、服务或工程工具扩展。'],
    ], widths=[4.5, 12.0])
    add_para('关键利益相关方：项目负责人、产品负责人、架构与软件设计负责人、体验设计负责人、'
             '安全合规负责人、交付/运维/测试/发布负责人、开源贡献者与生态伙伴。', size=9.5, color=C_TEXT, space_before=6, space_after=8)
    add_heading('2.4', '从需求到复用的角色协作', 2)
    add_para('角色沿六阶段任务链协作：场景与需求澄清 → 工程建模与配置 → 运行验证 → 发布与交付 → 现场运行与维护 → '
             '资产沉淀与扩展。每一阶段有明确主责任角色与产出，使责任可追踪。')
    add_figure('fig2_2.png', '图2-2 角色协作流转（六阶段）（来源：HY-PROD-ROLE-001）')


# ---------- 第3章 ----------
def build_ch3():
    add_chapter(3, '产品原则与边界', '固化设计原则、承担与不承担的范围，以及与外部系统的分工；边界防止范围因项目需求或品类认知发生漂移。')
    add_para('本章固化 Huayan 的设计原则、承担与不承担的范围，以及与外部系统的分工。边界的存在是为了防止产品范围因'
             '项目需求或传统品类认知发生漂移。', space_before=0)
    add_heading('3.1', '六条产品设计原则', 2)
    add_table(['原则', '含义'], [
        ['模型先于界面特例', '跨工程能力先形成模型和契约，再进入 Designer、Runtime 或服务。'],
        ['Runtime 可执行', '设计能力必须有清晰的运行语义或交付语义，不能停留在孤立编辑效果。'],
        ['当前与目标分离', '目标能力、规划能力和实验能力必须显式标识，不包装成当前已交付能力。'],
        ['本地优先而非本地限定', '核心可离线运行，同时允许通过适配器和服务集成外部系统。'],
        ['行业复用而非单行业绑定', '优先用真实行业场景验证，但平台定义不被任一单一行业窄化。'],
        ['契约唯一', '持久化格式、接口和字段以机器事实源为准，正式产品文档不复制具体实例或示例载荷。'],
    ], widths=[3.6, 12.9])
    add_para('（来源：HY-PROD-DEF-001 产品原则）', size=9, color=C_GRAY, space_before=0, space_after=8)
    add_heading('3.2', '我们做什么、不做什么', 2)
    add_para('核心边界是工业应用的模型化构建、业务逻辑、运行执行、服务集成、验证诊断和工程交付。'
             '边界内表示产品允许并需要建立稳定能力，不表示每项能力在当前版本均已完整实现；实现状态由能力地图和发布证据给出。')
    add_table(['边界内（Huayan 承担）', '说明'], [
        ['工程建模', '组织页面、组件、工业对象、数据、绑定、动作及其他受支持工程语义。'],
        ['设计与配置', '通过 Designer 创建、编辑、校验和准备发布工程。'],
        ['业务逻辑引擎', '设计、校验、仿真、发布和受控执行系统级业务逻辑，并提供运行监视、故障诊断和审计。'],
        ['运行与交互', '通过 Runtime 装载 RuntimePackage，执行 RuntimeSnapshot，完成运行呈现、数据响应、动作闭环和诊断。'],
        ['平台服务与适配', '以明确进程、接口和适配边界连接工程、运行、协议、存储和发布能力。'],
        ['工程交付与复用', '对工程、业务逻辑模板、资源、配置、验证依据和可复用资产进行受控组织。'],
    ], widths=[4.3, 12.2])
    add_callout('边界', '非目标（不做什么）：不以网页画面编辑器、后台管理模板或单一 HMI 外壳定义整个产品；'
                       '不内置替代 PLC、DCS、SIS、设备安全保护或行业认证系统；不把业务逻辑引擎建设为脱离工程模型的'
                       '独立低代码工作流平台；不默认提供绕过发布链的在线热修改；不追求无边界地内置所有工业协议与业务系统；'
                       '不要求核心工程依赖公有云、在线账号或外部大模型才能运行。')
    add_figure('fig3_1.png', '图3-1 产品边界：做 / 不做 / 外部系统（来源：HY-PROD-BOUND-001）')
    add_heading('3.3', '与外部系统的分工', 2)
    add_para('Huayan 与外部系统受控集成，不替代其控制与安全责任。下列边界是产品责任分界的核心：')
    add_table(['外部系统', 'Huayan 的关系', 'Huayan 不承担的责任'], [
        ['PLC、DCS、IEC 61499 控制设备及专用控制器', '通过协议或适配边界交换数据、状态和受控命令。', '不以内置替代实时控制、设备保护、最终动作许可。'],
        ['SIS、安全联锁和功能安全系统', '展示允许公开的状态并按批准接口集成。', '不替代安全功能、独立保护层或安全责任。'],
        ['MES、ERP、调度及行业业务系统', '通过服务或数据接口协作，可在业务逻辑中调用获批准能力。', '不把所有上层业务流程吸收到平台内核。'],
        ['云平台与外部 AI 服务', '可作为可选集成能力接入。', '核心工程构建和运行不以持续联网或云端推理为前提；AI 不得直接发布或执行生产业务逻辑。'],
        ['客户现场与交付系统', '通过部署、配置和交付资产适配现场。', '客户凭据、生产秘密、现场专有拓扑不进入通用产品仓库。'],
    ], widths=[4.6, 6.0, 5.9])
    add_para('判断一项能力是否属于 Huayan 主线，应优先检查：是否进入统一工程模型或受控契约；是否在 Designer、'
             '业务逻辑引擎、Runtime、平台服务或交付资产中有明确责任位置；能否形成可验证、可诊断或可复用的工程价值；'
             '是否不侵入外部控制与安全系统的责任边界。', size=9.5, color=C_TEXT, space_before=6, space_after=4)


# ---------- 第4章 ----------
def build_ch4():
    add_chapter(4, '产品架构', '总体架构、工程到运行的发布链、设计态与运行态的关系，以及统一工程模型与事实所有权。')
    add_para('本章给出产品的总体架构、从工程到运行的发布链、设计态与运行态的关系，以及统一工程模型与事实所有权。'
             '架构内核由四类稳定规则/契约/不变量承载，是设计端与运行端共享的语义基础。', space_before=0)
    add_heading('4.1', '总体架构一览', 2)
    add_para('Huayan 总体架构分为四层：应用层承载设计端 Designer 与运行端 Runtime；能力引擎层提供模型、界面组态、'
             '数据与绑定、业务逻辑、监测诊断与智能辅助六类能力；架构内核规定统一模型、工程与发布、运行执行、'
             '资产与元数据四类稳定契约；外部系统经适配边界接入。')
    add_figure('fig4_1.png', '图4-1 总体架构（容器级）（来源：HY-OD-002 总体架构、HY-PROD-BIZ-001）')
    add_heading('4.2', '从工程到运行的发布链', 2)
    add_para('发布链是连接设计与运行的确定性通道：工程文档 ProjectDocument 经批准后形成发布基线 Release Baseline，'
             '派生运行快照 RuntimeSnapshot 并封装为运行包 RuntimePackage，最终由 Runtime 只读装载执行。'
             '运行端不装载可变的 ProjectDocument，从而保证工程事实的唯一来源。')
    add_figure('fig4_2.png', '图4-2 工程到运行的发布链（来源：HY-PROD-BIZ-001、ADR-HY-008）')
    add_heading('4.3', '设计态与运行态', 2)
    add_para('设计态 Designer 负责建模、配置、校验、仿真与发布准备；运行态 Runtime 负责装载运行包、执行、状态订阅、'
             '动作闭环、诊断与处置。两态共享同一工程事实：不互相矛盾；运行端不回写工程事实，不制造第二事实源。')
    add_figure('fig4_3.png', '图4-3 设计态与运行态（来源：HY-UX-PRIN-001）')
    add_heading('4.4', '统一工程模型', 2)
    add_para('统一工程模型以工业对象、状态、命令、事件语义承载工程，是 Designer、业务逻辑引擎、Runtime、'
             '平台服务和工程资产之间的共同语义基础。事实所有权三分法界定：Huayan 自有（HuayanOwned）由平台维护；'
             '外部权威（ExternalAuthoritative）来自专业系统且不得被平台改写为第二权威；只读投影（Projection）如快照、'
             '交接包、日志、台账，均为事实的受控呈现，不得作为第二事实源。')
    add_figure('fig4_4.png', '图4-4 统一工程模型与事实所有权（来源：HY-PROD-BIZ-001）')


# ---------- 第5章 ----------
def build_ch5():
    add_chapter(5, '核心能力设计', '以产品能力地图为基准描述核心能力域的设计意图与成熟度口径；目录、目标或文档均不能单独证明"已验证/可交付"。')
    add_para('本章以产品能力地图为基准描述核心能力域的设计意图与当前成熟度口径。成熟度按"目标/骨架/部分/已验证/可交付"'
             '分级；目录存在、可构建或文档描述均不能单独证明"已验证"或"可交付"。', space_before=0)
    add_heading('5.1', '能力设计概览', 2)
    add_para('产品能力由十个能力域构成。下图给出各能力域在设计意图下的目标成熟度（示意），具体当前事实以'
             '《产品能力地图》及其引用的机器源、测试和发布证据为准。')
    add_figure('fig5_1.png', '图5-1 能力设计概览（设计意图下的目标成熟度示意）（来源：HY-PROD-CAP-001）')
    add_heading('5.2', '工程建模与设计', 2)
    add_para('工程建模是边界内的基础能力：统一表达工程、页面、组件、数据、绑定、动作及受支持扩展语义，并保持版本与兼容规则。'
             '当前基线为"部分"——已存在唯一 ProjectDocument 机器事实源和兼容契约，旧格式转换与语义收敛仍有后续任务。'
             '工程设计由 Designer 的工程构建能力承接：创建、编辑、组织、校验并准备发布工业应用工程；'
             'Designer 产品与冻结设计基线已建立，完整工程流程仍按实施与验收任务推进。')
    add_heading('5.3', '系统级业务编排', 2)
    add_para('业务逻辑引擎只负责工业应用中的系统级业务组织：多设备顺序启停和协同、系统运行模式与业务许可、'
             '条件/分支/并行/等待/延时/超时、有限重试/取消/人工确认/转人工处置、告警/视频/通知/外部服务联动、'
             '受控故障处置/补偿/批准恢复、运行实例/执行轨迹/结果解释/审计。它不负责协议会话、页面渲染、告警的'
             '独立生命周期、PLC 扫描周期或设备内部控制、急停与安全联锁。该能力当前为"目标"：产品功能与架构边界'
             '已进入评审，尚无足够实现、测试和交付证据。')
    add_heading('5.4', '运行与执行', 2)
    add_para('运行与执行由 Runtime 承接：接纳并装载 RuntimePackage，执行其中的 RuntimeSnapshot，提供运行呈现、'
             '状态响应、动作闭环、业务逻辑和诊断；不直接装载可变 ProjectDocument。当前基线为"部分"——Runtime 入口'
             '及基础运行能力存在，目标 RuntimePackage 链的完整性、稳定性和交付性仍以机器契约、测试与发布证据为准。')
    add_heading('5.5', '数据与外部集成', 2)
    add_para('数据与事件组织以可追踪模型连接数据源、标签、属性、事件和动作；当前为"部分"。'
             '外部适配与集成通过可扩展边界接入工业协议、设备数据和外部业务系统，当前为"骨架至部分"——'
             '存在目标适配服务和相关实现，不代表全部协议达到生产交付等级。平台服务围绕工程、资产、运行、适配、'
             '存储、发布和治理提供受控能力，当前为"骨架至部分"。')
    add_heading('5.6', '资产复用与生态扩展', 2)
    add_para('工程资产与行业复用沉淀可复用组件、模型、业务逻辑模板、适配和验收资产，并明确适用边界；'
             '当前为"目标至部分"——仓库存在迁移输入和设计资产，正式资产模型、质量门禁与主样板闭环仍需收敛。'
             '生态扩展与工程辅助通过稳定契约扩展组件、业务节点、协议、服务、工具及可选 AI 辅助能力；'
             'AI 只能作为受校验、可审计、人工确认的可选辅助，不能绕过工程模型或运行控制边界，当前为"目标至骨架"。')
    add_callout('说明', '诚实边界：模拟/未连接/真实已验证接入必须分轴呈现，不把模拟值、定时器或预设制品冒充真实运行证据；'
                       '"已验证/可交付"必须绑定版本与证据，不得由目录、目标或文档描述替代。')
    add_para('能力协作关系：工程模型与契约是共同语义基础；Designer 经发布链形成 Release Baseline、RuntimeSnapshot 与 '
             'RuntimePackage；Runtime 受控执行；业务逻辑引擎组织系统级业务，数据/事件/动作/适配/告警/历史/审计提供支撑，'
             '不反向形成第二套业务事实源；验证、诊断、发布和交付贯穿所有能力域。', size=9.5, color=C_TEXT, space_before=6, space_after=4)


# ---------- 第6章 ----------
def build_ch6():
    add_chapter(6, '关键流程与工作流', '端到端价值流、设计到发布的闭环，以及离线、联机与运行三态协作；每步都应有可追踪输入与输出。')
    add_para('本章描述 Huayan 的端到端价值流、从设计到发布的闭环，以及离线、联机与运行三态协作。'
             '流程的每一步都应有可追踪输入与输出，不依赖截图、演示或目录存在来证明交付。', space_before=0)
    add_heading('6.1', '端到端价值流', 2)
    add_para('从工业场景到工程交付与资产复用的业务价值流为：场景与目标 → 需求和验收意图 → 工程建模、业务逻辑和配置 → '
             '运行验证与问题修正 → 发布和部署准备 → 现场交付与受控运行 → 诊断、反馈和资产复用。')
    add_table(['阶段', '主要活动', '业务结果', '主责任角色'], [
        ['场景定义', '识别目标、对象、边界、约束和成功条件。', '可进入需求的场景基线。', '产品/行业方案、工业应用工程师'],
        ['需求与验收', '把用户任务和质量约束转为可追踪要求。', '需求与验收意图。', '需求、质量、安全相关角色'],
        ['工程构建', '组织工程模型、界面、数据、动作、业务逻辑和可复用资产。', '可校验工程。', '工业应用与自动化工程师'],
        ['运行验证', '执行离线/联机验证，识别各类偏差。', '可重复验证结果与诊断证据。', '工程、调试与测试人员'],
        ['发布交付', '固化版本、制品、配置边界、说明、验收和回滚入口。', '版本绑定交付基线。', '交付、发布与配置管理角色'],
        ['现场运行', '在授权边界内发起业务、观察、交互、维护和恢复。', '稳定运行与受控反馈。', '运行、运维和现场调试人员'],
        ['资产复用', '复核项目经验，剥离客户特例并形成通用资产。', '平台或行业资产改进。', '产品、模板构建者和扩展开发者'],
    ], widths=[2.4, 5.6, 4.5, 4.0])
    add_figure('fig6_1.png', '图6-1 端到端价值流（七阶段）（来源：HY-PROD-BIZ-001）')
    add_heading('6.2', '设计到发布的闭环', 2)
    add_para('设计配置、校验仿真、发布准备与运行端装载运行包构成发布闭环：设计态产出经校验仿真后进入发布准备，'
             '由运行端只读装载运行包执行；运行结果反馈回设计与验证，形成可追踪的迭代。')
    add_figure('fig6_2.png', '图6-2 设计到发布闭环')
    add_heading('6.3', '离线、联机与运行三态协作', 2)
    add_para('离线工程是核心构建路径：无需连接现场即可完成模型、业务逻辑和资产组织、静态校验、仿真与交付准备。'
             '联机调试是受控验证路径：连接运行环境获取实时状态、验证集成和业务逻辑并诊断偏差，不能绕过外部控制和安全边界。'
             '现场运行是已接纳 RuntimePackage 的执行路径：Runtime 依据其 RuntimeSnapshot 和 Release Baseline 追踪服务授权用户任务。'
             '三者共享产品语义，但具体通信、部署、同步和变更机制由系统架构与需求裁决。')
    add_figure('fig6_3.png', '图6-3 三态协作（来源：HY-PROD-BIZ-001）')


# ---------- 第7章 ----------
def build_ch7():
    add_chapter(7, '体验设计', '设计系统、信息架构与导航、交互与状态设计，以及运行工作台与关键界面；体验遵循"任务和工程对象优先"。')
    add_para('本章描述 Huayan 的设计系统、信息架构与导航、交互与状态设计，以及运行工作台与关键界面。'
             '体验设计遵循"任务和工程对象优先于内部目录、类和服务"的稳定原则，并对工业状态作多通道表达。', space_before=0)
    add_heading('7.1', '设计系统', 2)
    add_para('Huayan 设计系统采用四层结构：设计令牌 Tokens（颜色语义、字体层级、间距、尺寸、圆角、边框、阴影、焦点、动效的原子值）；'
             '主题 Theme（把 token 映射为产品主题，Alpha 冻结浅色主题）；基础原语 Primitives（按钮、输入、列表/树项、'
             '表格单元、页签、面板、对话表面等）；复合模式 Patterns（导航、检查器、表单、问题列表、校验结果、长任务、'
             '确认与诊断等）。产品图标与工业图元分库；SVG 是批准的视觉事实源方向。')
    add_figure('fig7_1.png', '图7-1 设计系统结构（来源：HY-UX-DS-001）')
    add_heading('7.2', '信息架构与导航', 2)
    add_para('Designer 采用"一级工作区活动栏 → 上下文资源树 → 编辑器页签"三层导航的应用壳，并协调检查器、问题面板和状态栏；'
             '面板可折叠和调整，不允许自由漂浮。七个一级工作区承载九个功能域，共二十三个主页面为已冻结基线：'
             '项目（P01–P06）、模型（P07–P09）、画面（P10–P12）、数据（P13–P14）、逻辑（P15–P16）、'
             '运行配置（P17–P21）、发布（P22–P23）。页面是应用用例与状态投影，不拥有领域事实。')
    add_figure('fig7_2.png', '图7-2 信息架构与导航（七工作区 / 23 页面）（来源：HY-UX-DES-002）')
    add_heading('7.3', '交互与状态设计', 2)
    add_para('稳定体验原则包括：任务和工程对象优先于内部目录；同一工程语义贯穿构建、校验、发布和运行，但工程持久化、'
             'RuntimeSnapshot、RuntimePackage 与运行状态是不同受控表示，界面不复制第二份字段事实；'
             '状态必须多通道表达，不能只靠颜色——离线、加载、错误、只读、权限、冲突、质量和告警可区分；'
             '重要操作先呈现对象、影响、权限和结果；错误应靠近来源并可定位、可恢复、最小披露。')
    add_para('工业语义合成由 TagState、AlarmState、InteractionState 三维合成，合成规则必须确定、可测试、可诊断；'
             '告警不能覆盖坏质量或权限状态，模拟/陈旧/不确定等质量信息不得被默认值隐藏。', size=9.5, color=C_TEXT, space_before=6, space_after=8)
    add_heading('7.4', '运行工作台与关键界面', 2)
    add_para('运行端按当班岗位与责任组织五大运行工作台：我的运行、调度、处置、交接、日志。'
             'Duty/Role 仅驱动组织与可见性，不构成第二权限系统。界面遵循统一设计系统配色，状态多通道表达，'
             '不只用颜色区分。')
    add_figure('fig7_3.png', '图7-3 五大运行工作台（来源：HY-UX-PRIN-001）')
    add_figure('fig7_4.png', '图7-4 关键界面示意（设计端工程 / 运行端监控 / 运行工作台，线框级）')


# ---------- 第8章 ----------
def build_ch8():
    add_chapter(8, '行业场景与方案', '行业覆盖策略、场景与产品能力映射，以及行业方案示例；三轴正交、不因单行业需求扩大平台内核。')
    add_para('本章描述 Huayan 的行业覆盖策略、场景与产品能力映射，以及行业方案示例。'
             '核心纪律：行业覆盖、场景抽象、资产构成是三条相互正交的轴，互不混用；不因单行业需求扩大平台内核，'
             '差异归资产与适配器。', space_before=0)
    add_heading('8.1', '行业覆盖策略', 2)
    add_para('行业覆盖轴采用三层结构回答"Huayan 覆盖什么市场与业务"：行业门类（按 GB/T 4754 划分，如采矿业、'
             '制造业、电力/热力/燃气及水生产和供应业）→ 行业细类（煤矿、钢铁、水务等）→ 完整应用场景'
             '（角色目标、工业对象、规则、交互和交付约束构成的工程化闭环）。能源管理、安防等不属于独立行业门类，'
             '作为跨行业平台能力存在。')
    add_figure('fig8_1.png', '图8-1 行业覆盖三轴正交（来源：HY-PROD-IND-002）')
    add_para('三轴正交：行业覆盖轴回答市场覆盖；场景抽象轴（平台参考/行业模式/项目实例）回答场景如何被抽象、'
             '验证和复用；资产轴回答工程由哪些可复用资产构成。三者不可混用、不可互相替代，也不得新增第四或第五层级。',
             size=9.5, color=C_TEXT, space_before=6, space_after=8)
    add_heading('8.2', '场景与产品能力映射', 2)
    add_para('目标行业逐场景技术特征 → Huayan 产品资产与能力映射要求每个场景同时完成两类映射：A 类行业技术事实（9 项：'
             '工艺/物流/能流、对象层级、控制与保护边界、工况、事实权威、调度责任、异常降级、安全不可越界、现有系统边界）'
             '与 B 类 Huayan 产品映射（17 项：对象/拓扑、状态/事件、运行上下文、规则、模式、调度、Case、页面、'
             'Kit/Template、Adapter 契约等）。每条映射必须能回答 Designer 如何配置、Runtime 如何运行、如何验收。')
    add_para('映射规则：不因单行业需求扩 Core，行业参数与模式集合优先进入 Asset；协议、专业算法、供应商字段优先进入 '
             'Adapter/Plugin；专业事实必须保留七要素（source/authority/version/time/quality/context/evidence），'
             'Huayan 不成为外部专业事实的第二权威。当前 13 个行业场景簇按 Track A（商业核心）、Track B（异质验证）、'
             'Expansion/Ecosystem（扩张与生态）三组组织，其中煤矿、水务、港口为 Track A 逐场景 100% 映射。', size=9.5, color=C_TEXT, space_before=6, space_after=8)
    add_figure('fig8_2.png', '图8-2 行业场景能力映射（示例矩阵，示意）（来源：HY-PROD-INDMAP-001）')
    add_heading('8.3', '行业方案示例', 2)
    add_para('以煤矿生产运行与调度中心为例：Huayan 承担上层运行组织、调度事实与处置闭环，基于 CoalMineOperationsTemplate '
             '在 Designer 配置，由 Runtime 执行岗位工作台/调度/交接/日志/Case/主辅系统/检修/应急八类工作流；'
             '安全硬实时、保护、瓦斯/水害等专业安全职责不得转移给 Huayan。该示例明确标注不越界：Huayan 不接管专控与保护，'
             '只引用安全监控与专业灾害系统的状态/方式/结果。')
    add_figure('fig8_3.png', '图8-3 行业方案示意（煤矿示例，标注不越界）（来源：HY-PROD-SOL-COAL-001）')


# ---------- 第9章 ----------
def build_ch9():
    add_chapter(9, '产品演进原则', '演进逻辑、开放核心与分层，以及资产晋升与可复制交付；以"用户可实际使用的垂直切片"为单位。')
    add_para('本章描述 Huayan 的演进逻辑、开放核心与分层，以及资产晋升与可复制交付。'
             '演进以"用户可实际使用的垂直切片"为单位，用真实使用结果决定下一步，反过度工程。', space_before=0)
    add_heading('9.1', '演进逻辑', 2)
    add_para('演进以垂直切片为单位：每个切片是用户可实际使用的版本，而非内部模块或目录；真实使用结果驱动下一步；'
             '反过度工程——只实现当前切片所需最薄的接缝（seam）；资产按"项目事实 → Kit/Template/Core"逐级晋升；'
             '采用 Usage-Gated 演进：用真实使用决定路径，而非凭愿景扩张。')
    add_figure('fig9_1.png', '图9-1 演进逻辑：垂直切片 + 使用门槛')
    add_heading('9.2', '开放核心与分层', 2)
    add_para('产品分为三层，承担内容与隔离要求明确：平台核心承载通用工程模型、业务逻辑引擎、Designer/Runtime 基础、'
             '验证与扩展边界，必须隔离客户秘密和行业特例；行业资产承载经复核的行业对象、业务逻辑模板、集成和验收知识，'
             '必须隔离未验证商业承诺和具体客户配置；项目交付承载项目工程、现场适配、Release Baseline、RuntimeSnapshot、'
             'RuntimePackage 与验收证据，必须隔离不可追踪手工修改和未受控凭据。')
    add_table(['范围', '承担内容', '必须隔离'], [
        ['平台核心', '通用工程模型、业务逻辑引擎、Designer/Runtime 基础、验证与扩展边界。', '客户秘密和行业特例。'],
        ['行业资产', '经复核的行业对象、业务逻辑模板、集成和验收知识。', '未验证商业承诺和具体客户配置。'],
        ['项目交付', '项目工程、现场适配、Release Baseline、RuntimeSnapshot、RuntimePackage 与验收证据。', '不可追踪手工修改和未受控凭据。'],
    ], widths=[3.0, 8.5, 5.0])
    add_para('（来源：HY-PROD-BIZ-001 开放核心、行业资产与项目交付）', size=9, color=C_GRAY, space_before=0, space_after=8)
    add_heading('9.3', '资产晋升与可复制交付', 2)
    add_para('项目资产只有在去除客户专有信息、证明跨项目复用价值并完成兼容评审后，才能提升为行业或平台资产；'
             '行业资产升级为平台通用能力前，必须完成产品、架构与兼容性评审。可复制交付要求交付结果能反查版本、'
             '来源、配置边界和证据，使同类工程从一次性项目配置转为可建模、可验证、可交付、可诊断、可复用的工程生产过程。')


# ---------- 第10章 ----------
def build_ch10():
    add_chapter(10, '产品成功标准', '成功标准与北极星，以及双维度设计验证；成功标准用于判断业务架构是否成立，而非功能数量。')
    add_para('本章给出 Huayan 的产品成功标准与北极星，以及双维度设计验证方法。成功标准用于判断业务架构是否成立，'
             '而非功能数量的多寡。', space_before=0)
    add_heading('10.1', '成功标准与北极星', 2)
    add_para('业务架构是否成立至少通过以下结果判断：场景能追踪到需求、工程和验收；业务逻辑能够设计、校验、仿真、'
             '发布、执行并解释结果；工程能在批准环境中重复构建、运行和诊断；交付结果能反查版本、来源、配置边界和证据；'
             '现场问题能进入受控修正而非形成不可追踪分叉；可复用资产具有适用范围、版本、质量和兼容依据。')
    add_figure('fig10_1.png', '图10-1 成功标准与北极星（来源：HY-PROD-BIZ-001 成功判断）')
    add_heading('10.2', '设计验证', 2)
    add_para('产品设计需通过双维度验证：工程可靠（真实 .hy 工程、保存重启、类型绑定、离线可用）与体验吸引'
             '（真实 GUI、视觉一致、焦点反馈、状态正确）。两个维度均需真实人机验收——单测、录屏或 Mock 不可替代。'
             '这呼应产品的诚实边界：模拟/未连接/真实已验证接入必须分轴呈现，不把模拟值、定时器或预设制品冒充真实运行证据。')
    add_figure('fig10_2.png', '图10-2 双维度设计验证（来源：HY-UX-PRIN-001、HY-PROD-DEF-001）')


# ---------- 第11章 ----------
def build_ch11():
    add_chapter(11, '产品设计风险与开放问题', '主要设计风险与开放设计问题；风险来自边界漂移、成熟度缺口与诚实边界失效。')
    add_para('本章列出主要设计风险与开放设计问题。风险来自边界漂移、成熟度缺口与诚实边界失效；'
             '开放问题需在后续产品或架构裁决中澄清。', space_before=0)
    add_heading('11.1', '主要设计风险', 2)
    add_table(['风险', '说明', '缓解'], [
        ['边界漂移', '因项目需求或传统 SCADA/HMI 认知，使产品范围侵入控制或安全责任。', '以 HY-PROD-BOUND-001 边界与需求准入规则为硬约束，改变边界须升级为产品/架构裁决。'],
        ['成熟度误述', '目录、目标或文档被包装为已交付能力。', '严格"当前与目标分离"；"已验证/可交付"必须绑定版本与证据。'],
        ['诚实边界失效', '模拟值或预设制品被冒充为真实运行证据。', '模拟/未连接/真实三类分轴呈现；双维度设计验证以真实人机验收为准。'],
        ['单行业绑定', '被任一行业（如煤矿）窄化为行业专属产品。', '三轴正交；差异归 Asset 与 Adapter；行业不得重定义平台边界。'],
        ['过度工程', '为愿景扩张内核而非服务真实切片。', '垂直切片 + Usage-Gated 演进；只实现最薄 seam。'],
        ['AI 越界', 'AI 直接发布或执行生产业务逻辑。', 'AI 仅作受校验、可审计、人工确认的可选辅助，不绕过模型与控制边界。'],
    ], widths=[3.0, 7.5, 6.0])
    add_para('当前端到端追踪与交付证据、产品级 L0～L6 追踪与系统验收仍是后续 P0 缺口，需在发布基线中闭环。',
             size=9.5, color=C_TEXT, space_before=6, space_after=8)
    add_heading('11.2', '开放设计问题', 2)
    add_bullet('业务逻辑引擎进入"目标"后，如何在 Runtime 中形成可观察、可解释的业务执行过程，并与外部控制器保持责任边界？')
    add_bullet('行业资产模型、质量门禁与主样板闭环如何从"目标至部分"收敛为可交付？')
    add_bullet('多站点集中运行与断链自治在真实工业网络下如何验证"本地自治—重连对账"的确定性？')
    add_bullet('设计系统与运行端在浅色冻结主题之外，是否以及何时引入新主题或交互范式（需独立评审）？')
    add_bullet('AI 辅助的边界与审计机制如何在不绕过工程模型的前提下落地为受控能力？')


# ---------- 附录 ----------
def build_appendix():
    add_page_break()
    for _ in range(2):
        add_para('', space_after=8)
    add_para('附录', size=18, bold=True, color=C_MAIN, align='left', space_before=0, space_after=4)
    add_rule(C_MAIN, sz=16, before=4, after=10)
    add_heading('A', '术语表', 2)
    add_para('收录文中出现的英文专有名词与缩写，便于跨文档对齐。', space_before=0)
    add_table(['术语', '全称 / 释义'], [
        ['Designer', '面向工业应用工程的设计与配置环境，负责建模、界面与资产编排、配置、校验和发布准备。'],
        ['Runtime', '接纳并装载 RuntimePackage 的运行端，执行其中的 RuntimeSnapshot。'],
        ['工程文档 ProjectDocument', 'Huayan 工程的持久化事实源，字段级事实由 schemas/ 等机器源定义。'],
        ['发布基线 Release Baseline', '通过批准的工程形成的发布基态，派生运行快照与运行包。'],
        ['运行快照 RuntimeSnapshot', '从发布基线派生的运行态投影，被封装进运行包。'],
        ['运行包 RuntimePackage', '包含 RuntimeSnapshot 的可部署运行制品，由 Runtime 只读装载。'],
        ['适配器 Adapter / Plugin', '连接工业协议、设备数据与外部业务系统的可扩展边界。'],
        ['能力引擎', '模型 / 界面组态 / 数据与绑定 / 业务逻辑 / 监测诊断 / 智能辅助六类能力集合。'],
        ['业务逻辑引擎', '组织系统级工业业务的设计、校验、仿真、发布与受控执行的能力名称。'],
        ['资产 Asset', '可复用组件、模型、模板、适配与验收资产的统称（Kit/Template/AssetPackage）。'],
        ['事实所有权三分法', 'HuayanOwned（平台自有）/ ExternalAuthoritative（外部权威）/ Projection（只读投影）。'],
        ['场景抽象轴', '平台参考场景 / 行业模式场景 / 项目实例场景的抽象层级。'],
        ['行业覆盖轴', '行业门类 → 行业细类 → 完整应用场景的市场覆盖结构。'],
    ], widths=[5.0, 11.5])
    add_heading('B', '参考文档索引', 2)
    add_para('本文设计意图以下列 canonical 文档为事实源；具体字段、契约、接口与实现状态以其机器事实源为准。')
    add_table(['doc_id', '标题'], [
        ['HY-PROD-DEF-001', 'Huayan 产品定义'],
        ['HY-PROD-BOUND-001', 'Huayan 产品边界与非目标'],
        ['HY-PROD-ROLE-001', 'Huayan 角色与利益相关方'],
        ['HY-PROD-CAP-001', 'Huayan 产品能力地图'],
        ['HY-PROD-SCENE-001', 'Huayan 场景架构总览'],
        ['HY-PROD-BIZ-001', 'Huayan 业务架构总览'],
        ['HY-PROD-IND-002', 'Huayan 行业覆盖与场景产品化'],
        ['HY-PROD-INDMAP-001', '目标行业场景与 Huayan 产品能力映射（评审中）'],
        ['HY-UX-PRIN-001', 'Huayan 体验设计原则'],
        ['HY-UX-DS-001', 'Huayan 设计系统'],
        ['HY-UX-DES-002', 'Huayan Designer 信息架构与页面基线'],
        ['HY-OD-002', 'Huayan 总体架构设计（V2.1）'],
        ['ADR-HY-008', 'ProjectDocument 持久化契约'],
        ['ADR-HY-011', '业务逻辑引擎定位与架构边界'],
        ['ADR-HY-013', '架构内核定义与边界'],
        ['GitHub Issue #986/#988/#930/#1148/#2368/#2538', '相关产品与架构设计决策'],
    ], widths=[7.5, 9.0], code_cols={0})
    add_heading('C', '修订记录', 2)
    add_table(['版本', '日期', '变更说明', '编制 / 修改'], [
        ['v1.0', date.today().isoformat(), '首次编制：产品设计意图总览，覆盖 11 章 + 附录与 24 张图表。', '小颜（AI 协作）'],
    ], widths=[2.0, 3.3, 8.2, 3.0])
    add_para('说明：本文为编制稿，待产品负责人与项目负责人评审后定稿。', size=9, color=C_GRAY, space_before=4, space_after=4)


def main():
    setup_header_footer()
    build_cover()
    build_toc()
    build_ch1(); build_ch2(); build_ch3(); build_ch4(); build_ch5()
    build_ch6(); build_ch7(); build_ch8(); build_ch9(); build_ch10(); build_ch11()
    build_appendix()
    set_update_fields()
    doc.save(OUT_DOC)
    print('DOC_SAVED', OUT_DOC, 'paras=', len(doc.paragraphs), 'tables=', len(doc.tables))


if __name__ == '__main__':
    main()

# -*- coding: utf-8 -*-
"""Huayan 产品设计文档示意图 v2 —— 扁平卡片 / 圆角 / 语义色 / 状态胶囊风格。

视觉语言：
- 卡片：圆角矩形 + 轻微投影 + 语义色填充（浅色底 + 深色字 / 实心强调）
- 连线：圆头箭头，品牌色，克制使用
- 状态：胶囊（pill）表达已具备 / 适配 / 目标 等
- 层级：横向条带堆叠表达分层架构
"""
import os
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
from matplotlib.patches import FancyBboxPatch, FancyArrowPatch, Polygon

plt.rcParams['font.sans-serif'] = ['Microsoft YaHei', 'SimHei', 'Arial']
plt.rcParams['axes.unicode_minus'] = False

OUT = r'F:/workspace/scada/workbuddy/huayan/product_design_charts'
os.makedirs(OUT, exist_ok=True)

# ---- 文档设计系统色板 ----
C_MAIN = '#1F3A5F'      # 主色 深蓝
C_AUX = '#2E6E8E'       # 辅助 青蓝
C_TINT = '#EAF1F6'      # 主色浅底
C_TINT2 = '#DCE8F1'     # 辅助浅底
C_LIGHT = '#F4F8FB'     # 近白底
C_WARN = '#C8860D'      # 注意 琥珀
C_RISK = '#C0392B'      # 风险 红
C_OK = '#2E7D5B'        # 成功 绿
C_TEXT = '#1A1A1A'
C_GRAY = '#5B6470'
C_MUTED = '#8A94A6'
C_LINE = '#C9D3DC'
C_WHITE = '#FFFFFF'
C_HEAD = '#1F3A5F'      # 表头/标题强调

SHADOW = '#AEB9C4'


def new_fig(w=10, h=5):
    fig, ax = plt.subplots(figsize=(w, h), dpi=200)
    ax.set_xlim(0, 1)
    ax.set_ylim(0, 1)
    ax.axis('off')
    fig.patch.set_facecolor('white')
    return fig, ax


def card(ax, x, y, w, h, text, fc=C_LIGHT, ec=C_MAIN, tc=C_TEXT,
         fs=10, bold=True, radius=0.014, lw=1.5, shadow=True, z=3):
    if shadow:
        ax.add_patch(FancyBboxPatch((x + 0.006, y - 0.008), w, h,
                     boxstyle=f"round,pad=0,rounding_size={radius}",
                     fc=SHADOW, ec='none', zorder=z - 1, alpha=0.45))
    ax.add_patch(FancyBboxPatch((x, y), w, h,
                 boxstyle=f"round,pad=0,rounding_size={radius}",
                 fc=fc, ec=ec, lw=lw, zorder=z))
    ax.text(x + w / 2, y + h / 2, text, ha='center', va='center',
            fontsize=fs, color=tc, fontweight='bold' if bold else 'normal',
            zorder=z + 1, linespacing=1.25)


def pill(ax, x, y, w, h, text, fc=C_TINT2, tc=C_MAIN, fs=8.5, radius=0.02):
    ax.add_patch(FancyBboxPatch((x, y), w, h,
                 boxstyle=f"round,pad=0,rounding_size={radius}",
                 fc=fc, ec='none', zorder=2))
    ax.text(x + w / 2, y + h / 2, text, ha='center', va='center',
            fontsize=fs, color=tc, fontweight='bold', zorder=3)


def arrow(ax, x1, y1, x2, y2, color=C_GRAY, lw=1.6, label=None, rad=0.0):
    ax.add_patch(FancyArrowPatch((x1, y1), (x2, y2),
                 arrowstyle='-|>', mutation_scale=14, color=color,
                 linewidth=lw, zorder=1, connectionstyle=f"arc3,rad={rad}"))
    if label:
        ax.text((x1 + x2) / 2, (y1 + y2) / 2 + 0.018, label, fontsize=8,
                color=C_GRAY, ha='center', va='center', zorder=4,
                bbox=dict(boxstyle='round,pad=0.15', fc='white', ec='none', alpha=0.85))


def chain(ax, labels, y=0.38, h=0.26, x0=0.02, w=0.13, gap=0.028,
          fcs=None, ecs=None, tcs=None, fs=9):
    n = len(labels)
    fcs = fcs or [C_LIGHT] * n
    ecs = ecs or [C_MAIN] * n
    tcs = tcs or [C_TEXT] * n
    for i, l in enumerate(labels):
        x = x0 + i * (w + gap)
        card(ax, x, y, w, h, l, fc=fcs[i], ec=ecs[i], tc=tcs[i], fs=fs)
        if i < n - 1:
            nx = x0 + (i + 1) * (w + gap)
            arrow(ax, x + w + 0.002, y + h / 2, nx - 0.002, y + h / 2,
                  color=C_MAIN, lw=1.4)


def band(ax, x, y, w, h, text, fc, ec, tc, fs=10, left_tag=None):
    card(ax, x, y, w, h, text, fc=fc, ec=ec, tc=tc, fs=fs, shadow=False, lw=1.2, radius=0.01)
    if left_tag:
        pill(ax, x + 0.012, y + h - 0.07, 0.16, 0.055, left_tag,
             fc=C_WHITE, tc=ec, fs=7.5)


def save(fig, name):
    fig.savefig(os.path.join(OUT, name), dpi=200, bbox_inches='tight',
                facecolor='white')
    plt.close(fig)


# ---------- 图1-1 产品定位与差异化 ----------
def fig1_1():
    fig, ax = new_fig(10, 4.2)
    card(ax, 0.03, 0.55, 0.45, 0.36,
         '入场券 · 必要能力\n模型驱动 / 拖拽组态\n边缘+中心 / 开放 SDK / AI 辅助',
         fc=C_TINT2, ec=C_MUTED, tc=C_GRAY, fs=10.5)
    card(ax, 0.52, 0.55, 0.45, 0.36,
         '真差异 · 组合形成\n含状态/命令/事件的工业模型\n可版本化运行语义\n设计端→发布→运行端共享模型\n专业系统接入 + 资产晋升',
         fc=C_TINT, ec=C_MAIN, tc=C_MAIN, fs=10.5)
    card(ax, 0.03, 0.12, 0.94, 0.33,
         'Huayan：模型驱动的工业应用平台\n不等于传统监控组态 / SCADA-HMI —— 把专业系统的任务·建议·结果组织成完整用户应用，而非替代专业系统',
         fc=C_WHITE, ec=C_AUX, tc=C_TEXT, fs=10.5)
    save(fig, 'fig1_1.png')


# ---------- 图1-2 从场景到复用的主链 ----------
def fig1_2():
    fig, ax = new_fig(11, 2.8)
    chain(ax, ['工业场景\n与需求', '统一工程\n模型', '设计配置', 'Runtime\n执行验证',
               '发布交付', '资产\n复用'],
          y=0.34, h=0.34, x0=0.02, w=0.135, gap=0.026,
          fcs=[C_TINT, C_TINT, C_LIGHT, C_TINT2, C_TINT, C_MAIN],
          ecs=[C_MAIN, C_MAIN, C_MAIN, C_AUX, C_MAIN, C_MAIN],
          tcs=[C_MAIN, C_MAIN, C_TEXT, C_AUX, C_MAIN, C_WHITE])
    save(fig, 'fig1_2.png')


# ---------- 图1-3 场景五问与产品语义框架 ----------
def fig1_3():
    fig, ax = new_fig(10, 4.4)
    card(ax, 0.03, 0.66, 0.94, 0.26,
         '场景五问：谁 · 什么工业对象 · 何种状态/事件/操作 · Huayan 承担什么 · 如何验证与沉淀',
         fc=C_TINT, ec=C_MAIN, tc=C_MAIN, fs=10)
    sems = ['工业对象', '状态', '命令', '事件', '能力符合性', '运行事实']
    for i, s in enumerate(sems):
        x = 0.04 + i * (0.15 + 0.004)
        card(ax, x, 0.34, 0.146, 0.2, s, fc=C_WHITE, ec=C_AUX, tc=C_AUX, fs=9, shadow=False)
    card(ax, 0.03, 0.06, 0.94, 0.22,
         '产品语义框架：以统一工程模型承载对象/状态/命令/事件，派生设计端配置与运行端投影',
         fc=C_TINT2, ec=C_MUTED, tc=C_GRAY, fs=9.5)
    save(fig, 'fig1_3.png')


# ---------- 图2-1 角色与利益相关方地图 ----------
def fig2_1():
    fig, ax = new_fig(10, 4.6)
    card(ax, 0.03, 0.6, 0.45, 0.34,
         '核心工程构建者\n工业应用工程师 / 自动化工程师\n项目交付工程师',
         fc=C_TINT, ec=C_MAIN, tc=C_MAIN, fs=10)
    card(ax, 0.52, 0.6, 0.45, 0.34,
         '扩展角色\n行业模板构建者 / 系统集成商\n现场调试 / 运行运维 / 验收质量 / 平台扩展开发者',
         fc=C_TINT2, ec=C_AUX, tc=C_AUX, fs=9.5)
    card(ax, 0.03, 0.1, 0.94, 0.4,
         '关键利益相关方\n项目负责人 · 产品负责人 · 架构负责人 · 体验负责人 · 安全合规负责人 · 交付运维负责人 · 开源与生态伙伴',
         fc=C_LIGHT, ec=C_MUTED, tc=C_TEXT, fs=10)
    save(fig, 'fig2_1.png')


# ---------- 图2-2 角色协作流转（六阶段） ----------
def fig2_2():
    fig, ax = new_fig(11, 2.8)
    chain(ax, ['场景与需求', '工程建模配置', '运行验证', '发布交付', '现场运行维护', '资产沉淀扩展'],
          y=0.34, h=0.34, x0=0.02, w=0.145, gap=0.024,
          fcs=[C_TINT, C_TINT, C_LIGHT, C_TINT2, C_TINT, C_MAIN],
          ecs=[C_MAIN] * 5 + [C_MAIN],
          tcs=[C_MAIN, C_MAIN, C_TEXT, C_AUX, C_MAIN, C_WHITE])
    save(fig, 'fig2_2.png')


# ---------- 图3-1 产品边界 ----------
def fig3_1():
    fig, ax = new_fig(10, 5)
    # 外框（产品范围）
    ax.add_patch(FancyBboxPatch((0.06, 0.12), 0.88, 0.82,
                 boxstyle="round,pad=0,rounding_size=0.02",
                 fc='none', ec=C_MUTED, lw=1.6, ls=(0, (4, 3)), zorder=1))
    ax.text(0.5, 0.95, '产品范围 · 我们做什么', ha='center',
            fontsize=11, color=C_MAIN, fontweight='bold')
    # 中央：边界内
    card(ax, 0.22, 0.46, 0.56, 0.34,
         '边界内（Huayan 承担）\n工程建模 · 业务逻辑编排 · 运行执行\n平台服务与适配 · 工程交付与复用',
         fc=C_TINT, ec=C_MAIN, tc=C_MAIN, fs=10)
    # 左下：非目标
    card(ax, 0.08, 0.18, 0.4, 0.2,
         '非目标 · 不做什么\n不内置替代控制安全 / 不做通用低代码\n不无限内置协议',
         fc=C_WHITE, ec=C_WARN, tc=C_WARN, fs=8.5)
    # 右下：外部系统
    card(ax, 0.52, 0.18, 0.4, 0.2,
         '外部系统 · 不替代，仅受控集成\nPLC/DCS/SIS · MES/ERP\n云平台 / 外部 AI',
         fc=C_WHITE, ec=C_RISK, tc=C_RISK, fs=8.5)
    save(fig, 'fig3_1.png')


# ---------- 图4-1 总体架构（容器级） ----------
def fig4_1():
    fig, ax = new_fig(10, 5.6)
    band(ax, 0.05, 0.64, 0.9, 0.26,
         '应用层　设计端 Designer · 运行端 Runtime（均由统一工程模型驱动）',
         fc=C_TINT, ec=C_MAIN, tc=C_MAIN, fs=10, left_tag='L1')
    band(ax, 0.05, 0.44, 0.9, 0.16,
         '能力引擎层（六类）　模型 / 界面组态 / 数据与绑定 / 业务逻辑 / 监测诊断 / 智能辅助',
         fc=C_TINT2, ec=C_AUX, tc=C_AUX, fs=9, left_tag='L2')
    band(ax, 0.05, 0.24, 0.9, 0.16,
         '架构内核（四类稳定契约）　统一模型 · 工程与发布 · 运行执行 · 资产与元数据',
         fc=C_WHITE, ec=C_MAIN, tc=C_TEXT, fs=9, left_tag='L3')
    band(ax, 0.05, 0.06, 0.9, 0.14,
         '外部系统　协议设备 / 控制系统 / 业务系统 / 云平台（经适配边界接入）',
         fc=C_LIGHT, ec=C_MUTED, tc=C_GRAY, fs=9, left_tag='EXT')
    for yy in (0.64, 0.44, 0.24):
        arrow(ax, 0.5, yy, 0.5, yy - 0.04, color=C_MUTED, lw=1.3)
    save(fig, 'fig4_1.png')


# ---------- 图4-2 工程到运行的发布链 ----------
def fig4_2():
    fig, ax = new_fig(11, 2.8)
    chain(ax, ['工程文档\nProjectDocument', '发布基线\nRelease Baseline', '运行快照\nRuntimeSnapshot',
               '运行包\nRuntimePackage', '运行端\nRuntime（只读装载）'],
          y=0.33, h=0.36, x0=0.02, w=0.17, gap=0.028,
          fcs=[C_TINT, C_TINT, C_TINT2, C_TINT2, C_MAIN],
          ecs=[C_MAIN] * 4 + [C_MAIN],
          tcs=[C_MAIN, C_MAIN, C_AUX, C_AUX, C_WHITE])
    save(fig, 'fig4_2.png')


# ---------- 图4-3 设计态与运行态 ----------
def fig4_3():
    fig, ax = new_fig(10, 4)
    card(ax, 0.05, 0.4, 0.4, 0.42,
         '设计态 Designer\n建模 · 配置 · 校验\n仿真 · 发布准备',
         fc=C_TINT, ec=C_MAIN, tc=C_MAIN, fs=10)
    card(ax, 0.55, 0.4, 0.4, 0.42,
         '运行态 Runtime\n装载运行包 · 执行\n状态 · 诊断 · 处置',
         fc=C_TINT2, ec=C_AUX, tc=C_AUX, fs=10)
    arrow(ax, 0.45, 0.61, 0.55, 0.61, color=C_MAIN, lw=1.6, label='发布链（只读装载）')
    card(ax, 0.05, 0.06, 0.9, 0.24,
         '两态共享同一工程事实：不互相矛盾；运行端不回写工程事实，不制造第二事实源',
         fc=C_LIGHT, ec=C_MUTED, tc=C_TEXT, fs=9.5)
    save(fig, 'fig4_3.png')


# ---------- 图4-4 统一工程模型与事实所有权 ----------
def fig4_4():
    fig, ax = new_fig(10, 4.4)
    card(ax, 0.03, 0.62, 0.3, 0.3, 'Huayan 自有\n(HuayanOwned)',
         fc=C_TINT, ec=C_MAIN, tc=C_MAIN, fs=9.5)
    card(ax, 0.36, 0.62, 0.3, 0.3, '外部权威\n(ExternalAuthoritative)',
         fc=C_WHITE, ec=C_AUX, tc=C_AUX, fs=9.5)
    card(ax, 0.69, 0.62, 0.28, 0.3, '只读投影\n(Projection)',
         fc=C_TINT2, ec=C_MUTED, tc=C_GRAY, fs=9.5)
    card(ax, 0.03, 0.16, 0.94, 0.32,
         '统一工程模型：以对象/状态/命令/事件语义承载\n快照 · 交接包 · 日志 · 台账均为只读投影，不得作为第二事实源',
         fc=C_LIGHT, ec=C_MUTED, tc=C_TEXT, fs=9.5)
    save(fig, 'fig4_4.png')


# ---------- 图5-1 能力成熟度（阶梯） ----------
def fig5_1():
    fig, ax = new_fig(11, 6.4)
    domains = ['工程模型与契约', '设计端构建', '业务逻辑引擎', '运行端执行', '数据与事件',
               '平台服务', '外部适配集成', '资产与复用', '验证诊断质量', '发布部署交付']
    levels = ['目标', '骨架', '部分', '已验证', '可交付']
    lvl_color = {'目标': C_MUTED, '骨架': C_TINT2, '部分': '#9DBBD6',
                 '已验证': C_AUX, '可交付': C_MAIN}
    lvl_fill = {'目标': '#EDEFF2', '骨架': C_TINT2, '部分': '#C9DCEC',
                '已验证': '#Bcd9e8'.replace('d', 'D'), '可交付': C_MAIN}
    lvl_fill['已验证'] = '#BBD9E8'
    status = ['部分', '部分', '目标', '部分', '部分', '骨架', '骨架', '目标', '部分', '骨架']
    STRONG = {'目标': '#9AA7B4', '骨架': '#5E9BC4', '部分': '#3E7CA8',
              '已验证': C_AUX, '可交付': C_MAIN}
    ax.set_xlim(0, 1); ax.set_ylim(0, 1); ax.axis('off')
    # 标题
    ax.text(0.02, 0.975, '能力域', fontsize=9.5, va='center', color=C_MAIN, fontweight='bold')
    for j, lv in enumerate(levels):
        ax.text(0.3 + j * 0.136 + 0.064, 0.975, lv, fontsize=8.5, va='center',
                ha='center', color=C_MAIN, fontweight='bold')
    for r, d in enumerate(domains):
        y = 0.93 - (r + 1) * 0.086
        ax.text(0.04, y + 0.035, d, fontsize=8.5, va='center', color=C_TEXT)
        idx = levels.index(status[r])
        for j, lv in enumerate(levels):
            x = 0.3 + j * 0.136
            if j < idx:
                fill, ec, tc, label = lvl_fill[lv], lvl_color[lv], C_MAIN, lv
            elif j == idx:
                fill, ec, tc, label = STRONG[lv], C_MAIN, C_WHITE, lv
            else:
                fill, ec, tc, label = C_WHITE, C_LINE, C_MUTED, ''
            card(ax, x + 0.004, y, 0.128, 0.072, label,
                 fc=fill, ec=ec, tc=tc, fs=7.5, shadow=False,
                 lw=1.4 if j == idx else 1.0, radius=0.012)
    ax.text(0.02, 0.02, '说明：成熟度按"目标/骨架/部分/已验证/可交付"分级；本图为设计意图视角，具体当前实现以能力地图与发布证据为准。',
            fontsize=7.5, color=C_MUTED)
    save(fig, 'fig5_1.png')


# ---------- 图6-1 端到端价值流（七阶段） ----------
def fig6_1():
    fig, ax = new_fig(11, 2.8)
    chain(ax, ['场景定义', '需求与验收', '工程构建', '运行验证', '发布交付', '现场运行', '资产复用'],
          y=0.34, h=0.34, x0=0.02, w=0.122, gap=0.022,
          fcs=[C_TINT, C_TINT, C_LIGHT, C_TINT2, C_TINT, C_TINT, C_MAIN],
          ecs=[C_MAIN] * 6 + [C_MAIN],
          tcs=[C_MAIN, C_MAIN, C_TEXT, C_AUX, C_MAIN, C_MAIN, C_WHITE])
    save(fig, 'fig6_1.png')


# ---------- 图6-2 设计到发布闭环 ----------
def fig6_2():
    fig, ax = new_fig(10, 4.2)
    card(ax, 0.34, 0.7, 0.32, 0.22, '设计配置', fc=C_TINT, ec=C_MAIN, tc=C_MAIN, fs=10)
    card(ax, 0.64, 0.42, 0.3, 0.22, '校验仿真', fc=C_TINT2, ec=C_AUX, tc=C_AUX, fs=10)
    card(ax, 0.06, 0.42, 0.3, 0.22, '发布准备', fc=C_TINT, ec=C_MAIN, tc=C_MAIN, fs=10)
    card(ax, 0.34, 0.12, 0.32, 0.22, '运行端装载运行包（只读）', fc=C_LIGHT, ec=C_MUTED, tc=C_TEXT, fs=9)
    arrow(ax, 0.5, 0.7, 0.62, 0.62, color=C_MAIN, lw=1.5)
    arrow(ax, 0.64, 0.42, 0.62, 0.36, color=C_AUX, lw=1.5)
    arrow(ax, 0.36, 0.42, 0.38, 0.34, color=C_MAIN, lw=1.5)
    arrow(ax, 0.34, 0.12, 0.32, 0.2, color=C_MUTED, lw=1.5)
    arrow(ax, 0.22, 0.42, 0.3, 0.64, color=C_MAIN, lw=1.5, rad=-0.2)
    save(fig, 'fig6_2.png')


# ---------- 图6-3 三态协作 ----------
def fig6_3():
    fig, ax = new_fig(10, 3.6)
    card(ax, 0.05, 0.42, 0.27, 0.4, '离线工程\n（核心构建路径）', fc=C_TINT, ec=C_MAIN, tc=C_MAIN, fs=9.5)
    card(ax, 0.37, 0.42, 0.27, 0.4, '联机调试\n（受控验证）', fc=C_TINT2, ec=C_AUX, tc=C_AUX, fs=9.5)
    card(ax, 0.69, 0.42, 0.26, 0.4, '现场运行\n（运行端执行）', fc=C_LIGHT, ec=C_MUTED, tc=C_TEXT, fs=9.5)
    arrow(ax, 0.32, 0.62, 0.37, 0.62, color=C_MAIN, lw=1.4)
    arrow(ax, 0.64, 0.62, 0.69, 0.62, color=C_AUX, lw=1.4)
    card(ax, 0.05, 0.06, 0.9, 0.24,
         '三者共享同一产品语义；具体通信 / 部署 / 同步由系统架构与需求裁决',
         fc=C_LIGHT, ec=C_MUTED, tc=C_TEXT, fs=9)
    save(fig, 'fig6_3.png')


# ---------- 图7-1 设计系统结构（分层） ----------
def fig7_1():
    fig, ax = new_fig(10, 5)
    layers = [('令牌 Tokens　颜色 / 字体 / 间距 / 圆角 / 边框 / 阴影 / 焦点 / 动效', C_TINT2),
              ('主题 Theme　把 token 映射为产品主题（浅色冻结）', C_TINT),
              ('基础原语 Primitives　按钮 / 输入 / 表格 / 面板 / 对话表面', C_TINT),
              ('复合模式 Patterns　导航 / 检查器 / 校验 / 诊断 / 长任务', C_TINT2)]
    for i, (t, c) in enumerate(layers):
        y = 0.8 - i * 0.16
        band(ax, 0.1, y, 0.8, 0.12, t, fc=c, ec=C_MAIN, tc=C_MAIN, fs=9, left_tag=f'L{i+1}')
    card(ax, 0.1, 0.08, 0.38, 0.12, '产品图标 / 工业图元（SVG 为视觉事实源）',
         fc=C_WHITE, ec=C_AUX, tc=C_AUX, fs=8.5, shadow=False)
    card(ax, 0.52, 0.08, 0.38, 0.12, '状态合成　TagState · AlarmState · InteractionState',
         fc=C_WHITE, ec=C_AUX, tc=C_AUX, fs=8.5, shadow=False)
    save(fig, 'fig7_1.png')


# ---------- 图7-2 信息架构（七工作区 / 23 页面） ----------
def fig7_2():
    fig, ax = new_fig(10, 5.6)
    ws = ['项目', '模型', '画面', '数据', '逻辑', '运行配置', '发布']
    pages = [3, 3, 4, 2, 4, 4, 3]
    for i, w in enumerate(ws):
        x = 0.04 + i * 0.132
        card(ax, x, 0.72, 0.116, 0.18, w, fc=C_TINT, ec=C_MAIN, tc=C_MAIN, fs=9, shadow=False)
        pill(ax, x, 0.52, 0.116, 0.1, f'页面 ×{pages[i]}', fc=C_TINT2, tc=C_AUX, fs=7.5)
    card(ax, 0.04, 0.1, 0.92, 0.26,
         '应用壳：一级工作区活动栏 → 资源树 → 编辑器页签（三层导航，面板可折叠/可调，不自由漂浮）'
         '\n23 个主页面为已冻结基线；页面是应用用例与状态投影，不拥有领域事实',
         fc=C_LIGHT, ec=C_MUTED, tc=C_TEXT, fs=9)
    save(fig, 'fig7_2.png')


# ---------- 图7-3 五大运行工作台 ----------
def fig7_3():
    fig, ax = new_fig(10, 3.6)
    desks = ['我的运行', '调度', '处置', '交接', '日志']
    for i, d in enumerate(desks):
        card(ax, 0.04 + i * 0.186, 0.46, 0.16, 0.3, d,
             fc=C_TINT, ec=C_MAIN, tc=C_MAIN, fs=9.5)
    card(ax, 0.04, 0.07, 0.92, 0.24,
         '运行工作台按当班岗位 / 责任组织（Duty · Role 仅驱动组织与可见性，不构成第二权限系统）',
         fc=C_LIGHT, ec=C_MUTED, tc=C_TEXT, fs=9)
    save(fig, 'fig7_3.png')


# ---------- 图7-4 关键界面线框 ----------
def fig7_4():
    fig, ax = new_fig(10, 5)
    def wire(x, y, t):
        card(ax, x, y, 0.27, 0.5, '', fc=C_WHITE, ec=C_LINE, tc=C_TEXT, fs=8, shadow=False, lw=1.2, radius=0.01)
        ax.text(x + 0.135, y + 0.45, t, ha='center', fontsize=8, color=C_MAIN, fontweight='bold', zorder=4)
        ax.add_patch(FancyBboxPatch((x + 0.02, y + 0.3), 0.1, 0.12,
                     boxstyle="round,pad=0,rounding_size=0.01", fc=C_TINT, ec=C_LINE, lw=1, zorder=4))
        ax.add_patch(FancyBboxPatch((x + 0.14, y + 0.3), 0.1, 0.12,
                     boxstyle="round,pad=0,rounding_size=0.01", fc=C_TINT2, ec=C_LINE, lw=1, zorder=4))
        ax.add_patch(FancyBboxPatch((x + 0.02, y + 0.1), 0.23, 0.16,
                     boxstyle="round,pad=0,rounding_size=0.01", fc=C_LIGHT, ec=C_LINE, lw=1, zorder=4))
    wire(0.04, 0.42, '设计端 · 工程')
    wire(0.37, 0.42, '运行端 · 监控')
    wire(0.70, 0.42, '运行工作台')
    card(ax, 0.04, 0.06, 0.92, 0.24,
         '界面示意（内部可视，线框级）：统一设计系统配色；状态多通道表达，不只用颜色区分',
         fc=C_LIGHT, ec=C_MUTED, tc=C_TEXT, fs=8.5)
    save(fig, 'fig7_4.png')


# ---------- 图8-1 行业覆盖三轴正交 ----------
def fig8_1():
    fig, ax = new_fig(10, 5)
    card(ax, 0.05, 0.56, 0.28, 0.34, '行业覆盖轴\n门类→细类→场景\n（GB/T 4754）',
         fc=C_TINT, ec=C_MAIN, tc=C_MAIN, fs=9)
    card(ax, 0.37, 0.56, 0.28, 0.34, '场景抽象轴\n平台参考 / 行业模式\n/ 项目实例',
         fc=C_TINT2, ec=C_AUX, tc=C_AUX, fs=9)
    card(ax, 0.69, 0.56, 0.28, 0.34, '资产轴\nKit / Template\n/ AssetPackage',
         fc=C_LIGHT, ec=C_MUTED, tc=C_TEXT, fs=9)
    card(ax, 0.05, 0.12, 0.94, 0.32,
         '三轴正交：行业层级、场景层级、资产层级相互独立；不因单行业扩 Core，差异归 Asset 与 Adapter',
         fc=C_LIGHT, ec=C_MUTED, tc=C_TEXT, fs=9.5)
    save(fig, 'fig8_1.png')


# ---------- 图8-2 行业场景能力映射（矩阵） ----------
def fig8_2():
    fig, ax = new_fig(11, 5)
    ax.set_xlim(0, 1); ax.set_ylim(0, 1); ax.axis('off')
    rows = ['煤矿', '水务', '港口']
    cols = ['运行中心', '调度', '处置', '交接', '资产复用']
    # 表头
    card(ax, 0.2, 0.84, 0.78, 0.1, '', fc=C_HEAD, ec=C_HEAD, tc=C_WHITE, shadow=False, radius=0.012)
    for j, c in enumerate(cols):
        ax.text(0.275 + j * 0.154, 0.89, c, fontsize=8.5, va='center', ha='center',
                color='white', fontweight='bold', zorder=4)
    dotcol = {'有': C_OK, '适配': C_AUX, '—': C_MUTED}
    for i, r in enumerate(rows):
        y = 0.8 - (i + 1) * 0.21
        card(ax, 0.02, y, 0.17, 0.19, r, fc=C_TINT, ec=C_MAIN, tc=C_MAIN, fs=9, shadow=False, radius=0.012)
        for j in range(5):
            val = '有' if (i + j) % 2 == 0 else '适配'
            card(ax, 0.2 + j * 0.154, y, 0.15, 0.19, '', fc=C_LIGHT, ec=C_LINE, tc=C_TEXT,
                 shadow=False, lw=1.0, radius=0.01)
            ax.scatter(0.2 + j * 0.154 + 0.075, y + 0.115, s=26, color=dotcol[val], zorder=5)
            ax.text(0.2 + j * 0.154 + 0.075, y + 0.07, val, fontsize=7.5, ha='center',
                    va='center', color=C_TEXT, zorder=5)
    # 图例
    ax.text(0.02, 0.06, '● 有　● 适配', fontsize=8, color=C_GRAY)
    save(fig, 'fig8_2.png')


# ---------- 图8-3 行业方案示意（煤矿，标注不越界） ----------
def fig8_3():
    fig, ax = new_fig(10, 5)
    card(ax, 0.3, 0.62, 0.4, 0.28, '煤矿运行中心方案', fc=C_TINT, ec=C_MAIN, tc=C_MAIN, fs=10.5)
    card(ax, 0.06, 0.24, 0.36, 0.28, 'Huayan 责任\n运行组织 / 调度 / 处置闭环',
         fc=C_WHITE, ec=C_MAIN, tc=C_TEXT, fs=8.5)
    card(ax, 0.58, 0.24, 0.36, 0.28, '不越界\n不接管安全 / 瓦斯 / 水害\n专业判断',
         fc=C_WHITE, ec=C_RISK, tc=C_RISK, fs=8.5)
    arrow(ax, 0.5, 0.62, 0.5, 0.52, color=C_MAIN, lw=1.5)
    arrow(ax, 0.36, 0.38, 0.24, 0.34, color=C_MAIN, lw=1.4)
    arrow(ax, 0.64, 0.38, 0.76, 0.34, color=C_RISK, lw=1.4)
    save(fig, 'fig8_3.png')


# ---------- 图9-1 演进逻辑 ----------
def fig9_1():
    fig, ax = new_fig(10, 5)
    steps = [('用户可实际使用的版本（垂直切片）', C_TINT, C_MAIN),
             ('真实使用结果 → 决定下一步', C_LIGHT, C_TEXT),
             ('反过度工程：只实现当前切片所需最薄 seam', C_TINT2, C_AUX),
             ('资产晋升：项目事实 → Kit/Template/Core', C_LIGHT, C_TEXT),
             ('Usage-Gated 演进：用真实使用决定路径', C_TINT, C_MAIN)]
    for i, (s, fc, tc) in enumerate(steps):
        y = 0.84 - i * 0.155
        pill(ax, 0.04, y + 0.035, 0.1, 0.08, f'{i+1}', fc=C_MAIN, tc=C_WHITE, fs=9)
        card(ax, 0.16, y, 0.8, 0.11, s, fc=fc, ec=C_LINE, tc=tc, fs=9, shadow=False, lw=1.0)
    save(fig, 'fig9_1.png')


# ---------- 图10-1 成功标准金字塔 ----------
def fig10_1():
    fig, ax = new_fig(9, 5.6)
    ax.set_xlim(0, 1); ax.set_ylim(0, 1); ax.axis('off')
    top = Polygon([(0.5, 0.92), (0.42, 0.76), (0.58, 0.76)], fc=C_MAIN, ec=C_MAIN)
    mid = Polygon([(0.42, 0.76), (0.58, 0.76), (0.66, 0.56), (0.34, 0.56)], fc=C_AUX, ec=C_AUX)
    bot = Polygon([(0.34, 0.56), (0.66, 0.56), (0.76, 0.36), (0.24, 0.36)], fc=C_TINT2, ec=C_AUX)
    ax.add_patch(top); ax.add_patch(mid); ax.add_patch(bot)
    ax.text(0.5, 0.84, '北极星', color='white', ha='center', fontsize=10, fontweight='bold')
    ax.text(0.5, 0.66, '驱动指标', color='white', ha='center', fontsize=10, fontweight='bold')
    ax.text(0.5, 0.46, '健康指标', ha='center', fontsize=10, fontweight='bold', color=C_MAIN)
    card(ax, 0.18, 0.06, 0.64, 0.2,
         '成功标准：场景可追踪到验收；业务可设计·校验·执行·解释；工程可重复构建运行诊断',
         fc=C_LIGHT, ec=C_MUTED, tc=C_TEXT, fs=8.5)
    save(fig, 'fig10_1.png')


# ---------- 图10-2 双维度设计验证 ----------
def fig10_2():
    fig, ax = new_fig(9, 5)
    ax.set_xlim(0, 1); ax.set_ylim(0, 1); ax.axis('off')
    card(ax, 0.4, 0.86, 0.52, 0.1, '工程可靠（真实 .hy / 保存重启 / 类型绑定 / 离线可用）',
         fc=C_HEAD, ec=C_HEAD, tc='white', fs=8.5, shadow=False, radius=0.012)
    card(ax, 0.02, 0.4, 0.34, 0.4, '体验吸引\n（真实 GUI / 视觉一致\n焦点反馈 / 状态正确）',
         fc=C_HEAD, ec=C_HEAD, tc='white', fs=8.5, shadow=False, radius=0.012)
    card(ax, 0.4, 0.4, 0.52, 0.4, '双维度均需真实人机验收\n单测 / 录屏 / Mock 不可替代',
         fc=C_TINT, ec=C_MAIN, tc=C_MAIN, fs=9.5)
    save(fig, 'fig10_2.png')


def main():
    for f in [fig1_1, fig1_2, fig1_3, fig2_1, fig2_2, fig3_1, fig4_1, fig4_2,
              fig4_3, fig4_4, fig5_1, fig6_1, fig6_2, fig6_3, fig7_1, fig7_2,
              fig7_3, fig7_4, fig8_1, fig8_2, fig8_3, fig9_1, fig10_1, fig10_2]:
        f()
    print('ALL_CHARTS_DONE', len(os.listdir(OUT)))


if __name__ == '__main__':
    main()

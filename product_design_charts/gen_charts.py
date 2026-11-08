# -*- coding: utf-8 -*-
"""生成 Huayan 产品设计文档所需的全部示意图（统一版式配色）。"""
import os
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
from matplotlib.patches import Rectangle, FancyArrowPatch, Polygon

plt.rcParams['font.sans-serif'] = ['Microsoft YaHei', 'SimHei', 'Arial']
plt.rcParams['axes.unicode_minus'] = False

OUT = r'F:/workspace/scada/workbuddy/huayan/product_design_charts'
os.makedirs(OUT, exist_ok=True)

C_MAIN = '#1F3A5F'
C_AUX = '#2E6E8E'
C_WARN = '#C8860D'
C_RISK = '#C0392B'
C_TEXT = '#1A1A1A'
C_GRAY = '#595959'
C_HEADBG = '#EEF2F6'
C_LINE = '#BFBFBF'
C_WHITE = '#FFFFFF'
C_LIGHT = '#F4F7FA'
C_LIGHT2 = '#E7EEF4'


def new_fig(w=9, h=5):
    fig, ax = plt.subplots(figsize=(w, h))
    ax.set_xlim(0, 1)
    ax.set_ylim(0, 1)
    ax.axis('off')
    return fig, ax


def box(ax, x, y, w, h, text, fc=C_WHITE, ec=C_MAIN, tc=C_TEXT, fs=11, bold=True):
    ax.add_patch(Rectangle((x, y), w, h, facecolor=fc, edgecolor=ec,
                           linewidth=1.4, zorder=2))
    ax.text(x + w / 2, y + h / 2, text, ha='center', va='center',
            fontsize=fs, color=tc, fontweight='bold' if bold else 'normal',
            zorder=3, wrap=True)


def arrow(ax, x1, y1, x2, y2, color=C_GRAY, label=None, lw=1.2):
    ax.add_patch(FancyArrowPatch((x1, y1), (x2, y2), arrowstyle='->',
                                 mutation_scale=12, color=color, linewidth=lw, zorder=1))
    if label:
        ax.text((x1 + x2) / 2, (y1 + y2) / 2 + 0.015, label, fontsize=8,
                color=C_GRAY, ha='center', va='center', zorder=4)


def save(fig, name):
    fig.savefig(os.path.join(OUT, name), dpi=150, bbox_inches='tight',
               facecolor='white')
    plt.close(fig)


def hchain(ax, labels, y=0.4, h=0.28, x0=0.02, w=0.12, gap=0.03, fc=C_LIGHT):
    n = len(labels)
    for i, l in enumerate(labels):
        x = x0 + i * (w + gap)
        box(ax, x, y, w, h, l, fc=fc, ec=C_MAIN)
        if i < n - 1:
            nx = x0 + (i + 1) * (w + gap)
            arrow(ax, x + w + 0.004, y + h / 2, nx - 0.004, y + h / 2)


# 图1-1 产品定位与差异化
def fig1_1():
    fig, ax = new_fig(10, 4)
    box(ax, 0.03, 0.55, 0.44, 0.35, '入场券（必要能力，非独占卖点）\n模型驱动 / 拖拽组态 / 边缘+中心\n开放 SDK / AI 辅助',
         fc=C_LIGHT2, ec=C_GRAY, tc=C_GRAY, fs=10)
    box(ax, 0.53, 0.55, 0.44, 0.35, '真差异（组合形成）\n含状态/命令/事件的工业模型\n可版本化运行语义\n设计端→发布→运行端共享模型\n专业系统接入 + 资产晋升',
         fc=C_LIGHT, ec=C_MAIN, tc=C_MAIN, fs=10)
    box(ax, 0.03, 0.12, 0.94, 0.28, 'Huayan：模型驱动的工业应用平台（≠ 传统监控组态 / SCADA-HMI）\n把专业系统的任务·建议·结果组织成完整用户应用，而非替代专业系统',
         fc=C_WHITE, ec=C_AUX, tc=C_TEXT, fs=10)
    save(fig, 'fig1_1.png')


# 图1-2 从场景到复用的主链
def fig1_2():
    fig, ax = new_fig(11, 2.6)
    hchain(ax, ['工业场景\n与需求', '统一工程\n模型', '设计配置', 'Runtime\n执行验证',
                '发布交付', '资产\n复用'], y=0.35, h=0.3, x0=0.02, w=0.13, gap=0.028)
    save(fig, 'fig1_2.png')


# 图1-3 场景五问与产品语义框架
def fig1_3():
    fig, ax = new_fig(10, 4.5)
    box(ax, 0.03, 0.62, 0.94, 0.3, '场景五问：谁·什么工业对象·何种状态/事件/操作·Huayan 承担什么·如何验证与沉淀',
         fc=C_LIGHT, ec=C_MAIN, tc=C_MAIN, fs=10)
    sems = ['工业对象', '状态', '命令', '事件', '能力符合性', '运行事实']
    for i, s in enumerate(sems):
        x = 0.03 + i * (0.15 + 0.005)
        box(ax, x, 0.3, 0.15, 0.22, s, fc=C_WHITE, ec=C_AUX, tc=C_AUX, fs=9)
    box(ax, 0.03, 0.04, 0.94, 0.2, '产品语义框架：以统一工程模型承载对象/状态/命令/事件，派生设计端配置与运行端投影',
         fc=C_LIGHT2, ec=C_GRAY, tc=C_GRAY, fs=9)
    save(fig, 'fig1_3.png')


# 图2-1 角色与利益相关方地图
def fig2_1():
    fig, ax = new_fig(10, 4.5)
    box(ax, 0.03, 0.6, 0.45, 0.32, '核心工程构建者\n工业应用工程师 / 自动化工程师\n项目交付工程师',
         fc=C_LIGHT, ec=C_MAIN, tc=C_MAIN, fs=10)
    box(ax, 0.52, 0.6, 0.45, 0.32, '扩展角色\n行业模板构建者 / 系统集成商\n现场调试 / 运行运维 / 验收质量 / 平台扩展开发者',
         fc=C_LIGHT2, ec=C_AUX, tc=C_AUX, fs=9)
    box(ax, 0.03, 0.12, 0.94, 0.38, '关键利益相关方：项目负责人 · 产品负责人 · 架构负责人 · 体验负责人 · 安全合规负责人 · 交付运维负责人 · 开源与生态伙伴',
         fc=C_WHITE, ec=C_GRAY, tc=C_TEXT, fs=10)
    save(fig, 'fig2_1.png')


# 图2-2 角色协作流转（六阶段）
def fig2_2():
    fig, ax = new_fig(11, 2.8)
    stages = ['场景与需求', '工程建模配置', '运行验证', '发布交付', '现场运行维护', '资产沉淀扩展']
    hchain(ax, stages, y=0.32, h=0.32, x0=0.02, w=0.14, gap=0.024, fc=C_LIGHT)
    save(fig, 'fig2_2.png')


# 图3-1 产品边界（圈层）
def fig3_1():
    fig, ax = new_fig(10, 5)
    # 外圈：产品范围（透明框，仅作边界）
    box(ax, 0.04, 0.10, 0.92, 0.82, '', fc='none', ec=C_GRAY)
    ax.text(0.5, 0.95, '我们做什么（Huayan 的产品范围）', ha='center',
            fontsize=10, color=C_MAIN, fontweight='bold')
    # 内圈：边界内（Huayan 承担）
    box(ax, 0.20, 0.42, 0.60, 0.40,
        '边界内（Huayan 承担）\n工程建模 · 业务逻辑编排 · 运行执行\n平台服务与适配 · 工程交付与复用',
        fc=C_LIGHT, ec=C_MAIN, tc=C_MAIN, fs=10)
    # 非目标（不做什么）
    box(ax, 0.06, 0.14, 0.42, 0.18,
        '非目标（不做什么）\n不内置替代控制安全 / 不做通用低代码 / 不无限内置协议',
        fc=C_WHITE, ec=C_WARN, tc=C_WARN, fs=8)
    # 外部系统（不替代，仅受控集成）
    box(ax, 0.52, 0.14, 0.42, 0.18,
        '外部系统（不替代，仅受控集成）\nPLC/DCS/SIS · MES/ERP · 云平台/外部 AI',
        fc=C_WHITE, ec=C_RISK, tc=C_RISK, fs=8)
    save(fig, 'fig3_1.png')


# 图4-1 总体架构（容器级）
def fig4_1():
    fig, ax = new_fig(10, 5.5)
    box(ax, 0.05, 0.62, 0.9, 0.3, '应用层：设计端 Designer · 运行端 Runtime（均由统一工程模型驱动）',
         fc=C_LIGHT, ec=C_MAIN, tc=C_MAIN, fs=10)
    box(ax, 0.05, 0.42, 0.9, 0.16, '能力引擎层（六类）：模型 / 界面组态 / 数据与绑定 / 业务逻辑 / 监测诊断 / 智能辅助',
         fc=C_LIGHT2, ec=C_AUX, tc=C_AUX, fs=9)
    box(ax, 0.05, 0.22, 0.9, 0.16, '架构内核（四类稳定规则/契约/不变量）：统一模型 · 工程与发布 · 运行执行 · 资产与元数据',
         fc=C_WHITE, ec=C_MAIN, tc=C_TEXT, fs=9)
    box(ax, 0.05, 0.04, 0.9, 0.14, '外部系统：协议设备 / 控制系统 / 业务系统 / 云平台（经适配边界接入）',
         fc=C_WHITE, ec=C_GRAY, tc=C_GRAY, fs=9)
    arrow(ax, 0.5, 0.62, 0.5, 0.58)
    arrow(ax, 0.5, 0.42, 0.5, 0.38)
    arrow(ax, 0.5, 0.22, 0.5, 0.18)
    save(fig, 'fig4_1.png')


# 图4-2 工程到运行的发布链
def fig4_2():
    fig, ax = new_fig(11, 2.8)
    hchain(ax, ['工程文档\nProjectDocument', '发布基线\nRelease Baseline', '运行快照\nRuntimeSnapshot',
                '运行包\nRuntimePackage', '运行端\nRuntime（只读装载）'],
            y=0.33, h=0.34, x0=0.02, w=0.17, gap=0.03, fc=C_LIGHT)
    save(fig, 'fig4_2.png')


# 图4-3 设计态与运行态
def fig4_3():
    fig, ax = new_fig(10, 4)
    box(ax, 0.05, 0.4, 0.4, 0.4, '设计态 Designer\n建模·配置·校验·仿真·发布准备',
         fc=C_LIGHT, ec=C_MAIN, tc=C_MAIN, fs=10)
    box(ax, 0.55, 0.4, 0.4, 0.4, '运行态 Runtime\n装载运行包·执行·状态·诊断·处置',
         fc=C_LIGHT2, ec=C_AUX, tc=C_AUX, fs=10)
    arrow(ax, 0.45, 0.6, 0.55, 0.6, color=C_MAIN, label='发布链（只读装载）')
    box(ax, 0.05, 0.05, 0.9, 0.25, '两态共享同一工程事实：不互相矛盾；运行端不回写工程事实，不制造第二事实源',
         fc=C_WHITE, ec=C_GRAY, tc=C_TEXT, fs=9)
    save(fig, 'fig4_3.png')


# 图4-4 统一工程模型与事实所有权
def fig4_4():
    fig, ax = new_fig(10, 4.5)
    box(ax, 0.03, 0.6, 0.3, 0.3, 'Huayan 自有\n(HuayanOwned)', fc=C_LIGHT, ec=C_MAIN, tc=C_MAIN, fs=9)
    box(ax, 0.36, 0.6, 0.3, 0.3, '外部权威\n(ExternalAuthoritative)', fc=C_WHITE, ec=C_AUX, tc=C_AUX, fs=9)
    box(ax, 0.69, 0.6, 0.28, 0.3, '只读投影\n(Projection)', fc=C_LIGHT2, ec=C_GRAY, tc=C_GRAY, fs=9)
    box(ax, 0.03, 0.15, 0.94, 0.3, '统一工程模型：以对象/状态/命令/事件语义承载；快照·交接包·日志·台账均为只读投影，不得作为第二事实源',
         fc=C_WHITE, ec=C_GRAY, tc=C_TEXT, fs=9)
    save(fig, 'fig4_4.png')


# 图5-1 能力成熟度矩阵（能力域 × 成熟度）
def fig5_1():
    fig, ax = new_fig(11, 6)
    domains = ['工程模型与契约', '设计端构建', '业务逻辑引擎', '运行端执行', '数据与事件',
               '平台服务', '外部适配集成', '资产与复用', '验证诊断质量', '发布部署交付']
    levels = ['目标', '骨架', '部分', '已验证', '可交付']
    colors = {'目标': C_LIGHT2, '骨架': C_LIGHT, '部分': '#DCE6F1', '已验证': '#BBD3E8', '可交付': C_MAIN}
    import numpy as np
    # 设计意图下的目标成熟度（示意：大部分为部分/骨架/目标）
    status = ['部分', '部分', '目标', '部分', '部分', '骨架', '骨架', '目标', '部分', '骨架']
    ax.set_xlim(0, 1); ax.set_ylim(0, 1); ax.axis('off')
    # header
    ax.add_patch(Rectangle((0.32, 0.92), 0.66, 0.06, fc=C_HEADBG, ec=C_LINE))
    ax.text(0.33, 0.95, '能力域（含设计意图下的目标成熟度）', fontsize=9, va='center', color=C_MAIN, fontweight='bold')
    for r, d in enumerate(domains):
        y = 0.9 - (r + 1) * 0.082
        ax.add_patch(Rectangle((0.02, y), 0.3, 0.078, fc=C_WHITE, ec=C_LINE))
        ax.text(0.04, y + 0.039, d, fontsize=8.5, va='center', color=C_TEXT)
        st = status[r]
        ax.add_patch(Rectangle((0.34, y), 0.62, 0.078, fc=colors[st], ec=C_LINE))
        ax.text(0.35, y + 0.039, st, fontsize=8.5, va='center', color=C_TEXT, fontweight='bold')
    note = '说明：成熟度按"目标/骨架/部分/已验证/可交付"分级；本图为设计意图视角，具体当前实现以能力地图与发布证据为准。'
    ax.text(0.02, 0.02, note, fontsize=7.5, color=C_GRAY)
    save(fig, 'fig5_1.png')


# 图6-1 端到端价值流（七阶段）
def fig6_1():
    fig, ax = new_fig(11, 2.8)
    hchain(ax, ['场景定义', '需求与验收', '工程构建', '运行验证', '发布交付', '现场运行', '资产复用'],
            y=0.33, h=0.34, x0=0.02, w=0.125, gap=0.022, fc=C_LIGHT)
    save(fig, 'fig6_1.png')


# 图6-2 设计到发布闭环
def fig6_2():
    fig, ax = new_fig(10, 4)
    box(ax, 0.3, 0.62, 0.4, 0.26, '设计配置', fc=C_LIGHT, ec=C_MAIN, tc=C_MAIN, fs=10)
    box(ax, 0.62, 0.35, 0.32, 0.24, '校验仿真', fc=C_LIGHT2, ec=C_AUX, tc=C_AUX, fs=10)
    box(ax, 0.06, 0.35, 0.32, 0.24, '发布准备', fc=C_LIGHT, ec=C_MAIN, tc=C_MAIN, fs=10)
    box(ax, 0.3, 0.08, 0.4, 0.24, '运行端装载运行包（只读）', fc=C_WHITE, ec=C_GRAY, tc=C_TEXT, fs=9)
    arrow(ax, 0.5, 0.62, 0.5, 0.59)
    arrow(ax, 0.62, 0.47, 0.6, 0.41)
    arrow(ax, 0.38, 0.41, 0.4, 0.35)
    arrow(ax, 0.26, 0.2, 0.28, 0.33)
    arrow(ax, 0.22, 0.47, 0.3, 0.6)
    save(fig, 'fig6_2.png')


# 图6-3 三态协作
def fig6_3():
    fig, ax = new_fig(10, 3.4)
    box(ax, 0.05, 0.4, 0.27, 0.4, '离线工程\n（核心构建路径）', fc=C_LIGHT, ec=C_MAIN, tc=C_MAIN, fs=9)
    box(ax, 0.37, 0.4, 0.27, 0.4, '联机调试\n（受控验证）', fc=C_LIGHT2, ec=C_AUX, tc=C_AUX, fs=9)
    box(ax, 0.69, 0.4, 0.26, 0.4, '现场运行\n（运行端执行）', fc=C_WHITE, ec=C_GRAY, tc=C_TEXT, fs=9)
    arrow(ax, 0.32, 0.6, 0.37, 0.6, color=C_MAIN)
    arrow(ax, 0.64, 0.6, 0.69, 0.6, color=C_AUX)
    box(ax, 0.05, 0.04, 0.9, 0.22, '三者共享同一产品语义；具体通信/部署/同步由系统架构与需求裁决',
         fc=C_WHITE, ec=C_GRAY, tc=C_TEXT, fs=9)
    save(fig, 'fig6_3.png')


# 图7-1 设计系统结构（分层）
def fig7_1():
    fig, ax = new_fig(10, 5)
    layers = [('令牌 Tokens（颜色/字体/间距/圆角…）', C_LIGHT2),
              ('主题 Theme（浅色冻结）', C_LIGHT),
              ('基础原语 Primitives（按钮/输入/表格/面板…）', C_LIGHT),
              ('复合模式 Patterns（导航/检查器/校验/诊断…）', C_LIGHT2)]
    for i, (t, c) in enumerate(layers):
        y = 0.78 - i * 0.17
        box(ax, 0.1, y, 0.8, 0.13, t, fc=c, ec=C_MAIN, tc=C_MAIN, fs=9.5)
    box(ax, 0.1, 0.06, 0.38, 0.12, '产品图标 / 工业图元（SVG 为视觉事实源）', fc=C_WHITE, ec=C_AUX, tc=C_AUX, fs=8.5)
    box(ax, 0.52, 0.06, 0.38, 0.12, '状态合成：TagState·AlarmState·InteractionState', fc=C_WHITE, ec=C_AUX, tc=C_AUX, fs=8.5)
    save(fig, 'fig7_1.png')


# 图7-2 信息架构（七工作区/23页面）
def fig7_2():
    fig, ax = new_fig(10, 5.5)
    ws = ['项目', '模型', '画面', '数据', '逻辑', '运行配置', '发布']
    for i, w in enumerate(ws):
        x = 0.03 + i * 0.14
        box(ax, x, 0.7, 0.12, 0.18, w, fc=C_LIGHT, ec=C_MAIN, tc=C_MAIN, fs=9)
        box(ax, x, 0.45, 0.12, 0.18, '页面\n×' + str([3, 3, 4, 2, 4, 4, 3][i]), fc=C_WHITE, ec=C_AUX, tc=C_AUX, fs=8)
    box(ax, 0.03, 0.1, 0.94, 0.22, '应用壳：一级工作区活动栏 → 资源树 → 编辑器页签（三层导航）；23 个主页面为已冻结基线',
         fc=C_WHITE, ec=C_GRAY, tc=C_TEXT, fs=9)
    save(fig, 'fig7_2.png')


# 图7-3 五大运行工作台
def fig7_3():
    fig, ax = new_fig(10, 3.6)
    desks = ['我的运行', '调度', '处置', '交接', '日志']
    x0 = 0.03
    for i, d in enumerate(desks):
        box(ax, x0 + i * 0.19, 0.45, 0.16, 0.3, d, fc=C_LIGHT, ec=C_MAIN, tc=C_MAIN, fs=9.5)
    box(ax, 0.03, 0.06, 0.94, 0.22, '运行工作台按当班岗位/责任组织（Duty·Role 仅驱动组织与可见性，不构成第二权限系统）',
         fc=C_WHITE, ec=C_GRAY, tc=C_TEXT, fs=9)
    save(fig, 'fig7_3.png')


# 图7-4 关键界面线框（简化）
def fig7_4():
    fig, ax = new_fig(10, 5)
    # 三个简化线框
    def wire(x, y, t):
        ax.add_patch(Rectangle((x, y), 0.28, 0.5, fc=C_WHITE, ec=C_LINE, lw=1))
        ax.text(x + 0.14, y + 0.45, t, ha='center', fontsize=8, color=C_MAIN, fontweight='bold')
        ax.add_patch(Rectangle((x + 0.02, y + 0.3), 0.1, 0.14, fc=C_LIGHT, ec=C_LINE))
        ax.add_patch(Rectangle((x + 0.14, y + 0.3), 0.1, 0.14, fc=C_LIGHT2, ec=C_LINE))
        ax.add_patch(Rectangle((x + 0.02, y + 0.1), 0.24, 0.16, fc=C_WHITE, ec=C_LINE))
    wire(0.03, 0.4, '设计端：工程')
    wire(0.36, 0.4, '运行端：监控')
    wire(0.69, 0.4, '运行工作台')
    box(ax, 0.03, 0.04, 0.94, 0.22, '界面示意（内部可视，线框级）：统一设计系统配色；状态多通道表达，不只用颜色',
         fc=C_WHITE, ec=C_GRAY, tc=C_TEXT, fs=8.5)
    save(fig, 'fig7_4.png')


# 图8-1 行业覆盖三轴正交
def fig8_1():
    fig, ax = new_fig(10, 5)
    # 三条正交轴（用三个框表示正交）
    box(ax, 0.05, 0.55, 0.28, 0.35, '行业覆盖轴\n门类→细类→场景\n（GB/T 4754）', fc=C_LIGHT, ec=C_MAIN, tc=C_MAIN, fs=9)
    box(ax, 0.37, 0.55, 0.28, 0.35, '场景抽象轴\n平台参考/行业模式\n/项目实例', fc=C_LIGHT2, ec=C_AUX, tc=C_AUX, fs=9)
    box(ax, 0.69, 0.55, 0.28, 0.35, '资产轴\nKit/Template\n/AssetPackage', fc=C_WHITE, ec=C_GRAY, tc=C_TEXT, fs=9)
    box(ax, 0.05, 0.1, 0.94, 0.3, '三轴正交：行业层级、场景层级、资产层级相互独立；不因单行业扩 Core，差异归 Asset 与 Adapter',
         fc=C_WHITE, ec=C_GRAY, tc=C_TEXT, fs=9)
    save(fig, 'fig8_1.png')


# 图8-2 行业场景能力映射（示意矩阵）
def fig8_2():
    fig, ax = new_fig(11, 5)
    ax.set_xlim(0, 1); ax.set_ylim(0, 1); ax.axis('off')
    rows = ['煤矿', '水务', '港口']
    cols = ['运行中心', '调度', '处置', '交接', '资产复用']
    ax.add_patch(Rectangle((0.2, 0.85), 0.78, 0.08, fc=C_HEADBG, ec=C_LINE))
    for j, c in enumerate(cols):
        ax.text(0.22 + j * 0.155, 0.89, c, fontsize=8.5, va='center', color=C_MAIN, fontweight='bold')
    for i, r in enumerate(rows):
        y = 0.82 - (i + 1) * 0.2
        ax.add_patch(Rectangle((0.02, y), 0.17, 0.18, fc=C_LIGHT, ec=C_LINE))
        ax.text(0.1, y + 0.09, r, fontsize=9, va='center', ha='center', color=C_MAIN, fontweight='bold')
        for j in range(5):
            ax.add_patch(Rectangle((0.2 + j * 0.155, y), 0.155, 0.18, fc=C_LIGHT2, ec=C_LINE))
            ax.text(0.2 + j * 0.155 + 0.077, y + 0.09, '有' if (i + j) % 2 == 0 else '适配',
                    fontsize=8, va='center', ha='center', color=C_AUX)
    save(fig, 'fig8_2.png')


# 图8-3 行业方案示意（煤矿示例，标注不越界）
def fig8_3():
    fig, ax = new_fig(10, 5)
    box(ax, 0.3, 0.6, 0.4, 0.28, '煤矿运行中心方案', fc=C_LIGHT, ec=C_MAIN, tc=C_MAIN, fs=10)
    box(ax, 0.08, 0.25, 0.34, 0.26, 'Huayan 责任\n运行组织/调度/处置闭环', fc=C_WHITE, ec=C_MAIN, tc=C_TEXT, fs=8.5)
    box(ax, 0.58, 0.25, 0.34, 0.26, '不越界\n不接管安全/瓦斯/水害\n专业判断', fc=C_WHITE, ec=C_RISK, tc=C_RISK, fs=8.5)
    arrow(ax, 0.5, 0.6, 0.5, 0.51)
    arrow(ax, 0.34, 0.4, 0.25, 0.38, color=C_MAIN)
    arrow(ax, 0.66, 0.4, 0.75, 0.38, color=C_RISK)
    save(fig, 'fig8_3.png')


# 图9-1 演进逻辑（垂直切片 + 使用门槛）
def fig9_1():
    fig, ax = new_fig(10, 5)
    steps = ['用户可实际使用的版本（垂直切片）', '真实使用结果 → 下一步', '反过度工程：只实现当前切片所需最薄 seam',
             '资产晋升：项目事实 → Kit/Template/Core', 'Usage-Gated 演进：用真实使用决定路径']
    for i, s in enumerate(steps):
        y = 0.82 - i * 0.15
        box(ax, 0.1, y, 0.8, 0.11, s, fc=C_LIGHT if i % 2 == 0 else C_LIGHT2, ec=C_MAIN, tc=C_TEXT, fs=9)
    save(fig, 'fig9_1.png')


# 图10-1 成功标准金字塔
def fig10_1():
    fig, ax = new_fig(9, 5.5)
    ax.set_xlim(0, 1); ax.set_ylim(0, 1); ax.axis('off')
    # 三层金字塔
    top = Polygon([(0.5, 0.9), (0.4, 0.72), (0.6, 0.72)], fc=C_MAIN, ec=C_MAIN)
    mid = Polygon([(0.4, 0.72), (0.6, 0.72), (0.68, 0.5), (0.32, 0.5)], fc=C_AUX, ec=C_AUX)
    bot = Polygon([(0.32, 0.5), (0.68, 0.5), (0.78, 0.28), (0.22, 0.28)], fc=C_LIGHT2, ec=C_AUX)
    ax.add_patch(top); ax.add_patch(mid); ax.add_patch(bot)
    ax.text(0.5, 0.82, '北极星', color='white', ha='center', fontsize=9, fontweight='bold')
    ax.text(0.5, 0.62, '驱动指标', color='white', ha='center', fontsize=9, fontweight='bold')
    ax.text(0.5, 0.4, '健康指标', ha='center', fontsize=9, fontweight='bold')
    box(ax, 0.2, 0.06, 0.6, 0.16, '产品成功标准：场景可追踪到验收；业务可设计·校验·执行·解释；工程可重复构建运行诊断',
         fc=C_WHITE, ec=C_GRAY, tc=C_TEXT, fs=8.5)
    save(fig, 'fig10_1.png')


# 图10-2 双维度设计验证（矩阵）
def fig10_2():
    fig, ax = new_fig(9, 5)
    ax.set_xlim(0, 1); ax.set_ylim(0, 1); ax.axis('off')
    box(ax, 0.4, 0.86, 0.5, 0.1, '工程可靠（真实 .hy / 保存重启 / 类型绑定 / 离线可用）', fc=C_HEADBG, ec=C_LINE, tc=C_MAIN, fs=8.5)
    box(ax, 0.02, 0.4, 0.32, 0.4, '体验吸引\n（真实 GUI / 视觉一致 /\n焦点反馈 / 状态正确）', fc=C_HEADBG, ec=C_LINE, tc=C_MAIN, fs=8.5)
    box(ax, 0.4, 0.4, 0.5, 0.4, '双维度均需真实人机验收\n单测 / 录屏 / Mock 不可替代', fc=C_LIGHT, ec=C_MAIN, tc=C_TEXT, fs=9)
    save(fig, 'fig10_2.png')


def main():
    fig1_1(); fig1_2(); fig1_3()
    fig2_1(); fig2_2()
    fig3_1()
    fig4_1(); fig4_2(); fig4_3(); fig4_4()
    fig5_1()
    fig6_1(); fig6_2(); fig6_3()
    fig7_1(); fig7_2(); fig7_3(); fig7_4()
    fig8_1(); fig8_2(); fig8_3()
    fig9_1()
    fig10_1(); fig10_2()
    print('ALL_CHARTS_DONE', os.listdir(OUT))


if __name__ == '__main__':
    main()

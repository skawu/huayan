# 行业业务方案文档统一性审查报�?
审查�? AI Agent
审查时间: 2026-05-30
审查范围: `docs/01-product/industry-plans/` 全部 12 个行业业务方案文�?
---

## 总体结果

| 维度 | 结果 |
|------|------|
| 文档总数 | 12/12 |
| 完全合格（无实质性问题） | 1/12（water-biz-plan.md�?|
| 存在格式/结构问题 | 11/12 |
| 存在数据对齐问题 | 3/12 |
| 存在交叉引用断裂 | 8/12 |

---

## 逐文档审�?
### coal-mining-biz-plan.md（P0 参考标准）

- **9章节完整�?*: PASS �?章节结构完整（一~�?十主流厂商生�?关联），符合参考模�?- **术语一致�?*: PASS �?"告警体系""通信架构""控制逻辑"等术语标�?- **格式一致�?*: PASS �?中文章节编号（一、二）、标�?header 格式、关联段、表格风格均符合规范
- **数据对齐**: PASS �?�?`examples/projects/industry/coal-mining/README.md` 数据一致（原煤产量47.8亿吨、P0、B06�?- **交叉引用**: FAIL �?末尾链接 `docs/01-product/industry-plans/README.md` 指向的文件不存在（路径断裂）
- **总体评价**: OKAY（参考标准，轻微交叉引用问题�?
---

### steel-biz-plan.md（P1�?
- **9章节完整�?*: FAIL �?使用阿拉伯数字编号（1. 2. 3.…），与参考模板的中文编号（一、二、三…）不统一；缺�?关联"段；多出"附录：安全与环保"章节
- **术语一致�?*: PASS �?行业内术语一�?- **格式一致�?*: FAIL �?header 行使�?inline 格式（`> 行业分类：…`），与参考模板的 Status/Language/Maintainer/Last updated 四行格式不同；章节编号阿拉伯数字而非中文
- **数据对齐**: PASS �?�?`examples/projects/industry/steel/README.md` 数据一致（粗钢10亿吨、C31、P1�?- **交叉引用**: N/A �?�?关联"�?- **总体评价**: 问题 �?章节编号体系、header 格式、尾部结构均偏离参考模�?
---

### power-grid-biz-plan.md（P1�?
- **9章节完整�?*: FAIL �?使用阿拉伯数字编号（1. 2. 3.…），非中文编号；缺�?主流厂商生�?独立章节（在1.6中内嵌）
- **术语一致�?*: PASS
- **格式一致�?*: FAIL �?header 含额�?`> 数据来源: …` 行，与参考模板四行格式不一致；章节编号为阿拉伯数字
- **数据对齐**: PASS �?�?`examples/projects/industry/power-grid/README.md` 一致（P1、D44�?3.5亿千瓦）
- **交叉引用**: PASS �?引用 `examples/projects/industry/README.md` 路径有效
- **总体评价**: 问题 �?编号体系�?header 格式偏离参考模�?
---

### chemical-biz-plan.md（P2�?
- **9章节完整�?*: FAIL �?**完全偏离** 9 章节模板。章节名称完全不同：2=典型工艺链与生产流程�?=自动化与控制体系�?=ISA-88 批次控制方案�?=安全仪表系统 SIS�?=串级 PID 温度控制策略�?=DCS/OPC UA 集成架构�?=GB/T 50493 GDS�?=间歇反应全流程与 Huayan 场景映射。无独立的设备清单、数据采集、控制逻辑、通信架构、页面设计、告警体系章节——这些内容散落在各章节中
- **术语一致�?*: PASS �?化工专业术语准确
- **格式一致�?*: FAIL �?使用阿拉伯数字编号；header 格式�?`> 方案类型：行业业务方案` �?`> 维护人：AI Agent`，与参考模板不�?- **数据对齐**: PASS �?�?`examples/projects/industry/chemical/README.md` 数据一致（P2、C26、化工园区列表）
- **交叉引用**: PASS �?引用 `examples/projects/industry/README.md` 路径有效
- **总体评价**: 问题 �?章节结构完全不同于参考模板，�?12 个文档中偏离最严重的一�?
---

### water-biz-plan.md（P2�?
- **9章节完整�?*: PASS �?章节结构完整（一~�?十主流厂商生�?关联），精确符合参考模�?- **术语一致�?*: PASS
- **格式一致�?*: PASS �?中文章节编号、标�?header 格式、关联段均与参考模板一�?- **数据对齐**: FAIL �?`examples/projects/industry/water/README.md` 提到中国水务行业 "�?,000座自来水厂与污水处理�?；biz-plan 则为 "�?,000座城镇自来水厂和�?,000座城镇污水处理厂"（合�?,000），数据不一�?- **交叉引用**: FAIL �?末尾链接 `docs/01-product/industry-plans/README.md` 指向的文件不存在
- **总体评价**: OKAY（数据对�?1 处不匹配，交叉引用断裂）

---

### transportation-biz-plan.md（P2�?
- **9章节完整�?*: PASS �?9 章节结构（一~�?关联），仅有 1 个场景编号（TT-01），无独立主流厂商生态章�?- **术语一致�?*: PASS
- **格式一致�?*: PASS �?中文章节编号、标�?header 格式
- **数据对齐**: PASS �?�?`examples/projects/industry/transportation/README.md` 数据一致（隧道超过25,000座�?8,000km、P2、G54�?- **交叉引用**: FAIL �?末尾链接 `docs/01-product/industry-plans/README.md` 指向的文件不存在
- **总体评价**: OKAY（交叉引用断裂）

---

### discrete-manufacturing-biz-plan.md（P2�?
- **9章节完整�?*: PASS �?9 章节结构（一~�?关联），无独立主流厂商生态章�?- **术语一致�?*: PASS
- **格式一致�?*: PASS �?中文章节编号、标�?header 格式
- **数据对齐**: FAIL �?biz-plan 声明优先�?P2�?.1 节），但 `examples/projects/industry/README.md` 将其列为 P1。此优先级不匹配需确认
- **交叉引用**: FAIL �?末尾链接 `docs/01-product/industry-plans/README.md` 指向的文件不存在
- **总体评价**: 问题 �?优先级声明与 source README 不一�?
---

### oil-gas-biz-plan.md（P2�?
- **9章节完整�?*: PASS �?9 章节结构（一~�?关联），主流厂商�?1.4 内嵌
- **术语一致�?*: PASS
- **格式一致�?*: PASS �?中文章节编号、标�?header 格式
- **数据对齐**: FAIL �?biz-plan 声明优先�?P2�?.1 节），但 `examples/projects/industry/README.md` 将其列为 P1。此优先级不匹配需确认
- **交叉引用**: FAIL �?末尾链接 `docs/01-product/industry-plans/README.md` 指向的文件不存在
- **总体评价**: 问题 �?优先级声明与 source README 不一�?
---

### pharma-biz-plan.md（P1�?
- **9章节完整�?*: PASS �?9 章节结构（一~�?关联），主流厂商�?1.4 内嵌
- **术语一致�?*: PASS
- **格式一致�?*: PASS �?中文章节编号、标�?header 格式
- **数据对齐**: PASS �?P1 声明�?�?P3 深化�?P1"），�?biz-plan 元数据一�?- **交叉引用**: FAIL �?末尾链接 `docs/01-product/industry-plans/README.md` 指向的文件不存在
- **总体评价**: OKAY（交叉引用断裂）

---

### food-beverage-biz-plan.md（P1�?
- **9章节完整�?*: PASS �?9 章节结构（一~�?关联），主流厂商�?1.4 内嵌
- **术语一致�?*: PASS
- **格式一致�?*: PASS �?中文章节编号、标�?header 格式
- **数据对齐**: PASS �?P1 声明�?�?P3 深化�?P1"），�?biz-plan 元数据一�?- **交叉引用**: FAIL �?末尾链接 `docs/01-product/industry-plans/README.md` 指向的文件不存在
- **总体评价**: OKAY（交叉引用断裂）

---

### cement-biz-plan.md（P1�?
- **9章节完整�?*: PASS �?9 章节结构（一~�?关联），主流厂商�?1.4 内嵌
- **术语一致�?*: PASS
- **格式一致�?*: PASS �?中文章节编号、标�?header 格式
- **数据对齐**: PASS �?P1 声明�?�?P3 深化�?P1"），�?biz-plan 元数据一�?- **交叉引用**: FAIL �?末尾链接 `docs/01-product/industry-plans/README.md` 指向的文件不存在
- **总体评价**: OKAY（交叉引用断裂）

---

### non-ferrous-biz-plan.md（P1�?
- **9章节完整�?*: PASS �?9 章节结构（一~�?关联），主流厂商�?1.4 内嵌
- **术语一致�?*: PASS
- **格式一致�?*: PASS �?中文章节编号、标�?header 格式
- **数据对齐**: PASS �?P1 声明�?�?P3 深化�?P1"），�?biz-plan 元数据一�?- **交叉引用**: FAIL �?末尾链接 `docs/01-product/industry-plans/README.md` 指向的文件不存在
- **总体评价**: OKAY（交叉引用断裂）

---

## 交叉问题汇�?
### 1. 章节编号体系不统一（影�?3/12 文档�?
| 编号体系 | 文档 |
|----------|------|
| 中文（一、二、三…） | coal-mining, water, transportation, discrete-manufacturing, oil-gas, pharma, food-beverage, cement, non-ferrous |
| 阿拉伯（1. 2. 3.…） | steel, power-grid, chemical |

**建议**：统一为中文编号（一~九），与参考模板对齐�?
### 2. Header 格式不统一（影�?3/12 文档�?
| Header 格式 | 文档 |
|-------------|------|
| 标准四行（Status/Language/Maintainer/Last updated�?| coal-mining, water, transportation, discrete-manufacturing, oil-gas, pharma, food-beverage, cement, non-ferrous |
| inline 格式（行业分类：�?优先级：…） | steel, chemical |
| 含额外数据来源行 | power-grid |

**建议**：统一为参考模板的 Status/Language/Maintainer/Last updated 四行格式�?
### 3. 章节结构偏离（影�?1/12 文档�?
chemical-biz-plan.md 完全改变�?9 章节结构。虽然其内容质量高（涵盖 ISA-88、SIS、GDS 等化工特色内容），但章节标题与所有其他文档完全不同�?
**建议**：考虑�?chemical 拆分为：行业概述+业务场景 �?设备清单 �?数据采集 �?控制逻辑（ISA-88/SIS/Cascade PID）→ 告警体系 �?通信架构 �?页面设计 �?标准引用，以对齐 9 章节模板；或�?chemical 作为特殊案例单独声明大纲差异�?
### 4. "主流厂商生�?章节位置不一�?
- **独立章节**：coal-mining（十）、water（十�?- **内嵌在行业概述中**：其�?10 个文档（1.4/1.5/1.6 节）

**建议**：统一为独立章�?十、主流厂商生�?或统一内嵌�?
### 5. 数据对齐问题（影�?3/12 文档�?
| 文档 | 问题 |
|------|------|
| water-biz-plan.md | 水厂/污水厂合计数量：biz-plan �?4,000+5,000=9,000 座，source README 说约 6,000 �?|
| discrete-manufacturing-biz-plan.md | 优先�?P2 vs source README 中的 P1 |
| oil-gas-biz-plan.md | 优先�?P2 vs source README 中的 P1 |

### 6. 交叉引用断裂（影�?8/12 文档�?
8 个文档的"关联"段引用了 `docs/01-product/industry-plans/README.md`，但该文�?*不存�?*。受影响文档�?- coal-mining, water, transportation, discrete-manufacturing, oil-gas, pharma, food-beverage, cement, non-ferrous

相比之下，power-grid �?chemical 的引用指�?`examples/projects/industry/README.md`（有效），steel 无关联段�?
**建议**：创�?`docs/01-product/industry-plans/README.md` 作为行业模板索引，或者将所有引用修正为指向 `examples/projects/industry/README.md`�?
### 7. 告警级别术语不统一

各文档使用不同的告警分级术语�?
| 文档 | 术语 |
|------|------|
| coal-mining | 预警�?告警�?断电值（AQ 1029 专用�?|
| steel | 预警/告警/紧急（ISA-18.2�?|
| power-grid | 预警/告警 + 紧�?警告/事件（三级混用） |
| water | 紧�?告警/预警/提示（ISA-18.2 四层�?|
| transportation | 紧�?告警/预警/提示 |
| discrete-manufacturing | 预警/告警/紧急（三级�?|
| oil-gas | 紧�?告警/预警/提示 |
| pharma | 紧�?行动�?警戒�?信息提示 |
| food-beverage | 紧�?高级/中级/低级 |
| cement | LL/L/H/HH 四级 |
| non-ferrous | 四级告警（LL/L/H/HH�?|

**建议**：统一告警分级术语体系，至少在同一批次文档中保持一致。推荐采�?ISA-18.2 四层模型（紧�?告警/预警/提示）�?
---

## 统计数据

| 检查项 | 通过�?| 失败�?|
|--------|--------|--------|
| 9章节完整�?| 9/12 | 3（steel, power-grid, chemical�?|
| 术语一致�?| 10/12 | 2（告警级别术语不统一、格式术语不统一�?|
| 格式一致�?| 9/12 | 3（steel, power-grid, chemical�?|
| 数据对齐 | 9/12 | 3（water, discrete-manufacturing, oil-gas�?|
| 交叉引用有效�?| 3/12 | 9�?个断�?+ steel无关联段�?|

---

## 优先级修复建�?
| 优先�?| 问题 | 建议 |
|--------|------|------|
| **P0** | `docs/01-product/industry-plans/README.md` 文件缺失�?个文档链接断�?| 创建文件或修正引用路�?|
| **P1** | chemical-biz-plan.md 章节结构与参考模板严重偏�?| 重构章节或声明为特殊大纲 |
| **P1** | 章节编号体系不统一（中�?vs 阿拉伯） | 统一为中文编�?|
| **P1** | Header 格式不统一（steel, power-grid, chemical�?| 统一为四行标准格�?|
| **P2** | 数据对齐（water 数量、discrete/oil-gas 优先级） | 核实并修�?|
| **P2** | 告警级别术语不一�?| 统一术语体系 |
| **P3** | 主流厂商生态章节位置不统一 | 统一位置 |
| **P3** | steel 缺少"关联"�?| 补充关联�?|

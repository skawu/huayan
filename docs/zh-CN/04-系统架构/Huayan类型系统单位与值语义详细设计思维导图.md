---
doc_id: HY-ARCH-MAP-TYPE-001
title: Huayan 类型系统、单位与值语义详细设计思维导图
locale: zh-CN
document_type: model-type-value-semantics-map
source_role: canonical
normative_level: informative
generation_mode: manual
lifecycle_code: in-review
lifecycle: 评审中
implementation_scope: target
document_revision: "0.3"
product_baseline: all
owner: architecture-owner
reviewers: [product-owner, software-design-owner, qa-owner]
approver: project-owner
approved_on: null
effective_on: null
last_reviewed: 2026-07-31
review_due: 2027-01-31
classification: internal
retention_class: product-lifecycle
source_doc_id: HY-ARCH-MODEL-TYPE-001
source_commit: null
supersedes: []
trace_links: ["#1173", "#1171", "#1169"]
generated_from: null
---

# Huayan 类型系统、单位与值语义详细设计思维导图

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-ARCH-MAP-TYPE-001 | 0.3 | 评审中 | Huayan 全生命周期 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 架构负责人 | 项目负责人 | 待批准 | 2026-07-31 |
<!-- DOC-CONTROL:END -->

## 目的

以可导入思维导图工具的 Markdown 层级结构，展示《Huayan 类型系统、单位与值语义详细设计》0.3 的核心语义、边界、不变量和 D3～D9 接口。

## 适用范围

本文与规范性正文保持相同版本、相同七个一级结构和相同术语，不独立新增语义。发生歧义时以规范性正文为准。

## 思维导图

```markdown
# Huayan 类型系统、单位与值语义详细设计

- 设计目标与语义框架
  - 基本语义角色
    - 值类型 Value Type
    - 值 Value
    - 值约束 Value Constraint
    - 值事实 Value Fact
    - 值表示 Value Representation
    - 值类型约束合法结构和语义
    - 值事实包含存在状态、载荷、时间、质量和来源
  - 统一使用范围
    - 属性
    - 命令参数和结果
    - 事件载荷
    - 表达式
    - 数据连接
  - 值语义所有权
    - 值类型定义拥有类型身份、结构和固有约束
    - 对象成员定义拥有上下文约束
    - 工程实例拥有配置值
    - Runtime 拥有当前值事实
    - 数据连接拥有外部映射和转换
  - 名义类型原则
    - 类型身份决定语义
    - 结构相同不等于同一类型
    - 结构兼容只支持显式转换或适配
  - 禁止无类型逃逸
    - 有效模型禁止无约束 Any
    - 草稿或导入值必须标记待映射

- 值类型体系
  - 内置基础类型
    - Boolean
    - Integer
      - 精确整数
      - 不绑定机器位宽
    - Decimal
      - 精确十进制
    - Real
      - 近似实数
    - String
    - Binary
    - Instant
    - LocalDate
    - LocalTime
    - LocalDateTime
    - Duration
    - Reference
  - 语义标量类型
    - 基于基础类型
    - 独立类型身份
    - 业务含义和附加约束
    - 不等于显示别名
  - 枚举类型
    - 稳定类型身份
    - 枚举成员稳定身份
    - 显示文本不是身份
    - 外部码是映射
    - 默认不与 Integer/String 互换
    - 扩展策略明确声明
  - 结构类型
    - 独立类型身份
    - 字段稳定身份
    - 字段类型
    - 必需性
    - Nullable
    - 值约束
    - 字段顺序默认无语义
  - 变体类型
    - 封闭或受控扩展备选项
    - 备选项稳定身份
    - 必须无歧义判别
    - 禁止无判别任意联合
  - 集合类型
    - Sequence
      - 有序
      - 可重复
    - Set
      - 无序
      - 唯一元素
    - Map
      - 唯一键到值
    - 声明元素或键值类型
    - 声明基数约束
  - Reference 类型
    - 不是 String
    - 声明目标语义类别
    - 有效模型解析稳定身份
  - Optional 与 Nullable
    - Optional 表达项是否存在
    - Nullable 表达存在项是否允许 Null
    - 默认均不启用

- 单位、量纲与数值语义
  - 精确与近似
    - Integer/Decimal 精确
    - Real 近似
    - 精确值不静默转近似值
    - Real 转精确类型需显式舍入和范围策略
    - 禁止 NaN、无穷和魔法值表达缺失或质量
  - 范围、精度与舍入
    - 最小值/最大值
    - 端点包含性
    - 步长
    - Decimal 精度和小数位
    - Real 容差
    - 舍入模式
    - 容差由具体上下文声明
  - 量纲
    - 物理量代数维度
    - 不是显示文本
    - 不同量纲禁止直接赋值、比较和加减
  - 数量种类
    - 区分同量纲不同工业含义
    - 兼容判断同时考虑数值类型、量纲、数量种类、单位和约束
  - 单位
    - 稳定定义身份
    - 关联量纲、数量种类和转换规则
    - 符号和显示名称不是身份
    - 未识别单位不等于无单位
  - 无单位与无量纲
    - 无单位数值没有物理量语义
    - 无量纲数量仍有比值、百分比、角度或计数语义
  - 单位转换
    - 量纲和数量种类兼容
    - 线性
    - 仿射
    - 非线性
    - 上下文相关
    - 转换必须可追踪
  - 数量运算
    - 加减要求数量种类兼容
    - 乘除派生量纲
    - 比较要求兼容
    - 近似相等声明容差

- 时间、质量与来源
  - 时间值类型
    - Instant 绝对时刻
    - LocalDate/LocalTime/LocalDateTime 本地语义
    - Duration 经过时长
    - LocalDateTime 转 Instant 需要时区和歧义策略
  - 值事实时间元数据
    - Source Time
    - Receive Time
    - Processing Time
    - 序列信息
    - 时间值与时间元数据分离
  - 质量模型
    - Good
    - Uncertain
    - Bad
    - Unknown
    - 质量不是布尔有效标志
    - 质量原因使用稳定机器语义
  - 质量与值载荷
    - Good/Uncertain 通常带合法载荷
    - Bad 载荷不得默认当可信当前值
    - Unknown 质量不等于 Unknown 值
    - 无法解析不伪造合法载荷
  - 过期与替代
    - Stale 表示时间有效性问题
    - Substituted 表示替代来源
    - 替代保留原因、来源和原始质量
    - 最后已知值需要显式策略
  - 质量传播
    - 派生质量不得无规则优于关键输入
    - 来源和规则可追踪
  - 来源与溯源
    - 来源身份
    - 来源类别
    - 映射或计算规则
    - 上游事实关联
    - 人工或替代来源

- 缺失、默认与运行值
  - Present 与 Absent
    - Present 具有合法类型载荷
    - Absent 没有载荷
    - Absent 原因可为未提供、未配置、未观测、未知、无效、不可用或不适用
  - Null
    - 仅 Nullable<T> 允许
    - 不等于缺失、未知、无效或未采集
    - 外部 null 需要显式映射
  - Unknown 与 Invalid
    - Unknown 当前无法确定值
    - Invalid 外部表示无法解析或违反规则
    - 都不是普通类型成员
  - 默认值
    - 属于定义或配置创建规则
    - 必须满足约束
    - 不是现场值、当前值或未知替代
  - 初始值
    - 建立启动起点
    - 来源可识别
    - 不伪装为已采集值
  - 当前值
    - Runtime 当前值事实
    - 根据来源、时间、质量和策略认定
  - 替代值与回退值
    - 形成可追踪值事实
    - 标记原因、来源、时间和质量
    - 不静默改写为原始 Good 值
  - 配置值与运行值
    - 不同事实身份和来源
    - 写请求不等于运行值已变化

- 兼容、转换与约束
  - 兼容等级
    - 同一类型
    - 直接赋值兼容
    - 安全隐式转换
    - 显式转换
    - 不兼容
  - 名义类型转换
    - 不同自定义类型默认不直接赋值
    - 底层结构相同不代表兼容
    - 显式声明转换或适配
  - 数值转换
    - 隐式转换必须全值域可精确表达
    - 目标约束不更窄
    - 数量种类和量纲兼容
    - 不需要舍入、截断或饱和
  - 单位转换
    - 使用可追踪转换规则
    - 显示切换不改变值事实
  - 枚举、字符串和代码转换
    - 枚举使用映射表
    - 未知码和缺失映射有策略
    - String 解析需格式、区域和失败策略
  - 时间转换
    - 本地时间到 Instant 需要时区和 DST 策略
    - 格式化不等于语义转换
  - 类型固有约束与成员约束
    - 类型固有约束适用于所有值
    - 成员约束只能缩小允许域
    - 实例约束不能放宽定义约束
    - 跨字段和条件约束交给 D7
  - 类型演进
    - 已生效类型版本不原地改写
    - 字段和枚举成员用稳定身份判断连续性
    - 具体兼容、迁移和回退交给 D7

- 核心不变量与下位设计接口
  - 二十五条核心不变量
    - 值类型、值、约束和值事实分离
    - 自定义类型使用名义类型和稳定身份
    - 枚举成员和结构字段具有稳定身份
    - 有效模型禁止无约束 Any
    - Reference 不是 String
    - Optional 与 Nullable 分离
    - Integer/Decimal 精确，Real 近似
    - 精确值不静默降级
    - 禁止特殊数值编码缺失和质量
    - 单位不是显示字符串
    - 量纲相同不自动代表数量种类兼容
    - 显示单位不改变值语义
    - 单位转换可追踪
    - 时间值与时间元数据分离
    - 本地时间转换需要时区策略
    - 质量不是布尔或特殊码
    - 派生质量不静默提升
    - Present/Absent、Null、Unknown、Invalid 分离
    - 默认、初始、当前、替代值分离
    - 配置值不等于运行值
    - 名义类型默认不直接赋值
    - 隐式转换无歧义、无损且语义兼容
    - 成员和实例约束不能放宽类型约束
    - 已生效类型版本不原地改写
    - 类型系统不由技术类型反向定义
  - D3～D9
    - D3 结构、关系和基数使用正式类型
    - D4 行为载荷使用统一类型和时间质量语义
    - D5 能力接口使用名义类型、单位和约束
    - D6 数据连接负责外部映射和质量来源
    - D7 约束、兼容和迁移
    - D8 工程、Designer、Runtime、资产和发布投影
    - D9 Schema、C++、编码和转换器
  - 禁止提前实现
    - D8 前不机械映射技术结构
    - D9 前不以现有技术类型作为最终事实源
```

## 两轮自审结论

第一轮完成值载荷/值事实、Optional/Nullable、Reference、单位/显示单位、时间值/时间元数据和配置/运行值边界收敛。第二轮完成名义类型、精确/近似数值、数量种类、枚举成员身份、转换等级、质量传播和约束责任收敛。当前进入必要 Owner Gate。

## 必要审核点

1. 自定义枚举、结构和语义标量采用名义类型；
2. Integer、Decimal、Real 不由机器位宽定义；
3. Reference 独立于 String；
4. Optional、Nullable、Absent、Unknown、Invalid 的边界；
5. 单位、量纲、数量种类和显示单位四者边界；
6. 值载荷与时间、质量、来源组成的值事实边界；
7. Good、Uncertain、Bad、Unknown 四级质量主分类；
8. 默认值、初始值、当前值、替代值的事实所有权；
9. 四级类型转换关系；
10. 二十五条 D2 核心不变量。

## 相关文档与追踪

- [Huayan 类型系统、单位与值语义详细设计](Huayan类型系统单位与值语义详细设计.md)
- [Huayan 模型核心语义详细设计](Huayan模型核心语义详细设计.md)
- GitHub Issue #1173、#1171、#1169

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 0.3 | 2026-07-31 | 与规范性正文第二轮自审同步 | 架构负责人 | 评审中 |
| 0.2 | 2026-07-31 | 与规范性正文第一轮自审同步 | 架构负责人 | 评审中 |
| 0.1 | 2026-07-31 | 建立 D2 类型系统思维导图初稿 | 架构负责人 | 评审中 |

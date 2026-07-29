# ActionModel 格式约束（迁移输入）

> Status: migration-input
> Maintainer: Software Design Owner
> Last updated: 2026-07-29
> 关联：#148、#150、#271

## 模型定位

ActionModel 描述用户或系统事件触发的动作意图，不包含动作执行逻辑。动作校验、授权、分发和执行由应用层端口及 Runtime 执行组件负责。

本页只保留字段、类型和约束，不提供动作载荷、页面、Tag、设备或 ProjectDocument 实例。阶段 C 将其迁移到软件设计体系并与目标 Schema 核验。

## 字段约束

| 字段 | 类型 | 必需 | 约束 |
|---|---|---:|---|
| `id` | string | 是 | 在所属作用域内唯一 |
| `trigger` | string | 是 | 必须属于已登记触发事件集合 |
| `type` | string | 是 | 必须属于已登记动作类型 |
| `targetRef` | string | 依动作类型 | 必须通过受控引用解析 |
| `parameters` | object | 依动作类型 | 必须通过对应动作参数 Schema 校验 |
| `enabled` | boolean | 否 | 缺省行为由目标 Schema 定义 |

## 动作类型职责

| 动作类别 | 意图 | 必需约束 |
|---|---|---|
| 写值 | 请求向受控目标写入值 | 必须校验目标、类型、权限和写入结果 |
| 页面切换 | 请求切换到受控页面 | 必须解析有效页面引用 |
| 结构化事件 | 请求发布已登记事件 | 必须校验事件类型与载荷格式 |

## 执行边界

- Designer 只创建和编辑受控 ActionModel，不直接执行现场写入。
- Runtime 只消费通过 Schema、引用和权限校验的动作。
- QML 不得绕过应用层端口直接修改 ProjectDocument 深层结构或写现场设备。
- ActionModel 不拥有业务规则、权限策略和 Adapter 实现。
- 本页不是 ProjectDocument 根格式事实源；最终字段以目标 Schema 和专项软件设计为准。

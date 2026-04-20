# 组件元数据骨架

## 1. 为什么需要组件元数据

如果系统只依赖单个 QML 文件，就只能做到“能渲染”，很难稳定支持：

- Designer 分类
- Inspector 字段编辑
- 绑定与动作描述
- Runtime 渲染入口
- 模板、预设与实例化

组件元数据的作用，是把“一个 QML 文件”提升为“一个可组态组件定义”。

## 2. 当前最小元数据结构

每个组件当前最小包含：

- `type`
- `title`
- `category`
- `designerGroup`
- `runtimeEntry`
- `defaultProperties`
- `editableProperties`
- `bindableProperties`
- `actions`

## 3. 当前接线进展

### Library

- Designer Library 已开始按元数据生成一部分分类与标题

### Inspector

- Inspector 已开始按元数据读取字段
- Inspector 已支持最小字段分组
- Inspector 已具备最小 binding/action 可见入口

### Runtime

- Runtime 已开始按元数据里的 `runtimeEntry` 创建实例
- Runtime 已读取 `defaultProperties`
- Runtime 已读取 `bindableProperties`
- Runtime 已读取 `actions`

## 4. 当前阶段结论

组件元数据已经不再只是注册表，而是已经进入：

- Designer Library
- Designer Inspector
- Runtime 创建入口
- Runtime binding/action 执行入口

## 5. 下一步重点

1. 继续接入更多活跃组件
2. 继续扩大 Inspector 字段类型与分组支持
3. 继续把 Runtime 的 binding/action 链推向更深执行层
4. 继续减少 Designer / Runtime 中的硬编码组件描述

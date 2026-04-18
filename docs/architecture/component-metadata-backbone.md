# 组件元数据骨架

## 1. 为什么需要组件元数据

如果系统只依赖单个 QML 文件，就只能做到“能渲染”，但很难稳定支持：

- Designer 分类
- 属性编辑
- 绑定能力
- 动作能力
- 模板与预设装配
- Runtime 统一创建入口

组件元数据的作用，是把“一个 QML 文件”提升为“一个可组态组件定义”。

## 2. 最小元数据结构

一个组件最小应包含：

- `type`
- `title`
- `category`
- `designerGroup`
- `runtimeEntry`
- `defaultProperties`
- `editableProperties`
- `bindableProperties`
- `actions`

## 3. 当前代码落地

- `ComponentMetadata`
- `ComponentMetadataRegistry`
- 第一批到第五批活跃组件元数据

## 4. 当前接线进展

### Phase 1

- Library 开始读取元数据

### Phase 2

- Inspector 开始读取元数据摘要
- Runtime 开始识别 `runtimeEntry`

### Phase 3

- Inspector 开始按元数据驱动一小组基础字段
- Runtime 开始按元数据默认属性配置实例

### Phase 4

- Runtime 开始读取 `bindableProperties`
- Inspector 扩到 `number / double / array`

### Phase 5

- Runtime 开始读取 `actions`
- Inspector 新增 `choice` 最小支持

### Phase 6

- 元数据开始与工程模型闭环协作
- Designer 插入与字段编辑已开始回写工程实例
- Runtime 已开始优先消费工程实例与元数据组合链

### Phase 7

- `BindingModel` 开始进入第一段真实执行链
- `ActionModel` 开始进入第一段真实执行链
- Inspector 开始按最小分组显示字段

## 5. 下一步重点

1. 继续扩更多活跃组件
2. 继续扩更多字段类型与字段分组
3. 让 Runtime 更深层消费结构化绑定与动作
4. 让 Designer Inspector 更系统地由元数据驱动

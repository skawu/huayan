# 工程模型设计 V1

## 1. 文档目的

本文件定义 Huayan V1 的最小工程模型，作为 Designer、Runtime、元数据系统和后续组态闭环的共同基础。

## 2. 核心对象

### ProjectDocument

- 作用：工程文件最外层包装
- 负责内容：
  - `documentVersion`
  - `documentType`
  - `storageFormat`
  - `project`
  - `metadata`

### ProjectModel

- 作用：工程主对象
- 负责内容：
  - `projectId`
  - `name`
  - `entryPageId`
  - `designResolution`
  - `tags`
  - `pages`
  - `theme`

### PageModel

- 作用：单页结构容器
- 负责内容：
  - 页面标识与标题
  - 页面尺寸
  - 背景信息
  - 组件实例列表

### WidgetInstanceModel

- 作用：页面中的实际组件实例
- 负责内容：
  - `id`
  - `type`
  - `x / y / width / height`
  - `properties`
  - `bindings`
  - `actions`
  - `bindingModels`
  - `actionModels`

### BindingModel

- 作用：结构化绑定对象
- 当前最小字段：
  - `id`
  - `sourceType`
  - `sourceRef`
  - `sourcePath`
  - `targetProperty`
  - `transformExpression`
  - `enabled`
  - `options`

### ActionModel

- 作用：结构化动作对象
- 当前最小字段：
  - `id`
  - `type`
  - `title`
  - `trigger`
  - `enabled`
  - `parameters`

## 3. 对象关系

- `ProjectDocument` 包裹 `ProjectModel`
- `ProjectModel` 持有多个 `PageModel`
- `PageModel` 持有多个 `WidgetInstanceModel`
- `WidgetInstanceModel` 同时持有：
  - 弱结构 `properties / bindings / actions`
  - 结构化 `bindingModels / actionModels`

## 4. 当前代码落地情况

- `ProjectDocument / ProjectModel / PageModel / WidgetInstanceModel` 已落地
- `BindingModel / ActionModel` 已落地
- `ProjectFileReader` 已支持读写完整 `ProjectDocument`

## 5. 当前接线进展

### Phase 1

- Designer 保存/读取入口已开始走 `ProjectDocument`
- Runtime 加载入口已开始认 `ProjectDocument`

### Phase 2

- Designer 插入组件开始把当前页实例同步写回 `ProjectDocument`
- Inspector 已支持的一小组字段开始通过当前页实例回写 `ProjectDocument`
- Runtime 页面渲染入口开始优先消费 `ProjectDocument.project.pages[*].items`

### Phase 3

- Designer 保存链开始把弱结构 `bindings / actions` 同步到 `bindingModels / actionModels`
- Runtime 读取链开始优先消费 `bindingModels / actionModels`，并兼容回退旧 `bindings / actions`

## 6. 当前兼容策略

- 旧工程仍可继续使用 `bindings / actions`
- 新链路优先使用 `bindingModels / actionModels`
- 若结构化模型缺失，则回退到旧弱结构
- Designer 仍保留 `pages` 作为画布缓存，但工程文档主状态已经提升为 `ProjectDocument`

## 7. 下一步接线方向

1. 让更多字段继续通过工程模型回写
2. 让更多活跃组件接入结构化闭环
3. 让 Runtime 在绑定执行链和动作执行链更深层消费结构化模型
4. 让 Designer Inspector 逐步从字段显示走向字段分组和更完整的结构化编辑

## 8. 第一阶段 MVP 当前落点

- Designer 插入实例、字段编辑、最小 binding/action 配置已经开始回写 `ProjectDocument`
- Runtime 已开始优先按工程实例、`runtimeEntry`、结构化 `bindingModels / actionModels` 消费项目
- 最小工程样例已经进入仓库，用于闭环回归
- install 后验证脚本已开始围绕正式样例工程固化

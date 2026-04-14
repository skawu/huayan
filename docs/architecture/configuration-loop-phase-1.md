# 组态闭环第一轮

## 本轮目标

本轮把项目从“工程模型骨架 + 元数据骨架”推进到第一版真实组态闭环：

- Designer 插入组件时开始写入 `ProjectDocument`
- Inspector 已支持的一小组字段开始回写 `ProjectDocument`
- Runtime 开始优先按 `ProjectDocument + runtimeEntry` 渲染实例

## 本轮接了哪些链路

### 1. Designer 插入链

- `DesignerShell.qml` 中的 Library 插入仍然先创建画布节点
- 但画布节点快照不再只是本地 UI 状态
- `saveCurrentPageState()` 会把当前页实例列表同步回 `currentProjectDocument.project.pages[*].items`
- 因此插入已接元数据组件后，当前工程文档中会真实出现对应实例

### 2. Inspector 回写链

- 目前已接入的字段：
  - `title`
  - `label`
  - `statusText`
  - `subtitle`
  - `sectionTag`
  - `cardWidth`
  - `cardHeight`
  - `cardSpacing`
  - 已落地的 `number / double / array / choice`
- 这些字段在 Inspector 编辑后，会先更新选中节点的 `nodeData.properties`
- 随后通过 `saveCurrentPageState()` 回写到 `ProjectDocument`

### 3. Runtime 消费链

- Runtime 启动时，如果读到的是完整 `ProjectDocument`，会优先保留完整文档结构
- `RuntimeProjectScene.qml` 会优先从 `projectDocument.project` 取页面数据
- 页面中的实例继续通过 `runtimeEntry + defaultProperties + 实例 properties` 合并渲染

## 当前兼容策略

- Designer 仍保留 `pages` 作为画布侧缓存，避免一次性重写整个编辑器
- `currentProjectDocument` 作为当前工程文档主状态，与 `pages` 做同步
- Runtime 继续兼容旧的仅 `project` 结构输入
- 如果外部传入的仍是旧 `ProjectModel` 结构，Runtime 仍可正常预览

## 这一轮还没接的部分

- Inspector 还没有整体改成完全由工程模型驱动
- Binding / Action 还没有完整切到结构化 `BindingModel / ActionModel`
- Runtime 还没有进入更深层的绑定执行链和动作执行链

## 下一轮准备

1. 把更多字段和更多组件继续接到 `ProjectDocument` 编辑链
2. 让 Runtime 在绑定/动作层继续直接消费工程模型
3. 把组件元数据继续往 Inspector 字段分组、动作链和运行时执行链推进

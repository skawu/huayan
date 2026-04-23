# 工程模型接线阶段一

## 本轮接了哪些链路

- Designer 读取入口开始使用 `ProjectDocument`
- Designer 保存入口开始写 `ProjectDocument`
- Runtime 读取入口开始识别 `ProjectDocument`

## 哪些地方还没接

- Designer 还未把工程模型驱动的属性编辑链接入
- Runtime 还未把结构化 `BindingModel / ActionModel` 真正落到执行链
- 组件元数据尚未进入代码接入

## 当前兼容策略

- 读取时优先识别 `ProjectDocument`
- 若文件还是旧结构，则兼容为 `ProjectModel` 并转换为 `ProjectDocument`
- 写入时统一输出 `ProjectDocument`

## 下一轮准备怎么继续接线

- 让 Designer 保存/加载结构与工程模型字段对齐
- 让 Runtime 渲染入口逐步识别结构化绑定与动作
- 让组件元数据进入第一批代码接入

## 元数据入口准备怎么接

- 已建立 `ComponentMetadata` / `ComponentMetadataRegistry` 入口
- 下一轮开始选择 P0 活跃组件接入最小元数据

# 工程模型设计 V1

## 1. Project 是什么

Project 是整个工程的运行与编辑容器。  
它负责保存：

- 项目基础信息
- 入口页
- 设计分辨率
- 页面列表
- 项目标签
- 全局主题与元信息

## 2. Page 是什么

Page 是单张监控页面的结构容器。  
它负责保存：

- 页面标识
- 页面标题
- 页面尺寸
- 背景信息
- 组件实例列表

## 3. WidgetInstance 是什么

WidgetInstance 是页面中实际放置的组件实例。  
它负责保存：

- 实例 id
- 类型 type
- 坐标与尺寸
- 属性包
- 绑定
- 动作

## 4. Binding 是什么

Binding 是把运行时数据源映射到组件属性的结构对象。  
第一版骨架中，BindingModel 至少包含：

- `id`
- `sourceType`
- `sourceRef`
- `sourcePath`
- `targetProperty`
- `transformExpression`
- `enabled`
- `options`

## 5. Action 是什么

Action 是组件交互后触发的动作描述。  
第一版骨架中，ActionModel 至少包含：

- `id`
- `type`
- `title`
- `trigger`
- `enabled`
- `parameters`

## 6. 它们之间的关系

- `ProjectDocument` 是工程文件包裹层
- `ProjectDocument` 内部承载 `ProjectModel`
- `ProjectModel` 承载多个 `PageModel`
- `PageModel` 承载多个 `WidgetInstanceModel`
- `WidgetInstanceModel` 承载属性包、BindingModel 列表、ActionModel 列表

## 7. 当前代码骨架落了什么

本轮已在 `shared/core/project/` 落地：

- `ProjectDocument`
- `BindingModel`
- `ActionModel`

并且补强了：

- `WidgetInstanceModel` 的结构化 `bindingModels / actionModels`
- `ProjectFileReader` 对 `ProjectDocument` 的读写入口

## 7.1 接线进展

- Designer 保存/读取入口已开始走 `ProjectDocument`
- Runtime 加载入口已开始认 `ProjectDocument`

## 8. 后续如何接到 Designer / Runtime

### Designer

- 保存链从直接操作变体结构，逐步切到 `ProjectDocument`
- 属性面板和组件插入逐步写入结构化实例对象
- 组件选择和分类开始与组件元数据对齐
- Inspector 已开始读取元数据摘要信息

### Runtime

- 读取链从 `ProjectModel` 逐步切到 `ProjectDocument`
- 绑定和动作从散落 map 逐步切到结构化模型
- 后续通过 `runtimeEntry` 把组件元数据接入渲染入口
- 组件创建入口已开始识别 `runtimeEntry`

## 9. 当前边界

这一版仍是骨架，不追求完整实现。  
重点是让工程模型进入代码主线，并为后续接线留下稳定的类型入口。

## �׶�������

- Designer ���������ʼ�ѵ�ǰҳʵ��ͬ��д�� `ProjectDocument`
- Inspector ��֧�ֵ�һС���ֶο�ʼͨ����ǰҳʵ����д `ProjectDocument`
- Runtime ҳ����Ⱦ��ڿ�ʼ�������� `ProjectDocument.project.pages[*].items`
- ��Ŀ�Ѵӡ�ģ�͹Ǽܡ����롰��һ����̬�ջ���

# 平台主线任务分解 V1

## 文档目的

本文件把平台主线拆成后续每轮可以持续推进的工作流，避免项目继续被单页开发牵着走。

## 1. 工程模型主线

### 当前状态

- `ProjectModel / PageModel / WidgetInstanceModel` 已有基础
- `ProjectDocument / BindingModel / ActionModel` 已进入代码骨架
- Designer / Runtime 读取链已开始接入 `ProjectDocument`

### 下一步动作

- 让 `ProjectFileReader` 统一支持 ProjectDocument
- 让 Designer 保存链逐步切到工程模型
- 让 Runtime 读取链逐步切到工程模型
- 让绑定与动作从散 map 逐步切到结构化模型

### 优先级

- P0

## 2. 组件元数据主线

### 当前状态

- 已有文档骨架
- 代码侧已形成统一接入点
- 第一批活跃组件已进入真实元数据注册
- Designer Library 已开始读取元数据条目
- Designer Inspector 已开始读取元数据摘要
- Runtime 创建入口已开始识别 `runtimeEntry`

### 下一步动作

- 扩展更多活跃组件进入元数据注册
- 让 Designer Inspector 开始读取更多元数据字段
- 让 Runtime 渲染入口更深使用 `runtimeEntry`

### 优先级

- P0

## 3. Designer 编辑链主线

### 当前状态

- 已有模板入口、资产分类、预设装配路径
- 仍以页面样板和硬编码逻辑为主

### 下一步动作

- 接工程模型
- 接组件元数据
- 把模板 / 预设 / 属性编辑从硬编码逐步转成结构化描述

### 优先级

- P1

## 4. Runtime 工程执行主线

### 当前状态

- 已能加载项目文档、渲染页面、执行部分绑定与动作雏形
- 仍偏页面驱动

### 下一步动作

- 基于工程模型统一加载项目与页面
- 基于组件元数据统一建立渲染入口
- 将绑定与动作从样板逻辑逐步收口到统一执行链

### 优先级

- P1

## 5. 工程结构与 Qt 6 / CMake 主线

### 当前状态

- 正式入口与 smoke-test 已分离
- 大文件拆分已启动
- 目录结构审计与优化规划已建立

### 下一步动作

- 继续拆 `DesignerShell.qml`
- 继续拆 `RuntimeProjectScene.qml`
- 逐步把 Designer 活跃 QML 根迁到更清晰位置

### 优先级

- P0

## 6. 安装 / 部署 / 打包主线

### 当前状态

- 默认安装前缀已修正
- deploy 脚本第一版已建立
- CPack 骨架已建立

### 下一步动作

- 细化 Windows 安装器策略
- 细化 DEB / RPM / TGZ 打包策略
- 让 install / deploy / package 进入 CI / 交付主线

### 优先级

- P1

## P0 / P1 / P2 汇总

### P0

- 工程模型主线
- 组件元数据主线
- 工程结构与 Qt 6 / CMake 主线

### P1

- Designer 编辑链主线
- Runtime 工程执行主线
- 安装 / 部署 / 打包主线

### P2

- 更完整的脚本能力
- 更完整的协作能力
- 更完整的行业模板扩展

## 阶段三补充

- 组件元数据主线已从 Library / 摘要读取推进到 Inspector 字段级最小编辑
- Runtime 工程执行主线已从识别 `runtimeEntry` 推进到应用元数据默认属性
- 下一步优先转向 `bindableProperties` 和更多活跃组件接线

## 阶段四补充

- 组件元数据主线已进入 Runtime 绑定准备链
- Designer Inspector 已开始支持更丰富的字段类型
- 下一步优先转向动作链准备和更深绑定执行链

## 阶段五补充

- 组件元数据主线已继续推进到 Runtime 动作准备链
- Designer Inspector 已开始支持枚举/选项字段
- 下一步优先转向更深动作执行链与更多字段分组/结构能力

## �׶�������

- ����ģ�������ѴӶ�д�Ǽ��ƽ�����һ����̬�ջ�
- Designer �������� Inspector �ֶα༭�ѿ�ʼ��д `ProjectDocument`
- Runtime ҳ��ʵ����Ⱦ�ѿ�ʼ�������� `ProjectDocument`
- ��һ������ת������/����ִ����������������

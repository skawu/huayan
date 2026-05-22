> Status: superseded
> 本文档为早期版本定义，将 Huayan 定位为工业 SCADA。
> 当前产品定位请以以下文档为准：
> - `docs/01-product/product-rebaseline.md`
> - `docs/01-product/business-architecture.md`
> - `docs/03-architecture/technical-architecture.md`
>

# 华颜 V1 开源版本工业 SCADA 定义

## 1. 产品定位
华颜 V1 是一个可开源版本使用的工业 SCADA 第一版，面向工业监控、组态交付与运行展示，不是原型、演示页或截图系统。

## 2. 为什么不是原型
- 需要可构建、可运行、可验证、可打包。
- 需要存在工程文件、Designer、Runtime、组件库与样例工程的闭环。
- 需要具备交付与回归能力，而不是只支持局部演示。

## 3. V1 必须具备的核心能力
1. Qt 6 / CMake 产品工程可持续构建、install、package。
2. Designer → ProjectDocument → Runtime 的最小组态闭环。
3. 一套可扩展的组件元数据与运行时渲染入口。
4. 一套可开源版本延展的设计系统、令牌与基础组件。
5. 至少 3 张关键界面作为 V1 产品中的关键场景入口。
6. 可复现的验证链、样例工程与交付链。

## 4. V1 明确不做
- 不做完整平台生态。
- 不做所有工业协议接入。
- 不做 4diac/IEC 61499 的真实运行时功能集成。
- 不做无限扩页面。

## 5. 用户对象
- 实施工程师
- 运维/监控用户
- 项目交付与演示人员

## 6. 最小商业可交付门槛
- 新开发者能按仓库文档完成构建、install、smoke、regression、package。
- Designer 能生成或编辑最小工程。
- Runtime 能消费工程文件并运行核心组件。
- ZIP 交付产物可生成并校验。

## 7. 当前 3 张 P0 页在 V1 中的角色
- P0-01：工艺流程监控关键界面
- P0-02：集控总览关键界面
- P0-03：视频/联合监控关键界面

它们是 V1 产品中的关键界面，不是独立成果或展示页面。

## 8. 主线关系
- 组态平台主线高于页面主线。
- Designer 负责工程编辑、组件插入与属性配置。
- ProjectDocument 负责工程文件承载。
- Runtime 负责工程实例消费与执行。
- 组件库和设计系统负责产品化 UI 骨架。
- install/deploy/package 负责可交付链。

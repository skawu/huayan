# Huayan V0.2 平台架构重置路线

状态：canonical-draft  
更新时间：2026-06-16  
关联 Issue：#741、#742、#743、#744、#745、#746

## 1. 背景

Huayan 已明确定位为：面向工业现场与工程交付的开源模型驱动工业应用平台。

当前 `Designer / Runtime / shared/core/services` 的边界与目标架构不匹配。V0.2 不再以旧目录继续扩展功能，而是切换到新的平台架构主线。

## 2. V0.2 总原则

- 服务能力域先行。
- 实现形态渐进。
- 新架构主线优先。
- 旧代码择优迁移。
- 不再采用“先单体、后拆分”的开发路线。

## 3. 新架构主线目录

- `core/project-model/`：工程模型引擎。
- `core/messaging/`：Sparkplug、MQTT、embedded bus、remote broker 抽象。
- `core/adapters/`：协议适配库形态。
- `services/hy-*`：所有可独立部署后台服务入口。

`services/` 下服务入口必须平齐。协议适配服务使用 `hy-adapter-*` 命名。

## 4. 核心代码合规边界

V0.2 起，非必要不得在平台核心代码中使用 Qt。

- `core/*` 默认使用标准 C++20。
- `services/hy-*` 默认使用标准 C++20 或 Go，具体按服务类型确定。
- Qt 仅用于 `designer/`、`runtime/` 这两个界面应用，以及明确属于 UI 适配层的 Bridge。
- 不得将 `QString`、`QObject`、`QVariant`、QML 逻辑下沉到平台核心层。
- 第三方依赖必须满足开源合规要求，避免 GPL-only、Commercial-only 或许可证不可控依赖进入核心。

## 5. 旧目录规则

`shared/core/services` 是历史混合目录，仅作为迁移参考和过渡兼容，不再作为新增功能入口。

## 6. V0.2 最小闭环

V0.2 优先打通：

`.hy / ProjectDocument -> Project Model Engine -> RuntimeModelSnapshot -> Runtime Frontend -> Mock Sparkplug Adapter -> Embedded Bus -> Tag Service -> Binding Service -> UI refresh`

该闭环完成前，不扩展完整 Action、Alarm、Trend、History、Auth、Audit、Deployment 等服务实现。

## 7. 数据通道边界

Sparkplug 仅用于实时运行数据通道。

适用范围：实时点位、设备状态、节点状态、常规控制命令和回执、quality、运行事件摘要、视频设备状态和 AI 事件摘要。

非适用范围：工程文件、运行包、部署包、资源文件、媒体流、历史批量查询、报表、登录权限、工程版本管理、部署编排。

## 8. 命名规则

- C++ 命名空间使用 `Huayan`。
- C++ 类型使用 `Hy` 前缀。
- C++ 函数名和局部变量不机械添加 `hy` 前缀。
- QML 类型使用 `Hy` 前缀。
- QML 模块使用 `Huayan.*`。
- 独立服务目录、可执行文件、镜像、systemd、K3S Deployment 使用 `hy-*` 前缀。

## 9. Worker 开发规则

- 新功能不得写入 `shared/core/services`。
- Runtime Frontend 不得直接实现协议采集、绑定计算、设备写入、历史归档。
- QML 不得承载后台业务逻辑。
- 工程文件、资源文件、媒体流、历史查询不得走 Sparkplug。
- 涉及架构边界、目录迁移、服务拆分的任务必须走 Owner Gate。

## 10. 关联任务

- #741 平台架构重置总任务
- #742 最小运行闭环
- #743 旧代码迁移清单与旧目录冻结
- #744 实时运行数据通道边界
- #745 服务命名与目录治理
- #746 文档回填和 Worker 约束

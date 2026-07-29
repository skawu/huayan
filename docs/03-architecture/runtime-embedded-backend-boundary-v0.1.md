# Runtime Embedded Backend Service 边界最小整理（V0.1）

> 状态：已被替代  
> 当前事实源：`docs/zh-CN/04-系统架构/Runtime架构.md`  
> 迁移任务：#996

本文原有内容混合了历史实现、候选技术路线和目标架构，已不再承担现行事实源职责。

请使用：

- `docs/zh-CN/04-系统架构/Runtime架构.md`
- `docs/zh-CN/04-系统架构/ADR/ADR-HY-005-C++20与Qt技术基线.md`
- `docs/zh-CN/04-系统架构/ADR/ADR-HY-006-源码目录与进程边界.md`
- `docs/zh-CN/04-系统架构/ADR/ADR-HY-007-服务能力与成熟度目录.md`
- `docs/zh-CN/04-系统架构/ADR/ADR-HY-008-ProjectDocument持久化契约.md`

迁移说明：历史单进程类名只作为迁移证据；目标运行能力和部署单元以 C7 与 ADR-HY-007 为准。历史内容仅由 Git 历史保留，不得据此新增服务、协议、部署拓扑、工程格式或在线控制路径。

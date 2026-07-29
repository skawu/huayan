# Designer Project Model Alignment

> 状态：已被替代  
> 当前事实源：`docs/zh-CN/05-软件设计/工程文档模型详细设计.md`  
> 字段事实源：`schemas/project-document.schema.json`  
> 架构裁决：`docs/zh-CN/04-系统架构/ADR/ADR-HY-008-ProjectDocument持久化契约.md`  
> 迁移任务：#998

旧正文混合历史字段、类名、阶段进度和本地路径，已不再承担现行设计职责。历史内容仅由 Git 保留；不得据此修改工程格式、恢复旧双写链路或把示例工程提升为正式事实。

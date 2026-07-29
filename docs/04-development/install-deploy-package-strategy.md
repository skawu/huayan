# Deployment document migration notice

> 状态：已被替代  
> 当前事实源：`docs/zh-CN/09-部署运维/` 与 `docs/zh-CN/04-系统架构/部署视图.md`  
> 迁移任务：#1028

本文原有内容属于历史部署方案或候选实现，不再承担现行产品、架构或运维事实源职责。

请使用：

- `docs/zh-CN/09-部署运维/部署运维总览.md`
- `docs/zh-CN/09-部署运维/安装与离线部署指南.md`
- `docs/zh-CN/09-部署运维/配置管理指南.md`
- `docs/zh-CN/09-部署运维/升级与回滚指南.md`
- `docs/zh-CN/09-部署运维/故障诊断指南.md`
- `docs/zh-CN/04-系统架构/部署视图.md`

迁移说明：旧单进程、Docker Compose、MQTT、K3S/Kubernetes 与生产拓扑描述只作为历史输入由 Git 保留，不是跨版本默认承诺。具体平台、拓扑、端口、数据库、节点、资源和命令必须由版本部署基线批准并验证。

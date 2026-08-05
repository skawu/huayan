# 架构与实现事实导航

> lifecycle: active-derived  
> source_type: effective architecture / machine facts  
> source_ref: `docs/zh-CN/04-系统架构/ADR/ADR-HY-007-服务能力与成熟度目录.md`、`services/CMakeLists.txt`、Schema/代码/CMake/测试  
> reviewed_on: 2026-08-04

本文件不保存第二份服务清单、依赖目录、链接策略、配置加载器或 Schema 行为正文。

## 读取顺序

1. 产品、模型、架构和部署语义：读取当前已生效产品/需求/模型文档与 ADR；
2. 服务目标、部署单元和成熟度：读取 ADR-HY-007；
3. 当前 build-integrated 服务：读取 `services/CMakeLists.txt` 和当前 Scope/CMake；
4. 字段、接口和实现行为：读取 Schema、代码和测试；
5. 动态实现进度、缺陷和验证：读取当前 GitHub Issue/PR。

## 事实边界

- “目标部署单元”“已进入 CMake”“已实现”“已验证”“可交付”是不同状态，不得用服务数量摘要互相替代；
- Designer、Runtime、服务、ProjectDocument、数据和发布边界不得从旧 PR、memory 或局部代码推导；
- 第三方依赖的实际来源、版本、构建方式和许可证由当前 submodule/wrapper/CMake/SBOM/许可证证据所有；
- 链接策略、export 宏、配置加载器和 Schema 支持范围以当前代码/CMake/测试为准；
- 机器事实与有效架构互斥时，列出冲突并进入 Owner/Architecture 裁决，不用 memory 选择一方。

## 已退役内容

以下旧摘要不再作为长期架构事实：

- 固定“13 个服务”而不区分目标/实现/成熟度；
- Designer V0.1、旧 Repository 嵌入方式等版本时点描述；
- “dependence/ 5 子模块”或固定依赖列表；
- PR #967/#908 的实现摘要作为现行规范；
- `BUILD_SHARED_LIBS`、`WINDOWS_EXPORT_ALL_SYMBOLS`、ServiceConfig、rapidjson/SchemaRegistry 行为的历史结论。

需要了解这些事项时必须读取当前正式所有者，不能依据本文件恢复旧方案。

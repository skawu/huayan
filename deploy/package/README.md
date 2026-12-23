# 软件产品打包与分发 / Packaging and Distribution

本目录提供打包入口导航。**现有源码已实现统一构建、CMake install 和 CPack 制品链；这不等同已生成或正式发布可安装产品。** 请先查看[实际版本状态与交付准入](../../docs/zh-CN/11-版本发布/README.md)。

## 构建入口

开发与发布工程使用同一套构建脚本。正式候选的构建命令为：

```bash
# Windows（CMD）
build.cmd release --scope full-platform --config Release

# Linux
./build.cmd release --scope full-platform --config Release
```

具体平台、工具链、Scope 以及支持范围按该候选正式批准记录决定。命令执行完成不自动授予正式发行、生产安装或现场运行资格。

## 实际源码制品链

- [安装规则](../../cmake/package/InstallRules.cmake)：CMake install 是安装树唯一事实源。
- [CPack 配置](../../cmake/package/Packaging.cmake)：Windows ZIP（检测到 makensis 才附加 NSIS），Linux DEB/TGZ。上述为源码配置的生成器，非已有安装包或平台资格声明。
- [Qt 部署](../../cmake/package/QtDeploy.cmake)：使用受控 CMake Qt 部署入口。
- [发布构建脚本](../../cmake/scripts/HuayanBuild.cmake)：统一编排配置、构建、适用测试、安装、打包、独立解包验证及供应链材料。可发布生成物位于 `build/artifacts/`，过程报告位于 `tmp/reports/`；以本次精确源码与输出日志为准。

用户从 [GitHub Releases](https://github.com/skawu/huayan/releases) 获取对应批准版本的真实资产。历史源码发行或 D1 Debug 预发布快照不能替代正式安装包；Qt 迁移中的开发候选也不等同正式支持。当前源码安装说明、报告上传与版本化用户交付材料仍需在正式候选收口时核验。

软件产品分发包不等同工业应用 RuntimePackage；后者必须经 Release Baseline → RuntimeSnapshot → RuntimePackage → Admission/Activation 正常链路处理。不得将源工程或试用包直接用于生产控制。

## 相关文档 / Reference

- [发布构建与制品验证规范](../../docs/zh-CN/11-版本发布/发布构建与制品验证规范.md)（正式工程规范）
- [安装与离线部署指南](../../docs/zh-CN/09-部署运维/安装与离线部署指南.md)
- [升级与回滚指南](../../docs/zh-CN/09-部署运维/升级与回滚指南.md)
- [部署视图](../../docs/zh-CN/04-系统架构/部署视图.md)

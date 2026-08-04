# 长期记忆摘要（Huayan 跨 Agent 共享）

> 本文件仅为指针与最热事实摘要。完整事实见 `topics/*.md`，归属登记表见 `index.md`。
> 行数硬上限 150；超限须下沉到 topics/。最后更新：2026-08-04

## 速查（最热事实）

- 项目定位：模型驱动工业应用平台（禁用 "SCADA/HMI 为其展示形态之一"）。
- git 纪律：不在 main 直推；一分支一原子变更；清理临时文件保留 `.codebuddy/`/`.codegraph/`/`build/`/`services/*/config/`。
- 构建基线：Qt6 `C:\Qt\6.8.3\msvc2022_64` + Ninja `C:\Qt\Tools\Ninja` + CMake 3.30.5；`-DHUAYAN_BUILD_REALTIME=OFF -DHUAYAN_BUILD_MQTT=ON -DFETCHCONTENT_SOURCE_DIR_SPDLOG=<repo>/dependence/spdlog`。
- 编译质量：非第三方 warning/error 必须为 0。
- 执行护栏：命令硬上限 300s、禁自建临时脚本、LFS/partial-clone 挂起须用索引级管线或代理环境变量绕过。

## 主题索引（详见 index.md）

| 主题 | 文件 |
|------|------|
| 用户红线与偏好 | `topics/user-preferences.md` |
| 环境与构建基线 | `topics/env-build.md` |
| 架构与依赖 | `topics/architecture.md` |
| 已知既存缺陷（非回归） | `topics/known-defects.md` |
| 工具环境陷阱 | `topics/tooling-traps.md` |

## 动态信息源（不存本目录）

- 当前分支 / 进行中任务 / PR 状态 → 以 GitHub Issue/PR 为唯一动态源，勿写入本记忆层。

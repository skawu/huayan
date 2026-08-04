# 记忆索引（Single Source of Truth 登记表）

> 每条持久事实仅在此登记一次，指向唯一归属文件。禁止同事实在多处复制正文。
> 最后更新：2026-08-04

## 主题与归属文件

| 主题 | 归属文件 | 内容范围 |
|------|----------|----------|
| 用户红线与偏好 | `topics/user-preferences.md` | 项目定位、git 纪律、编译质量、工作风格、PR 评审约定等稳定偏好 |
| 环境与构建基线 | `topics/env-build.md` | Qt/CMake/Ninja 版本、可用配置基线、运行/ctest 环境要求、缓存污染处理 |
| 架构与依赖 | `topics/architecture.md` | 微服务划分、第三方依赖、链接策略、配置加载器、Schema 约束 |
| 已知既存缺陷 | `topics/known-defects.md` | 非回归的既存缺陷与规避手段（须标注"非回归，勿误判"） |
| 工具环境陷阱 | `topics/tooling-traps.md` | execute_command / Git / QtTest / CodeGraph 等可复用陷阱与绕过法 |
| 跨 AI 协作红线 | `topics/ai-collaboration.md` | 需要其它 AI 协助必须显式给任务指令、不得仅靠 Issue/PR 写入即假定对方执行 |

## 使用约定

- Agent 读记忆时先读本索引，再按需读对应 `topics/*.md`，不批量加载无关主题。
- 新增持久事实：先在对应 topics 文件追加，再在本索引登记（若无合适主题则新建文件并登记）。
- 修改事实：只改归属文件正文 + 本索引登记行，禁止在 MEMORY.md 复制正文。
- 易过期动态信息（当前分支、进行中任务）**不登记**——以 Issue/PR 为源。

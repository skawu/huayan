# 遗留产品命名兼容性审查

> Huayan 是模型驱动的工业应用平台。文档中出现的旧标识仅用于记录历史兼容性问题，不代表产品定位，也不得用于新增代码、目录、target、制品或文档命名。
>
> Status: draft
> Maintainer: Project Owner
> Last updated: 2026-07-29
> 关联：#380
> 改名说明：原文件名 `scada-naming-compatibility-review.md` 已重命名为本中性文件名，避免把产品与历史 SCADA 命名绑定。

## 审查目的

仓库中仍存在 `scada` / `SCADA` 命名。本审查仅做事实记录与建议，不直接改名。

## 0. 定位澄清（整改补充）

- **华颜定位**：华颜是面向工业现场与工程交付的**模型驱动工业应用平台**，**不是**商业 SCADA / HMI 工具；产品定位以 `docs/zh-CN/` 正式事实源树为准。
- **旧名称性质**：`scada` / `SCADA`、`SCADADesigner` / `SCADARuntime`、`scada_launcher.sh` 等均为早期兼容性遗留命名，不代表当前产品定位。
- **新文件 / 目标 / 制品 / 脚本约束**：自统一构建体系（`build.cmd` + `tools/build/huayan_build.py` 编排器）落地后，**新文件、构建目标、制品与脚本不得复用 SCADA 旧名**；现有旧名仅作为二进制兼容暂留或外部接口兼容保留，受独立迁移任务管控。
- **统一入口已清除旧定位**：`build.cmd` 仅定位 Python 并转发参数到 `tools/build/huayan_build.py`，**不含**任何 SCADA 路径 / 名称引用；旧 `build.sh` 别名已删除。本文档**不声称**新统一入口包含不存在的旧名引用。
- **兼容性分级口径**：下文按「已清理 / 二进制兼容暂留 / 持久或外部接口兼容 / 正式迁移任务」四级记录，避免把"已清除"误写为"仍存在"。

## 审查范围

文件名、脚本名、构建目标名、文档描述和用户入口中的 `scada` / `SCADA` 引用。

---

## 1. 文件 / 路径名称中的 SCADA

| 位置 | 类型 | 说明 | 影响 |
|------|------|------|------|
| `scada_launcher.sh` | 根目录启动脚本 | 启动 Runtime 的便捷脚本 | 构建/启动脚本，用户可见 |
| `docs/product/v1-commercial-scada-definition.md` | 产品文档 | 将 Huayan 定位为 SCADA | 文档误导风险 |
| Designer binary: `SCADADesigner` | 构建产物 | CMake 定义的可执行文件名 | 用户入口 |
| Runtime binary: `SCADARuntime` | 构建产物 | CMake 定义的可执行文件名 | 用户入口，最显著风险 |

## 2. 文档正文中的 SCADA 引用

大量文档在正文中引用 SCADA，包括：

- `AGENTS.md`：声明"不是 SCADA/HMI 平台"
- `docs/05-ai-project-os/ai-development-standard.md`：多处禁止性描述
- `docs/00-project/project-positioning.md`：旧版定位含"以 HMI/SCADA 为切入点"（#376 已修复）
- `docs/01-product/product-definition.md`：产品定位文档
- `docs/04-development/agent-profiles/deepseek-tui.md`：代理 profile
- 多个 audit / governance 文档：历史记录

## 3. 构建与脚本中的 SCADA 引用

| 位置 | 内容 |
|------|------|
| `CMakeLists.txt` | `set(SCADA_DESIGNER_NAME "SCADADesigner")` / `set(SCADA_RUNTIME_NAME "SCADARuntime")` |
| `designer/CMakeLists.txt` | Designer 目标名含 SCADA |
| `build.cmd`（统一入口）/ 旧 `build.sh` | 已审查并确认：build.cmd 仅转发到 `tools/build/huayan_build.py`，**不含** SCADA 路径引用；`build.sh` 别名已删除（`clean.sh` 已退役） |
| `designer/src/designer_entry.cpp` | 应用名称含 SCADA |

## 4. 评估

### 高风险项

| 项 | 风险 | 建议 |
|----|------|------|
| `SCADADesigner` / `SCADARuntime` 二进制名 | 新用户可能误判 Huayan 为商业 SCADA 工具 | 后续改名，拆分独立 Atomic Task |
| `docs/product/v1-commercial-scada-definition.md` | 文档标题和内容将 Huayan 定义为 SCADA | 后续改名或添加 superseded 标记 |
| `scada_launcher.sh` | 用户可见的启动入口 | 后续改名，拆分独立 Atomic Task |

### 中风险项

| 项 | 风险 | 建议 |
|----|------|------|
| 文档正文中的 SCADA 引用 | 阅读者可能混淆定位 | 已在 #333/#376 等治理任务中逐步清理 |
| CMakeLists.txt 目标名 | 仅构建时使用，不影响运行时用户 | 改名需修改 CMake，拆分独立 Atomic Task |

### 低风险项

| 项 | 风险 | 建议 |
|----|------|------|
| AGENTS.md / ai-development-standard.md 等规范文中"不是 SCADA"声明 | 属于必要澄清 | 保留 |

## 5. 后续建议

### 已执行

1. ✅ `docs/product/v1-commercial-scada-definition.md`：已添加 `Status: superseded` 头，标注为早期版本定义，指向当前 canonical 产品/架构文档。

### 建议拆分独立 Atomic Task

2. **二进制改名**：`SCADADesigner` → `HyDesigner`，`SCADARuntime` → `HyRuntime`。需同时修改 CMake 目标名、入口文件和文档引用。
3. **启动脚本改名**：`scada_launcher.sh` → `huayan_launcher.sh`。需同时修改脚本内容中的引用。
4. **构建脚本清理**：`build.cmd` 已审查并确认不含 SCADA 路径引用；旧 `build.sh` 别名已删除（`clean.sh` 已退役）。无需更新 SCADA 引用路径。

## 6. 结论

Huayan 顶层定位仍是"面向工业现场与工程交付的模型驱动工业应用平台"。SCADA 命名是早期兼容性遗留，不影响当前项目定位，但建议有计划地逐步清理以减少新用户误解。

# Huayan AI Agent 唯一根入口

> 本文件是 Huayan 项目 AI Agent 的唯一根入口。  
> `.agents/` 保存详细规则、Skills、命令模板和适配资产。  
> `docs/` 不再承担第二套 AI 执行制度。

## 项目定义

Huayan 是模型驱动工业应用平台，不是普通 SCADA/HMI。

## 必读顺序

1. `AGENTS.md`
2. `.agents/README.md`
3. 与任务相关的 `.agents/rules/`
4. `docs/README.md`
5. 当前 GitHub Issue 或 Pull Request
6. 与修改范围直接相关的组件 README、代码、Schema 和已生效正式文档

不得从归档文档、旧任务清单或任何 `tools/docs/rules.json` 已登记的 `retired_roots` 领取工作；这些路径禁止恢复为规则、任务或阅读入口。

## 产品与语义前置阅读

上述“必读顺序”规定执行入口，不表示可以跳过任务所依赖的上位产品事实。Agent 必须按任务影响范围建立最小但完整的语义上下文：

### 产品、架构、子系统或跨域设计任务

按以下顺序读取当前已生效文档：

1. `docs/zh-CN/02-产品定义/README.md` 及任务涉及的产品定义、产品边界和能力地图；
2. `docs/zh-CN/03-需求规格/README.md` 及任务涉及的正式需求；
3. 涉及模型、工程、数据、页面、行为、监测、发布、Runtime 或资产复用时，读取 `docs/zh-CN/04-系统架构/Huayan模型体系设计.md`；
4. 再读取对应的系统架构、体验设计、软件设计、开发指南和测试验收文档；
5. 最后用代码、Schema、CMake、部署清单和测试确认当前实现状态。

不得在未建立上位产品和需求上下文时，仅根据局部架构、代码或历史讨论改变产品流程、模型语义、工程格式、Designer/Runtime 边界或冻结 UI。

### 局部实现与缺陷修复

局部实现可以从 Atomic Task、相关代码和测试开始，保持最小必要阅读。但只要任务涉及以下任一事项，就必须回到上述上位阅读链：

- 产品定位、用户流程或角色职责；
- 模型、工程、资产、发布或运行事实；
- Designer、Runtime 或服务边界；
- ProjectDocument、跨模块或跨进程契约；
- 数据、Action、Command、告警或授权语义；
- 对现有文档或代码存在不同解释。

### 文档治理任务

按 `AGENTS.md → 文档治理规则 → docs/README.md → 当前任务 → 被治理文档及其上位事实源` 的顺序执行。文档格式修复不得顺带改变产品语义。

## 任务与 GitHub 红线

- 只有 Atomic Task 可以直接开发；Epic、Parent Task 和 `needs-splitting` 任务必须先拆分。
- 聊天只承载任务指针和必要结论；完整任务、计划、验证和复核证据必须写回 GitHub Issue/PR。
- 每项实现使用独立分支和 PR；不得直接修改或合并 `main`。
- PR 不得自动合并；合并必须由 PO Agent、PO Proxy 或 Owner 裁决。
- 合并后必须删除源分支；无法删除时立即建立 branch-cleanup Atomic Task。
- GitHub Issue、PR、review、验证摘要和 commit 的自然语言必须以中文为主体。

## 安全与依赖红线

- 不得提交 API 密钥、Token、证书、密码、生产配置、客户数据或现场专有拓扑。
- MCP、凭据、Webhook、外部 Skill/Plugin 和网络权限必须经过 Owner Gate。
- 不得删除日志、测试、断言或错误处理来掩盖失败。
- 不得引入 GPL-only 或 Commercial-only 依赖。
- 第三方依赖必须通过受控 wrapper、submodule、vendored source 或显式离线制品引入；不得默认联网下载。

## 架构边界

- 新 Qt 应用入口进入 `apps/*`；Qt 类型只停留在应用/UI 层或明确命名的 Qt adapter。
- `src/foundation`、`src/domain`、`src/application` 不得依赖 Qt。
- 服务进程入口进入 `services/hy-*`，只负责启动、配置、API 暴露和生命周期装配。
- 可复用业务逻辑进入 `src/domain`、`src/application`、`src/runtime`、`src/gateways`、`src/storage` 等明确层级。
- 跨模块、跨服务契约进入 `schemas/*`，不得用服务内部类型替代。
- 服务不得直接访问其他服务的私有存储。
- 后台业务与领域运行时以标准 C++20 为主线，不得降格为 QML 胶水或临时脚本。

## Qt/QML 与 CMake 规则

1. 修改或新增 `.qml` 后必须检查 `resources.qrc` 和 `qmldir`。
2. 修改启动链路后必须验证 QML import path、`rootObjects()`、错误页和启动日志。
3. 修改 `CMakeLists.txt` 必须说明 target、source、resource 和原因。
4. 构建与测试必须使用 `docs/zh-CN/07-开发指南/统一构建使用指南.md` 与当前 CMake 配置，不得由 Agent 临时更换技术栈。
5. 工具链缺失时必须输出诊断并失败，不得静默切换 Qt、编译器或构建方法。

## 文档规则

- 文档体系治理以 `docs/manifest.yaml`、`tools/docs/rules.json` 和 `docs/zh-CN/00-文档治理/` 为当前唯一中央事实源。
- 新的长期正式文档只能进入四语言目标结构或规定的代码旁位置。
- `tools/docs/rules.json` 登记的 `retired_roots` 禁止恢复或新增长期内容。
- 读者可见状态必须使用文档所在语言。
- 正式文档必须使用统一 YAML、文档控制表、正文外壳、专用骨架和修订记录。
- 字段级事实以 `schemas/`、代码、CMake 和测试为准。

文档变更至少运行：

```bash
python tools/docs/render_control_header.py --check
python tools/docs/validate_docs.py --changed-base origin/main
python tools/docs/inventory.py
```

## 验证规则

- 根据改动范围运行最小充分验证，并保留命令、环境、结果和已知限制。
- 测试失败必须分类为本次回归、既存缺陷、环境问题或基础设施问题；不得含混标为“与本次无关”。
- 未完成验证时不得声明任务完成或 PR ready-for-merge。

## 详细资产入口

- `.agents/README.md`
- `.agents/rules/`
- `.agents/skills/`
- `.agents/templates/`
- `.agents/external/`

工具专属目录和外部插件只能作为适配层，不能替代本文件与 `.agents/` 规则。
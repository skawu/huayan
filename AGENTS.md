# Huayan AI 代理入口

> 本文件是 Huayan 项目 AI Agent 的**轻量起始入口**与**紧凑规则索引**。
> 完整规范与详细规则请见 `.agents/README.md` 和 `.agents/rules/`。

---

## 项目定义

Huayan 是一个**模型驱动工业应用平台**。SCADA/HMI 只是 Huayan 在工业应用中的运行展示、监控交互和工程交付形态之一，不能作为项目上位定义。

---

## 必读流程

所有 AI Agent 首次接手 Huayan 时，必须按以下顺序读取：

1. `AGENTS.md`（本文件）
2. `.agents/README.md` — 规范资产主目录索引
3. `.agents/rules/` — 各领域详细规则
4. `docs/README.md` — 文档中心入口
5. 当前 GitHub Issue 或 PR

高规任务（L/XL Token Budget）还需读取：
- `docs/05-ai-project-os/ai-development-standard.md`
- `docs/05-ai-project-os/batch-pipeline-self-review-protocol.md`
- `docs/05-ai-project-os/atomic-task-local-validation-branch-cleanup.md`

---

## 紧凑规则索引

### AI Agent 工作规范

- `.agents/` 是唯一的 AI 资产主目录。工具专属目录（`.opencode/`、`.claude/` 等）仅为兼容层，不作为事实源。
- 聊天仅承载 GitHub 指针，不承载任务正文。
- 完整任务、计划、验证日志、复核证据与结果均属 GitHub。
- 只有 Atomic Task 可直接领取开发。Epic / Parent Task / needs-splitting 不可直接开发。

### 完成定义

```
Issue completed = PR merged-main + source branch deleted + result written back
```

缺少源分支删除，不得标记 completed。

### 构建与测试

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
cd build && ctest --output-on-failure
python tools/ai-governance/check_text_encoding.py
```

### Qt / QML / CMake 规则

1. 修改 `.qml` 文件后，必查 `resources.qrc` 是否已包含新文件。
2. 添加新 `.qml` 组件后，确认已在 `resources.qrc` 或 `qmldir` 中注册。
3. 修改启动链路后，验证：QML import paths、`rootObjects()`、fallback error page、startup 日志。
4. 每个 `CMakeLists.txt` 修改须说明变更的 target / source / resource 及原因。
5. 不可引入 GPL-only 或 Commercial-only 依赖。
6. 不得删除日志、测试、断言或错误处理来掩盖构建或测试失败。

### 安全边界

- 不得提交 API 密钥、令牌、证书、密码、生产配置或客户数据。
- MCP 服务器、凭据、webhook、网络权限须经 Owner Gate 审批。
- 外部 Skill / Plugin 须经 Owner Gate 后方可使用或评估。
- Worker 不得将外部工具加入项目默认配置。

### PR / 复核规范

- 每个 PR 必须引用其 Issue。
- PR 不得自动合并。合并须经 PO 代理或 Owner 裁决。
- 合并后立即删除源分支；如无法删除则创建 branch-cleanup Atomic Task。

### GitHub Actions 失败分类

Actions 失败必须分类为：`quota-limited`（额度不足）、`ci-baseline-failure`（CI 基线问题）、`environment-failure`（环境问题）、`code-failure`（真实代码缺陷）。仅 `code-failure` 直接阻止合并。

---

## 语言门禁

**中文优先。** 路径、文件名、命令、API 名、许可证 ID、协议名、代码块内容等允许使用英文。Issue、PR、Review、Worker 结果、PO 复核、新 PO 代理接手均须使用中文。

---

## 技术栈

| 层 | 技术 |
|---|---|
| UI / QML | Qt 6.8.3+ / QML / Qt Quick |
| 后端 / 逻辑 | C++20, Qt 6 Core |
| 构建系统 | CMake 3.27+ |
| 协议 / 数据 | MQTT, ProtocolAdapter 链 |
| 模型 | ProjectDocument (.hy), DataFlow, EventFlow |

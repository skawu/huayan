# TaoToken API 接入 + 模型替换

## TL;DR

> **Quick Summary**: 将 OpenCode 的模型 API 从 DashScope 直连切换为 TaoToken 代理，更新 oh-my-openagent.json 中所有模型的 provider 前缀
>
> **Deliverables**:
> - TaoToken API Key 配置（环境变量，不进 git）
> - oh-my-openagent.json 模型名更新
> - 验证模型调用正常
>
> **Estimated Effort**: Short
> **Parallel Execution**: NO（顺序执行）

---

## Context

### Original Request
用户提供 TaoToken API 文档和 Key，要求接入并替换全部模型。

### Current State
- **API Provider**: DashScope 直连（alibaba-cn/ 前缀）
- **Config**: `/home/hdzk/.config/opencode/oh-my-openagent.json`
- **Models**: 10 agents + 8 categories，使用 bare model names
- **API Key**: `sk-eskhakfaerksvqdqdbdlrbipmewsnctoxtyknnvbkyrle`（⚠️ 敏感信息，不进 git）

### TaoToken 信息
- **Base URL**: `https://api.taotoken.net/v1`（OpenAI 兼容接口）
- **API Key**: `sk-eskhakfaerksvqdqdbdlrbipmewsnctoxtyknnvbkyrle`
- **模型列表**: 需确认 TaoToken 支持的模型名

---

## Work Objectives

### Core Objective
将所有模型调用从 DashScope 切换为 TaoToken 代理

### Must Have
- API Key 配置为环境变量或本地配置，不进入 git 历史
- 所有 agent 和 category 的模型名正确映射
- 验证至少一个模型调用成功

### Must NOT Have
- API Key 不得出现在 git commit 中
- 不得丢失 fallback 链
- 不得修改业务代码

---

## Verification Strategy

### QA Policy
- 配置完成后启动一次简单对话验证
- 检查模型调用日志确认走的是 TaoToken

---

## TODOs

- [ ] 1. 确认 TaoToken 支持的模型列表

  **What to do**:
  - 访问 https://taotoken.net/doc/API%E6%8E%A5%E5%85%A5/OpenCode/models 获取模型列表
  - 或用 curl 测试: `curl -s https://api.taotoken.net/v1/models -H "Authorization: Bearer sk-eskhakfaerksvqdqdbdlrbipmewsnctoxtyknnvbkyrle" | jq '.data[].id'`
  - 建立当前模型名 → TaoToken 模型名的映射表

  **Acceptance Criteria**:
  - [ ] 获取完整模型列表
  - [ ] 确认 deepseek-v4-pro、qwen3.7-max、qwen3-8b 等模型在 TaoToken 上的名称

- [ ] 2. 配置 TaoToken API Key（环境变量）

  **What to do**:
  - 在 `~/.bashrc` 或 `~/.config/opencode/` 本地配置中设置：
    ```bash
    export OPENAI_API_KEY=sk-eskhakfaerksvqdqdbdlrbipmewsnctoxtyknnvbkyrle
    export OPENAI_BASE_URL=https://api.taotoken.net/v1
    ```
  - 或使用 opencode 的 provider 配置

  **Must NOT do**:
  - 不要将 API Key 写入 git 跟踪的文件
  - 不要明文提交到仓库

  **Acceptance Criteria**:
  - [ ] `echo $OPENAI_API_KEY` 返回 key 的前几位（确认设置）
  - [ ] `curl -s https://api.taotoken.net/v1/models -H "Authorization: Bearer $OPENAI_API_KEY"` 返回模型列表

- [ ] 3. 更新 oh-my-openagent.json 模型映射

  **What to do**:
  - 根据 TaoToken 模型名更新 oh-my-openagent.json
  - 保持所有 fallback 链完整
  - 可能需要添加 provider 前缀（如 `taotoken/deepseek-v4-pro`）

  **Acceptance Criteria**:
  - [ ] 所有 18 个 agent/category 的模型名已更新
  - [ ] fallback 链完整
  - [ ] JSON 格式正确（`jq . oh-my-openagent.json` 通过）

- [ ] 4. 验证模型调用

  **What to do**:
  - 启动 OpenCode 并发送一条测试消息
  - 确认模型调用走的是 TaoToken
  - 检查 fallback 是否正常工作

  **QA Scenarios**:
  ```
  Scenario: 验证模型调用
    Tool: interactive_bash
    Steps:
      1. 启动 opencode
      2. 发送测试消息 "hello"
      3. 确认收到回复
    Expected Result: 正常回复，日志显示 TaoToken 端点
  ```

---

## Success Criteria

### Verification Commands
```bash
curl -s https://api.taotoken.net/v1/models -H "Authorization: Bearer $OPENAI_API_KEY" | jq '.data[].id'
jq . ~/.config/opencode/oh-my-openagent.json  # JSON 格式验证
```

### Final Checklist
- [ ] API Key 配置安全（不进 git）
- [ ] 所有模型名已映射到 TaoToken
- [ ] fallback 链完整
- [ ] 至少一次成功调用验证
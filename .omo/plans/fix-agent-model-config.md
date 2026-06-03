# 修复子 Agent 模型配置

## 问题

当前 `~/.config/opencode/oh-my-openagent.json` 有多个 agent 的主模型设为 GPT/Gemini，但用户说明这些模型不可用。可用模型为 DeepSeek 和 Alibaba (Qwen) 系列。

## 需要修改的项目

### Agents (通用代理)

| Agent | 当前主模型 | 改为 | 说明 |
|-------|-----------|------|------|
| hephaestus | `opencode/gpt-5.5` ❌ | `opencode/deepseek-v4-flash-free` ✅ | 代码生成 |
| oracle | `opencode/gpt-5.5` ❌ | `opencode/deepseek-v4-flash-free` ✅ | 高 IQ 推理 |
| multimodal-looker | `opencode/gpt-5.5` ❌ | `opencode/deepseek-v4-flash-free` ✅ | 多模态 |
| momus | `opencode/gpt-5.5` ❌ | `opencode/deepseek-v4-flash-free` ✅ | 计划审查 |

### Categories (任务类别) — 与计划直接相关

| Category | 当前主模型 | 改为 | 计划中的用途 |
|----------|-----------|------|-------------|
| deep | `opencode/gpt-5.5` ❌ | `opencode/deepseek-v4-flash-free` ✅ | Task 2,6,8,9,10,11,12 |
| visual-engineering | `opencode/gemini-3.1-pro` ❌ | `opencode/deepseek-v4-flash-free` ✅ | Task 5,7,F2 |
| ultrabrain | `opencode/gpt-5.5` ❌ | `opencode/deepseek-v4-flash-free` ✅ | (备用) |
| artistry | `opencode/gemini-3.1-pro` ❌ | `opencode/deepseek-v4-flash-free` ✅ | (备用) |
| quick | `opencode/gpt-5.4-mini` ❌ | `opencode/deepseek-v4-flash-free` ✅ | Task 1,3 |
| writing | `opencode/gemini-3-flash` ❌ | `opencode/deepseek-v4-flash-free` ✅ | Task 4,F4 |

### 不需要修改的

| Category | 当前模型 | 说明 |
|----------|---------|------|
| unspecified-low | `opencode/deepseek-v4-flash-free` ✅ | 已正确 |
| unspecified-high | `opencode/deepseek-v4-flash-free` ✅ | 已正确 |
| sisyphus | `opencode/deepseek-v4-flash-free` ✅ | 已正确 |
| sisyphus-junior | `opencode/deepseek-v4-flash-free` ✅ | 已正确 |
| explore | `opencode/deepseek-v4-flash-free` ✅ | 已正确 |
| prometheus | `opencode/deepseek-v4-flash-free` ✅ | 已正确 |
| metis | `opencode/deepseek-v4-flash-free` ✅ | 已正确 |
| atlas | `opencode/deepseek-v4-flash-free` ✅ | 已正确 |
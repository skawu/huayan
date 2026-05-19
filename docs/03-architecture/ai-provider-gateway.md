# AI Provider Gateway 配置模型

> Status: planning
> Maintainer: Project Owner
> Last updated: 2026-05-19
> 关联：#321

## 概述

AI Provider Gateway 是 Huayan AI 工程助手的模型接入层。它提供统一的 OpenAI-compatible HTTP API 配置模型，使工程助手可接入不同大模型提供商。

本规范仅定义配置模型和接口边界，不包含真实模型调用实现。

## 设计原则

1. **不内置推理** — Gateway 仅提供 API 接入，不内置任何大模型推理引擎。
2. **OpenAI-compatible** — 配置格式与 OpenAI API 兼容，可直接使用 OpenAI / Azure OpenAI / local LLM 等端点。
3. **无密钥泄露** — API Key 等敏感配置仅通过环境变量注入，不写入工程文件或仓库。
4. **轻量配置** — 最小配置只需 endpoint + model name，其余可选。

## 配置模型

### AIProviderConfig

| 字段 | 类型 | 必需 | 说明 |
|------|------|------|------|
| endpoint | string | ✅ | API 端点 URL（如 `https://api.openai.com/v1`） |
| model | string | ✅ | 模型名称（如 `gpt-4o`, `deepseek-chat`） |
| apiKeyEnv | string | | 环境变量名称，用于读取 API Key（如 `OPENAI_API_KEY`） |
| maxTokens | int | | 每次请求最大 token 数，默认 4096 |
| temperature | double | | 采样温度，0.0-2.0，默认 0.7 |
| timeoutMs | int | | 请求超时（毫秒），默认 30000 |
| retryCount | int | | 失败重试次数，默认 3 |
| organization | string | | OpenAI 组织 ID（可选） |
| extraHeaders | object | | 额外 HTTP 头部（可选） |

### 示例

```json
{
  "provider": {
    "endpoint": "https://api.openai.com/v1",
    "model": "gpt-4o",
    "apiKeyEnv": "OPENAI_API_KEY",
    "maxTokens": 4096,
    "temperature": 0.7,
    "timeoutMs": 30000,
    "retryCount": 3
  }
}
```

### 环境变量注入

```bash
# API Key 通过环境变量注入，不写入仓库
export OPENAI_API_KEY="sk-..."
export HUAYAN_AI_ENDPOINT="https://api.openai.com/v1"
export HUAYAN_AI_MODEL="gpt-4o"
```

## 接口边界

### POST /v1/chat/completions

Gateway 暴露 OpenAI-compatible chat completion 接口：

- 请求格式：OpenAI ChatCompletion 请求（messages, model, temperature, max_tokens）
- 响应格式：OpenAI ChatCompletion 响应（choices, usage）
- 认证：Bearer token（从 apiKeyEnv 读取）

### 支持的模型提供商

| 提供商 | endpoint 示例 | 兼容性 |
|--------|--------------|--------|
| OpenAI | `https://api.openai.com/v1` | ✅ 原生 |
| Azure OpenAI | `https://{resource}.openai.azure.com` | ✅ 配置 endpoint |
| DeepSeek | `https://api.deepseek.com/v1` | ✅ OpenAI-compatible |
| Local LLM (ollama) | `http://localhost:11434/v1` | ✅ OpenAI-compatible |
| Local LLM (llama.cpp) | `http://localhost:8080/v1` | ✅ OpenAI-compatible |

## 与工程助手的关系

AI Provider Gateway 是工程助手的底层依赖。上层组件（ContextBuilder、ToolRegistry）通过 Gateway 调用模型，不直接管理模型连接。

```text
ContextBuilder → (构建上下文) → Provider Gateway → LLM API
                                      ↑
ToolRegistry → (注册工具) ────────────┘
```

## 当前状态

- 设计文档：✅ 本文件
- 配置模型：planning
- HTTP 客户端：未实现
- 真实模型调用：未实现

## 不做范围

- 不实现真实 HTTP 客户端
- 不提交 API Key
- 不内置模型推理
- 不接入具体厂商 SDK

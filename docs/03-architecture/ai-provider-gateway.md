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
2. **默认兼容** — 配置格式默认对齐 OpenAI ChatCompletion 接口，各 provider 可声明 baseUrl / pathPrefix / authMode 差异。
3. **无密钥泄露** — API Key 等敏感配置仅通过环境变量注入，不写入工程文件或仓库。
4. **可插拔** — Provider 类型可配置，支持替换默认 endpoint 适配不同厂商。
5. **轻量配置** — 最小配置只需 endpoint + model name，其余可选。

## 配置模型

### AIProviderConfig

| 字段 | 类型 | 必需 | 说明 |
|------|------|------|------|
| providerType | string | | 提供商类型：`openai` / `azure` / `deepseek` / `generic`，默认 `openai` |
| baseUrl | string | ✅ | API 基础 URL（如 `https://api.openai.com` / `https://{resource}.openai.azure.com`） |
| pathPrefix | string | | API 路径前缀（Azure OpenAI 可能为 `/openai`，默认 `/v1`） |
| model | string | ✅ | 模型名称（如 `gpt-4o`, `deepseek-chat`） |
| authMode | string | | 认证模式：`bearer` / `apiKey`，默认 `bearer` |
| apiKeyHeaderName | string | | API Key 头部名称（Azure 通常为 `api-key`，默认 `Authorization`） |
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
    "providerType": "openai",
    "baseUrl": "https://api.openai.com",
    "pathPrefix": "/v1",
    "model": "gpt-4o",
    "authMode": "bearer",
    "apiKeyEnv": "OPENAI_API_KEY",
    "maxTokens": 4096,
    "temperature": 0.7,
    "timeoutMs": 30000,
    "retryCount": 3
  }
}
```

Azure OpenAI 示例：

```json
{
  "provider": {
    "providerType": "azure",
    "baseUrl": "https://my-resource.openai.azure.com",
    "pathPrefix": "/openai/deployments/gpt-4o",
    "authMode": "apiKey",
    "apiKeyHeaderName": "api-key",
    "apiKeyEnv": "AZURE_OPENAI_KEY",
    "model": "gpt-4o",
    "maxTokens": 4096,
    "temperature": 0.7
  }
}
```

### 环境变量注入

```bash
# API Key 通过环境变量注入，不写入仓库
export OPENAI_API_KEY="sk-..."
export HUAYAN_AI_BASE_URL="https://api.openai.com"
export HUAYAN_AI_PATH_PREFIX="/v1"
export HUAYAN_AI_MODEL="gpt-4o"
```

## 接口边界

### POST /v1/chat/completions

Gateway 暴露 OpenAI-compatible chat completion 接口：

- 请求格式：OpenAI ChatCompletion 请求（messages, model, temperature, max_tokens）
- 响应格式：OpenAI ChatCompletion 响应（choices, usage）
- 认证：Bearer token（从 apiKeyEnv 读取）

### 支持的模型提供商

| 提供商 | baseUrl 示例 | pathPrefix | authMode |
|--------|--------------|-----------|----------|
| OpenAI | `https://api.openai.com` | `/v1/chat/completions` | bearer |
| Azure OpenAI | `https://{resource}.openai.azure.com` | `/openai/deployments/{model}/chat/completions?api-version=YYYY-MM-DD` | apiKey（header: `api-key`） |
| DeepSeek | `https://api.deepseek.com` | `/v1/chat/completions` | bearer |
| Local LLM (ollama) | `http://localhost:11434` | `/v1/chat/completions` | 无（配置为空） |
| Local LLM (llama.cpp) | `http://localhost:8080` | `/v1/chat/completions` | 无（配置为空） |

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

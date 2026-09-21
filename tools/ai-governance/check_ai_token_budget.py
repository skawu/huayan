#!/usr/bin/env python3
"""
DeepSeek TUI Token 预算闸门检查脚本

检查 token 消耗是否超出预算阈值，并计算人民币费用。

Usage:
    python tools/ai-governance/check_ai_token_budget.py --input 50000 --output 10000 --model deepseek-v4-flash --budget M
    python tools/ai-governance/check_ai_token_budget.py --total 200000 --model deepseek-v4-pro --budget M
"""

import sys as _sys

# I5（#2745 门禁分治 E）：只读检查器不得生成 __pycache__ 字节码（否则自我触发 R031）。
_sys.dont_write_bytecode = True
import argparse
import json
import os
import sys

CONFIG_PATH = os.path.join(os.path.dirname(__file__), "token_budget.example.json")


def load_config():
    try:
        with open(CONFIG_PATH) as f:
            return json.load(f)
    except (FileNotFoundError, json.JSONDecodeError) as e:
        print("## AI 成本报告 / AI Cost Report")
        print(f"- 状态 status: error")
        print(f"- 错误 error: 无法加载预算配置：{e}")
        sys.exit(2)


def main():
    parser = argparse.ArgumentParser(description="DeepSeek TUI Token 预算闸门检查")
    parser.add_argument("--input", type=int, default=None)
    parser.add_argument("--output", type=int, default=None)
    parser.add_argument("--total", type=int, default=None)
    parser.add_argument("--model", required=True)
    parser.add_argument("--budget", required=True, choices=["S", "M", "L", "XL"])
    args = parser.parse_args()

    config = load_config()
    budget = config["budget_limits"].get(args.budget)

    # 模型检查
    pricing = config["model_pricing"].get(args.model)
    if not pricing:
        print("## AI 成本报告 / AI Cost Report")
        print(f"- 状态 status: error")
        print(f"- 错误 error: 模型 \"{args.model}\" 未在配置中找到，请检查模型名称")
        print(f"- 使用模型 model: {args.model}")
        print(f"- Token 预算 token_budget: {args.budget}")
        print(f"- 用量来源 usage_source: unavailable")
        print(f"- 是否超预算 over_budget: unknown")
        print(f"- 说明 cost_note: 无法获取模型单价，跳过费用计算")
        sys.exit(2)

    # 拆分模式
    if args.total is not None:
        total_tokens = args.total
        input_unknown = True
        output_unknown = True
        over_input = False
        # total-only: 保守估算（全按 input 单价）
        usd_cost = total_tokens / 1_000_000 * pricing["input_price_per_1m"]
        cny_cost = usd_cost * config["usd_cny_rate"]
        over_total = total_tokens > budget["max_total_tokens"]
        note_parts = []
        if over_total:
            note_parts.append(f"total_tokens {total_tokens} > {budget['max_total_tokens']}")
    else:
        input_tokens = args.input or 0
        output_tokens = args.output or 0
        total_tokens = input_tokens + output_tokens
        input_unknown = False
        output_unknown = False
        usd_cost = (input_tokens / 1_000_000 * pricing["input_price_per_1m"] +
                    output_tokens / 1_000_000 * pricing["output_price_per_1m"])
        cny_cost = usd_cost * config["usd_cny_rate"]
        over_input = input_tokens > budget["max_input_tokens"]
        over_total = total_tokens > budget["max_total_tokens"]
        note_parts = []
        if over_input:
            note_parts.append(f"input_tokens {input_tokens} > {budget['max_input_tokens']}")
        if over_total:
            note_parts.append(f"total_tokens {total_tokens} > {budget['max_total_tokens']}")

    over_budget = "yes" if (over_input or over_total) else "no"
    status = "over_budget" if over_budget == "yes" else "ok"
    notes = []
    if note_parts:
        notes.append("；".join(note_parts))
    if input_unknown:
        notes.append("input/output 拆分不可用，以 total 按 input 单价保守估算")
    if not notes:
        notes.append("预算合规")
    note = "；".join(notes)

    print("## AI 成本报告 / AI Cost Report")
    print(f"- 状态 status: {status}")
    if input_unknown:
        print(f"- 输入 tokens input_tokens: unknown（仅提供 total）")
    else:
        print(f"- 输入 tokens input_tokens: {input_tokens}")
    if output_unknown:
        print(f"- 输出 tokens output_tokens: unknown（仅提供 total）")
    else:
        print(f"- 输出 tokens output_tokens: {output_tokens}")
    print(f"- 总 tokens total_tokens: {total_tokens}")
    print(f"- Token 预算 token_budget: {args.budget}")
    print(f"- 使用模型 model: {args.model}")
    print(f"- 单价来源 unit_price_source: config")
    print(f"- 预估美元费用 usd_cost: ${usd_cost:.4f}")
    print(f"- 美元人民币汇率 usd_cny_rate: {config['usd_cny_rate']}")
    print(f"- 预估人民币费用 cny_cost: ¥{cny_cost:.4f}")
    print(f"- 是否超预算 over_budget: {over_budget}")
    print(f"- 说明 cost_note: {note}")

    if over_budget == "yes":
        print()
        print("⚠️ 超出预算！建议：停止扩大上下文、切换短格式回写、必要时回写 blocked: token-budget-exceeded")
        sys.exit(1)
    else:
        sys.exit(0)


if __name__ == "__main__":
    main()

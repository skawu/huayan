#!/usr/bin/env python3
"""
DeepSeek TUI Token 预算闸门检查脚本

检查 token 消耗是否超出预算阈值，并计算人民币费用。

Usage:
    python tools/ai-governance/check_ai_token_budget.py --input 50000 --output 10000 --model deepseek-v4-flash --budget M
    python tools/ai-governance/check_ai_token_budget.py --total 180000 --model deepseek-v4-pro --budget L
"""

import argparse
import json
import os
import sys

CONFIG_PATH = os.path.join(os.path.dirname(__file__), "token_budget.example.json")


def load_config():
    """加载预算配置。"""
    with open(CONFIG_PATH) as f:
        return json.load(f)


def check_budget(input_tokens, output_tokens, model, budget_level, config):
    """检查 token 消耗是否超出预算。"""
    budget = config["budget_limits"].get(budget_level)
    if not budget:
        return {"over_budget": "unknown", "error": f"Unknown budget level: {budget_level}"}

    pricing = config["model_pricing"].get(model)
    if not pricing:
        return {"over_budget": "unknown", "error": f"Unknown model: {model}"}

    total_tokens = input_tokens + output_tokens
    usd_cost = (input_tokens / 1_000_000 * pricing["input_price_per_1m"] +
                output_tokens / 1_000_000 * pricing["output_price_per_1m"])
    usd_cny_rate = config["usd_cny_rate"]
    cny_cost = usd_cost * usd_cny_rate

    over_input = input_tokens > budget["max_input_tokens"]
    over_total = total_tokens > budget["max_total_tokens"]

    if over_input or over_total:
        over_budget = "yes"
        note_parts = []
        if over_input:
            note_parts.append(f"input_tokens {input_tokens} > {budget['max_input_tokens']}")
        if over_total:
            note_parts.append(f"total_tokens {total_tokens} > {budget['max_total_tokens']}")
        note = "; ".join(note_parts)
    else:
        over_budget = "no"
        note = ""

    return {
        "over_budget": over_budget,
        "input_tokens": input_tokens,
        "output_tokens": output_tokens,
        "total_tokens": total_tokens,
        "budget_level": budget_level,
        "model": model,
        "usd_cost": round(usd_cost, 4),
        "usd_cny_rate": usd_cny_rate,
        "cny_cost": round(cny_cost, 4),
        "note": note,
    }


def main():
    parser = argparse.ArgumentParser(description="DeepSeek TUI Token 预算闸门检查")
    parser.add_argument("--input", type=int, default=0, help="输入 tokens")
    parser.add_argument("--output", type=int, default=0, help="输出 tokens")
    parser.add_argument("--total", type=int, help="总 tokens（替代 input+output）")
    parser.add_argument("--model", required=True, help="模型名称")
    parser.add_argument("--budget", required=True, choices=["S", "M", "L", "XL"], help="Token 预算级别")
    args = parser.parse_args()

    config = load_config()

    if args.total is not None:
        input_tokens = args.total
        output_tokens = 0
    else:
        input_tokens = args.input
        output_tokens = args.output

    result = check_budget(input_tokens, output_tokens, args.model, args.budget, config)

    print("## AI 成本报告 / AI Cost Report")
    print(f"- 用量来源 usage_source: estimated")
    print(f"- 使用模型 model: {args.model}")
    print(f"- 输入 tokens input_tokens: {result['input_tokens']}")
    print(f"- 输出 tokens output_tokens: {result['output_tokens']}")
    print(f"- 总 tokens total_tokens: {result['total_tokens']}")
    print(f"- Token 预算 token_budget: {result['budget_level']}")
    print(f"- 预估美元费用 usd_cost: ${result['usd_cost']}")
    print(f"- 美元人民币汇率 usd_cny_rate: {result['usd_cny_rate']}")
    print(f"- 预估人民币费用 cny_cost: ¥{result['cny_cost']}")
    print(f"- 是否超预算 over_budget: {result['over_budget']}")

    if result.get("note"):
        print(f"- 说明 cost_note: {result['note']}")
    if result.get("error"):
        print(f"- 错误 error: {result['error']}")

    if result["over_budget"] == "yes":
        print("\n⚠️ 超出预算！建议：停止扩大上下文、切换短格式回写、必要时回写 blocked: token-budget-exceeded")
        sys.exit(1)
    else:
        print("\n✅ 预算合规")
        sys.exit(0)


if __name__ == "__main__":
    main()

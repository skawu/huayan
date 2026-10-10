#!/usr/bin/env python3
"""Owner Gate 企业微信通知发送脚本。

用法:
  # 本地 dry-run，不发送
  python tools/ai-governance/notify_wecom_owner_gate.py --dry-run

  # 发送测试通知（需设置环境变量 WECOM_OWNER_GATE_WEBHOOK）
  python tools/ai-governance/notify_wecom_owner_gate.py \
    --project "Huayan" \
    --object "PR #126" \
    --status "blocked" \
    --reason "PR body shell injection risk" \
    --url "https://github.com/skawu/huayan/pull/126" \
    --action "review"
"""

from __future__ import annotations

import argparse
from datetime import datetime
import json
import os
import sys
import urllib.request


def build_payload(
    project: str,
    object_: str,
    status: str,
    reason: str,
    url: str,
    action: str,
) -> dict:
    """构建企业微信 Markdown 消息 payload。"""
    return {
        "msgtype": "markdown",
        "markdown": {
            "content": (
                f"## Owner Gate 通知\n"
                f"> **项目**: {project}\n"
                f"> **对象**: {object_}\n"
                f"> **状态**: {status}\n"
                f"> **原因**: {reason}\n"
                f"> **链接**: [{url}]({url})\n"
                f"> **操作**: {action}\n"
                f"> **时间**: {datetime.now().isoformat()}\n"
            )
        },
    }


def dry_run_render(payload: dict) -> None:
    """打印 payload 不发送。"""
    print("#" * 60)
    print("# Dry-run: 以下消息将发送到企业微信")
    print("#" * 60)
    print(json.dumps(payload, ensure_ascii=False, indent=2))
    print("#" * 60)
    print("# 未发送。设置 WECOM_OWNER_GATE_WEBHOOK 后使用 --no-dry-run 发送。")
    print("#" * 60)


def resolve_webhook_url() -> str:
    """按优先级读取企业微信 webhook。"""
    return (
        os.environ.get("WECOM_OWNER_GATE_WEBHOOK")
        or os.environ.get("WECHAT_WORK_BOT_WEBHOOK")
        or os.environ.get("WECOM_WEBHOOK_URL")
        or ""
    )


def send_notification(payload: dict) -> bool:
    """发送 markdown 消息到企业微信 webhook。"""
    webhook_url = resolve_webhook_url()
    if not webhook_url:
        print(
            "ERROR: WECOM_OWNER_GATE_WEBHOOK is not configured. "
            "Fallbacks WECHAT_WORK_BOT_WEBHOOK / WECOM_WEBHOOK_URL are also empty.",
            file=sys.stderr,
        )
        return False

    data = json.dumps(payload).encode("utf-8")
    req = urllib.request.Request(
        webhook_url,
        data=data,
        method="POST",
        headers={"Content-Type": "application/json"},
    )
    try:
        resp = urllib.request.urlopen(req, timeout=15)
        result = json.loads(resp.read())
        if result.get("errcode") == 0:
            print("企业微信通知发送成功。")
            return True
        else:
            print(
                f"企业微信通知发送失败: errcode={result.get('errcode')}, "
                f"errmsg={result.get('errmsg', '')}",
                file=sys.stderr,
            )
            return False
    except urllib.error.HTTPError as exc:
        print(f"HTTP 请求失败: {exc.code} {exc.reason}", file=sys.stderr)
        return False
    except urllib.error.URLError as exc:
        print(f"网络请求失败: {exc.reason}", file=sys.stderr)
        return False


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Owner Gate 企业微信通知发送脚本"
    )
    parser.add_argument("--dry-run", action="store_true", default=True,
                        help="Dry-run 模式，只渲染不发送（默认）")
    parser.add_argument("--no-dry-run", action="store_false", dest="dry_run",
                        help="实际发送消息")
    parser.add_argument("--project", default="Huayan",
                        help="项目名称（默认: Huayan）")
    parser.add_argument("--object", default="dry-run",
                        help="通知对象，例如 PR #126 / Issue #119")
    parser.add_argument("--status", default="pending",
                        choices=["pending", "blocked", "ready", "completed"],
                        help="当前状态")
    parser.add_argument("--reason", default="",
                        help="触发原因说明")
    parser.add_argument("--url", default="",
                        help="GitHub 链接")
    parser.add_argument("--action", default="review", choices=["review", "approve", "reject", "notify"],
                        help="期望操作")

    args = parser.parse_args()

    payload = build_payload(
        project=args.project,
        object_=args.object,
        status=args.status,
        reason=args.reason,
        url=args.url,
        action=args.action,
    )

    if args.dry_run:
        dry_run_render(payload)
        return 0

    return 0 if send_notification(payload) else 1


if __name__ == "__main__":
    raise SystemExit(main())

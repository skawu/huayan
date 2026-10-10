"""Send Huayan Owner Gate notifications to WeCom."""

from __future__ import annotations

import argparse
import json
import os
import sys
import urllib.error
import urllib.request


def _post_json(webhook_url: str, payload: dict) -> dict:
    data = json.dumps(payload, ensure_ascii=False).encode("utf-8")
    request = urllib.request.Request(
        webhook_url,
        data=data,
        headers={"Content-Type": "application/json"},
        method="POST",
    )
    try:
        with urllib.request.urlopen(request, timeout=15) as response:
            body = response.read().decode("utf-8", errors="replace")
            if response.status >= 400:
                raise RuntimeError(f"HTTP {response.status}: {body[:200]}")
            return json.loads(body or "{}")
    except urllib.error.HTTPError as exc:
        body = exc.read().decode("utf-8", errors="replace")
        raise RuntimeError(f"HTTP {exc.code}: {body[:200]}") from exc
    except urllib.error.URLError as exc:
        raise RuntimeError(f"request failed: {exc.reason}") from exc


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--message-file", required=True)
    parser.add_argument("--dry-run", action="store_true", help="Render payload to stdout instead of sending")
    args = parser.parse_args()

    mention_mobile = os.environ.get("WECOM_MENTION_MOBILE", "").strip()

    message = open(args.message_file, "r", encoding="utf-8").read()
    markdown_payload = {"msgtype": "markdown", "markdown": {"content": message}}

    if args.dry_run:
        print("=== DRY RUN: WeCom markdown payload ===")
        print(json.dumps(markdown_payload, ensure_ascii=False, indent=2))
        print("=== END DRY RUN ===")
        return 0

    webhook_url = (
        os.environ.get("WECOM_OWNER_GATE_WEBHOOK", "").strip()
        or os.environ.get("WECHAT_WORK_BOT_WEBHOOK", "").strip()
        or os.environ.get("WECOM_WEBHOOK_URL", "").strip()
    )

    if not webhook_url:
        print(
            "WECHAT_WORK_BOT_WEBHOOK is not configured. "
            "WECOM_WEBHOOK_URL is accepted only as a compatibility fallback.",
            file=sys.stderr,
        )
        return 2

    try:
        result = _post_json(webhook_url, markdown_payload)
        if result.get("errcode") not in (None, 0):
            print(
                f"WeCom markdown notification failed: errcode={result.get('errcode')} "
                f"errmsg={str(result.get('errmsg', ''))[:200]}",
                file=sys.stderr,
            )
            return 1

        if mention_mobile:
            text_payload = {
                "msgtype": "text",
                "text": {
                    "content": "Huayan Owner Gate 需要负责人处理，请查看上一条通知。",
                    "mentioned_mobile_list": [mention_mobile],
                },
            }
            text_result = _post_json(webhook_url, text_payload)
            if text_result.get("errcode") not in (None, 0):
                print(
                    f"WeCom mention notification failed: errcode={text_result.get('errcode')} "
                    f"errmsg={str(text_result.get('errmsg', ''))[:200]}",
                    file=sys.stderr,
                )
                return 1
    except Exception as exc:  # noqa: BLE001 - must not leak webhook.
        print(f"WeCom notification failed: {exc}", file=sys.stderr)
        return 1

    print("WeCom notification sent.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

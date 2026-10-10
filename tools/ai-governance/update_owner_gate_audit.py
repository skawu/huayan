"""Check and write Huayan Owner Gate notification audit comments."""

from __future__ import annotations

import argparse
import json
import subprocess
import sys
from datetime import datetime, timezone

MARKER = "<!-- huayan:owner-gate-wecom-notified:v1 -->"


def _run_gh(args: list[str], *, input_text: str | None = None) -> str:
    completed = subprocess.run(
        ["gh", *args],
        input=input_text,
        text=True,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        check=False,
    )
    if completed.returncode != 0:
        raise RuntimeError(completed.stderr.strip() or "gh command failed")
    return completed.stdout


def _list_comments(repo: str, number: str) -> list[dict]:
    output = _run_gh(
        [
            "api",
            f"repos/{repo}/issues/{number}/comments",
            "--paginate",
            "--slurp",
        ]
    )
    if not output.strip():
        return []
    data = json.loads(output)
    if data and all(isinstance(page, list) for page in data):
        return [comment for page in data for comment in page]
    return data


def _has_existing_gate(comments: list[dict], gate_type: str) -> bool:
    gate_line = f"gate_type: {gate_type}"
    for comment in comments:
        body = comment.get("body") or ""
        if MARKER in body and gate_line in body:
            return True
    return False


def _record_comment(repo: str, number: str, gate_type: str, target_url: str) -> None:
    notified_at = datetime.now(timezone.utc).isoformat()
    body = "\n".join(
        [
            MARKER,
            "",
            "## Owner Gate WeCom Notification Audit",
            "",
            f"- gate_type: {gate_type}",
            f"- notified_at: {notified_at}",
            "- notification_channel: wecom",
            f"- target_url: {target_url}",
            "",
            "## 负责人处理方式",
            "",
            "负责人可在本 Issue / PR 下回复：",
            "",
            "```text",
            "/approve      同意继续",
            "/rework       要求返工",
            "/pause        暂停任务",
            "/scope-change 调整范围",
            "/human        转人工处理",
            "```",
            "",
            "本轮只写入可复制指令模板，不解析命令，不实现企业微信回调服务。",
        ]
    )
    _run_gh(
        [
            "api",
            f"repos/{repo}/issues/{number}/comments",
            "-f",
            f"body={body}",
        ]
    )


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--repo", required=True)
    parser.add_argument("--target-number", required=True)
    parser.add_argument("--gate-type", required=True)
    parser.add_argument("--target-url", required=True)
    parser.add_argument("--reason", default="")
    parser.add_argument("--mode", choices=["check", "record"], required=True)
    args = parser.parse_args()

    try:
        force = "force" in args.reason.lower()
        comments = _list_comments(args.repo, args.target_number)
        existing = _has_existing_gate(comments, args.gate_type)

        if args.mode == "check":
            result = {
                "should_skip": bool(existing and not force),
                "existing": existing,
                "force": force,
                "marker": MARKER,
                "gate_type": args.gate_type,
            }
            print(json.dumps(result, ensure_ascii=False, indent=2))
            return 0

        if existing and not force:
            print("Existing owner gate audit comment found; skip record.")
            return 0

        _record_comment(args.repo, args.target_number, args.gate_type, args.target_url)
        print("Owner gate audit comment written.")
        return 0
    except Exception as exc:  # noqa: BLE001 - CLI should surface clear errors.
        print(f"update_owner_gate_audit.py failed: {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())

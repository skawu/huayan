"""Classify whether an Issue or PR label event should notify the owner.

The script intentionally uses only the Python standard library so it can run
inside GitHub Actions without extra dependency installation.
"""

from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path


def _parse_policy(path: Path) -> dict:
    """Parse the small policy YAML subset used by owner-gate-policy.yml."""
    gates: dict[str, dict] = {}
    silent_labels: list[str] = []
    current_gate: str | None = None
    current_key: str | None = None
    in_silent = False

    for raw_line in path.read_text(encoding="utf-8").splitlines():
        line = raw_line.split("#", 1)[0].rstrip()
        if not line.strip():
            continue

        stripped = line.strip()
        indent = len(line) - len(line.lstrip(" "))

        if indent == 0 and stripped == "owner_gates:":
            in_silent = False
            current_gate = None
            continue
        if indent == 0 and stripped == "silent_labels:":
            in_silent = True
            current_gate = None
            current_key = None
            continue

        if in_silent:
            if stripped.startswith("- "):
                silent_labels.append(stripped[2:].strip().strip('"'))
            continue

        if indent == 2 and stripped.endswith(":"):
            current_gate = stripped[:-1]
            gates[current_gate] = {"labels": []}
            current_key = None
            continue

        if current_gate is None:
            continue

        if indent == 4 and ":" in stripped:
            key, value = stripped.split(":", 1)
            key = key.strip()
            value = value.strip()
            current_key = key
            if key != "labels":
                gates[current_gate][key] = value.strip('"')
            continue

        if indent == 6 and current_key == "labels" and stripped.startswith("- "):
            gates[current_gate]["labels"].append(stripped[2:].strip().strip('"'))

    return {"owner_gates": gates, "silent_labels": silent_labels}


def _load_body(args: argparse.Namespace) -> str:
    if args.body_file:
        return Path(args.body_file).read_text(encoding="utf-8", errors="replace")
    return args.body or ""


def _normalise_labels(labels_json: str) -> list[str]:
    if not labels_json:
        return []
    data = json.loads(labels_json)
    labels: list[str] = []
    for item in data:
        if isinstance(item, str):
            labels.append(item)
        elif isinstance(item, dict) and "name" in item:
            labels.append(str(item["name"]))
    return sorted(set(labels))


def _build_notification_body(
    *,
    notification_title: str,
    gate_type: str,
    target_type: str,
    target_number: str,
    title: str,
    labels: list[str],
    gate_reason: str,
    target_url: str,
) -> str:
    display_type = "PR" if target_type == "pr" else "Issue"
    return "\n".join(
        [
            f"【Huayan｜{notification_title}】",
            "",
            "项目名：Huayan",
            f"通知类型：{notification_title}",
            f"对象：{display_type} #{target_number}",
            f"标题：{title}",
            f"当前标签：{', '.join(labels) if labels else '无'}",
            f"触发原因：{gate_reason}",
            "",
            "AI 判断摘要：",
            "该对象命中 Owner Gate 规则，属于普通 AI 静默自治不应越权推进的关键节点，需要负责人确认。",
            "",
            "建议负责人处理方式：",
            "1. 同意继续",
            "2. 要求返工",
            "3. 调整范围",
            "4. 暂停任务",
            "5. 转人工处理",
            "",
            "可复制 GitHub 指令模板（请在对应 Issue / PR 评论区回复）：",
            "```text",
            "/approve      同意继续",
            "/rework       要求返工",
            "/pause        暂停任务",
            "/scope-change 调整范围",
            "/human        转人工处理",
            "```",
            "",
            "GitHub 处理入口：",
            target_url,
        ]
    )


def classify(args: argparse.Namespace) -> dict:
    policy = _parse_policy(Path(args.policy))
    labels = _normalise_labels(args.labels)
    label_set = set(labels)
    event_label = args.event_label or ""
    reason = args.reason or ""
    _ = _load_body(args)

    for gate_type, gate in policy["owner_gates"].items():
        gate_labels = set(gate.get("labels", []))
        matched = sorted(label_set & gate_labels)
        if event_label in gate_labels and event_label not in matched:
            matched.append(event_label)
        if matched:
            gate_reason = f"命中 Owner Gate 标签：{', '.join(matched)}"
            notification_title = gate.get("title", "Owner attention required")
            return {
                "should_notify": True,
                "gate_type": gate_type,
                "gate_reason": gate_reason,
                "severity": gate.get("severity", "high"),
                "silent_reason": "",
                "notification_title": notification_title,
                "notification_body": _build_notification_body(
                    notification_title=notification_title,
                    gate_type=gate_type,
                    target_type=args.target_type,
                    target_number=args.target_number,
                    title=args.title,
                    labels=labels,
                    gate_reason=gate_reason,
                    target_url=args.target_url,
                ),
            }

    if args.manual and reason:
        gate_type = "manual"
        gate_reason = f"workflow_dispatch 手动触发：{reason}"
        return {
            "should_notify": True,
            "gate_type": gate_type,
            "gate_reason": gate_reason,
            "severity": "manual",
            "silent_reason": "",
            "notification_title": "手动通知",
            "notification_body": _build_notification_body(
                notification_title="手动通知",
                gate_type=gate_type,
                target_type=args.target_type,
                target_number=args.target_number,
                title=args.title,
                labels=labels,
                gate_reason=gate_reason,
                target_url=args.target_url,
            ),
        }

    silent = sorted(label_set & set(policy["silent_labels"]))
    silent_reason = (
        f"仅命中静默标签：{', '.join(silent)}" if silent else "未命中 Owner Gate 标签"
    )
    return {
        "should_notify": False,
        "gate_type": "",
        "gate_reason": "",
        "severity": "",
        "silent_reason": silent_reason,
        "notification_title": "",
        "notification_body": "",
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--policy", required=True)
    parser.add_argument("--target-type", choices=["issue", "pr"], required=True)
    parser.add_argument("--target-number", required=True)
    parser.add_argument("--title", required=True)
    parser.add_argument("--body", default="")
    parser.add_argument("--body-file")
    parser.add_argument("--labels", default="[]", help="JSON array of labels")
    parser.add_argument("--event-label", default="")
    parser.add_argument("--reason", default="")
    parser.add_argument("--target-url", required=True)
    parser.add_argument("--manual", action="store_true")
    args = parser.parse_args()

    try:
        result = classify(args)
    except Exception as exc:  # noqa: BLE001 - CLI should return clear errors.
        print(f"classify_owner_gate.py failed: {exc}", file=sys.stderr)
        return 1

    print(json.dumps(result, ensure_ascii=False, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

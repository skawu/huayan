from __future__ import annotations

from dataclasses import dataclass
from datetime import date
import json
import re
from typing import Any, Callable, Iterable


HEADING_RE = re.compile(r"^(#{1,6})\s+(.+?)\s*$")
BLOCKQUOTE_META_RE = re.compile(r"^>\s*([A-Za-z_][A-Za-z0-9_-]*)\s*:\s*(.*?)\s*$")
YAML_META_RE = re.compile(r"^([A-Za-z_][A-Za-z0-9_-]*)\s*:\s*(.*?)\s*$")


@dataclass(frozen=True)
class Metadata:
    values: dict[str, str]
    style: str
    end_line: int


def strip_fenced_code(text: str) -> str:
    output: list[str] = []
    in_fence = False
    marker = ""
    for line in text.splitlines():
        stripped = line.lstrip()
        if stripped.startswith(("```", "~~~")):
            current = stripped[:3]
            if not in_fence:
                in_fence = True
                marker = current
            elif current == marker:
                in_fence = False
                marker = ""
            output.append("")
            continue
        output.append("" if in_fence else line)
    return "\n".join(output)


def headings(text: str) -> list[str]:
    return [match.group(2).strip() for line in strip_fenced_code(text).splitlines() if (match := HEADING_RE.match(line))]


def has_heading(text: str, expected: str) -> bool:
    target = expected.strip().casefold()
    return any(item.casefold() == target for item in headings(text))


def section_text(text: str, aliases: Iterable[str]) -> str:
    aliases_folded = {alias.strip().casefold() for alias in aliases}
    lines = text.splitlines()
    start: int | None = None
    level = 0
    collected: list[str] = []
    for index, line in enumerate(lines):
        match = HEADING_RE.match(line)
        if start is None:
            if match and match.group(2).strip().casefold() in aliases_folded:
                start = index + 1
                level = len(match.group(1))
            continue
        if match and len(match.group(1)) <= level:
            break
        collected.append(line)
    return "\n".join(collected).strip() if start is not None else ""


def parse_metadata(text: str) -> Metadata:
    lines = text.splitlines()
    if not lines:
        return Metadata({}, "none", 0)
    if lines[0].strip() == "---":
        values: dict[str, str] = {}
        for index, line in enumerate(lines[1:], start=1):
            if line.strip() == "---":
                return Metadata(values, "yaml", index + 1)
            match = YAML_META_RE.match(line)
            if match:
                values[match.group(1)] = match.group(2).strip().strip('"\'')
        return Metadata({}, "invalid-yaml", 0)
    values: dict[str, str] = {}
    start = 0
    first_heading = HEADING_RE.match(lines[0]) if lines else None
    if first_heading and len(first_heading.group(1)) == 1:
        start = 1
    while start < len(lines) and not lines[start].strip():
        start += 1
    consumed = 0
    for index in range(start, len(lines)):
        match = BLOCKQUOTE_META_RE.match(lines[index])
        if not match:
            break
        values[match.group(1)] = match.group(2).strip().strip('"\'')
        consumed = index + 1
    return Metadata(values, "blockquote" if values else "none", consumed)


FENCE_JSON_RE = re.compile(r"```json\s*(\{.*?\})\s*```", re.DOTALL)


def read_canonical_records(comments, *, marker: str, payload_key: str,
                           validate: Callable[[dict], Any],
                           ) -> tuple[bool, list[dict]]:
    """The ONE reader for canonical ``<marker> + ```json + payload_key`` records.

    A marker-carrying but broken comment (duplicate marker, unreadable fence,
    wrong payload key, schema-invalid payload) returns ``readable=False``
    instead of being silently skipped: present-but-broken facts fail closed.

    Validators may return a canonicalized dict projection.  When they do, that
    projection is the in-memory record consumed downstream; validators that
    return ``None`` keep the historical validate-only behavior.  This is the
    single read-old/normalize seam for append-only canonical records.
    """
    out: list[dict] = []
    readable = True
    for comment in comments or ():
        body = str((comment or {}).get("body") or "")
        hits = [m.start() for m in re.finditer(re.escape(marker), body)]
        if not hits:
            continue
        fence = (None if len(hits) > 1
                 else FENCE_JSON_RE.search(body[hits[0]:]))
        if not fence:
            readable = False
            continue
        try:
            data = json.loads(fence.group(1))[payload_key]
            validated = validate(data)
            if isinstance(validated, dict):
                data = validated
        except (json.JSONDecodeError, KeyError, TypeError, ValueError,
                RuntimeError):
            readable = False
            continue
        out.append(data)
    return readable, out


def render_canonical_record(marker: str, payload_key: str, data: dict) -> str:
    """The ONE renderer for canonical marker + fenced JSON records."""
    return (f"{marker}\n```json\n"
            + json.dumps({payload_key: data}, ensure_ascii=False, indent=2,
                         sort_keys=True)
            + "\n```")


def valid_iso_date(value: str) -> bool:
    try:
        date.fromisoformat(value)
    except ValueError:
        return False
    return True

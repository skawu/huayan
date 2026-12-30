#!/usr/bin/env python3
"""Narrow Designer-only PR eligibility and explicit result verdict.

This does not replace the general CI classification. Only a trusted base
revision of this file may grant a reduced scope; all other changes retain the
existing classification. No new or renamed source is eligible by implication.
"""
from __future__ import annotations

import argparse
import json
import os
import re
import subprocess
from pathlib import Path

# This pilot is intentionally an exact list, not a directory/resource glob.
# Runtime embeds Designer QML via the shared resources.qrc.
PILOT_PATHS = frozenset({
    b"apps/designer/src/projectdocumentcontroller.cpp",
    b"apps/designer/src/projectdocumentcontroller.h",
    b"apps/designer/tests/tst_designer_validation.cpp",
})
SHA1 = re.compile(rb"[0-9a-f]{40}")
FULL_QT = ["desktop-core", "designer", "runtime-minimal"]
DESIGNER_QT = ["desktop-core", "designer"]


def eligible_raw(raw: bytes) -> bool:
    """Accept only actual content modifications of existing regular pilot files.

    git diff --raw --no-abbrev --no-renames -z records are header NUL path NUL.
    A rename is represented as D/A because rename detection is disabled.
    """
    if not raw or not raw.endswith(b"\0"):
        return False
    fields = raw[:-1].split(b"\0")
    if len(fields) % 2:
        return False
    seen: set[bytes] = set()
    for header, path in zip(fields[::2], fields[1::2]):
        parts = header.split()
        if len(parts) != 5:
            return False
        old_mode, new_mode, old_blob, new_blob, status = parts
        if (old_mode != b":100644" or new_mode != b"100644" or status != b"M"
                or SHA1.fullmatch(old_blob) is None or SHA1.fullmatch(new_blob) is None
                or old_blob == new_blob or old_blob == b"0" * 40 or new_blob == b"0" * 40
                or path not in PILOT_PATHS or path in seen):
            return False
        seen.add(path)
    return bool(seen)


def eligible_revision(event: str, base_ref: str, base: str, head: str,
                      cwd: str | Path = ".") -> bool:
    if (event != "pull_request" or base_ref != "develop"
            or SHA1.fullmatch(base.encode()) is None
            or SHA1.fullmatch(head.encode()) is None):
        return False
    try:
        subprocess.run(["git", "merge-base", "--is-ancestor", base, head],
                       cwd=cwd, check=True, stdout=subprocess.DEVNULL,
                       stderr=subprocess.DEVNULL, timeout=15)
        raw = subprocess.check_output(
            ["git", "diff", "--raw", "--no-abbrev", "--no-renames",
             "--no-ext-diff", "-z", base, head, "--"],
            cwd=cwd, stderr=subprocess.DEVNULL, timeout=15,
        )
    except (OSError, subprocess.CalledProcessError, subprocess.TimeoutExpired):
        return False
    return eligible_raw(raw)


def verify_scope_results(values: dict[str, str]) -> list[str]:
    """No expected build may be skipped, cancelled or failed.

    Job results are GitHub's actual needs.<job>.result values, including
    aggregate matrix jobs. The exact, nonempty scope plan is checked separately
    so an accidentally truncated matrix cannot masquerade as success.
    """
    failures: list[str] = []
    run = values.get("RUN_BUILD", "")
    docs = values.get("DOCS_ONLY", "")
    designer = values.get("DESIGNER_ONLY", "")
    event = values.get("EVENT_NAME", "")
    base_ref = values.get("BASE_REF", "")
    full_input = values.get("FULL_MATRIX_INPUT", "")
    if (run not in {"true", "false"} or docs not in {"true", "false"}
            or designer not in {"true", "false"}
            or (run == "true") == (docs == "true")):
        failures.append("invalid or contradictory classification outputs")
    if event not in {"pull_request", "push", "workflow_dispatch"}:
        failures.append("unknown CI event")
    if full_input not in {"", "false", "true"} or (full_input == "true" and event != "workflow_dispatch"):
        failures.append("invalid full_matrix input")
    manual_full = event == "workflow_dispatch" and full_input == "true"
    if manual_full and (run != "true" or designer != "false"):
        failures.append("manual full verification was reduced")
    if designer == "true" and (run != "true" or event != "pull_request"
                               or base_ref != "develop"):
        failures.append("reduced matrix outside allowed develop PR")
    try:
        qt_scopes = json.loads(values.get("QT_SCOPES", ""))
    except json.JSONDecodeError:
        qt_scopes = None
    expected_qt = DESIGNER_QT if designer == "true" else FULL_QT
    if qt_scopes != expected_qt:
        failures.append("unexpected, missing or truncated Qt matrix scope plan")

    expected = {"CLASSIFY_RESULT": "success", "LIGHT_RESULT": "success"}
    for job in ("LINUX_QT_RESULT", "MSVC_QT_RESULT", "MINGW_QT_RESULT"):
        expected[job] = "success" if run == "true" else "skipped"
    std_expected = "success" if run == "true" and designer == "false" else "skipped"
    expected["LINUX_STD_RESULT"] = std_expected
    expected["WINDOWS_STD_RESULT"] = std_expected
    expected["FULL_PLATFORM_RESULT"] = "success" if manual_full else "skipped"
    for job, want in expected.items():
        actual = values.get(job, "")
        if actual != want:
            failures.append(f"{job}: expected {want}, observed {actual or 'missing'}")
    return failures


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="command", required=True)
    eligibility = sub.add_parser("eligibility")
    eligibility.add_argument("--event", required=True)
    eligibility.add_argument("--base-ref", required=True)
    eligibility.add_argument("--base", required=True)
    eligibility.add_argument("--head", required=True)
    sub.add_parser("verdict")
    args = parser.parse_args()
    if args.command == "eligibility":
        print("designer-only" if eligible_revision(
            args.event, args.base_ref, args.base, args.head
        ) else "full")
        return 0

    values = dict(os.environ)
    failures = verify_scope_results(values)
    if failures:
        for item in failures:
            print(f"CI scope verdict: FAIL: {item}")
        return 1
    if values["DESIGNER_ONLY"] == "true":
        print("CI scope verdict: the three Qt matrix group results succeeded for the "
              "planned six Designer/desktop-core cells; nine unrelated cells intentionally "
              "not run (not test passes).")
    elif values["RUN_BUILD"] == "false":
        print("CI scope verdict: repository checks successful; "
              "existing docs-only build omission is intentional (not test passes).")
    else:
        print("CI scope verdict: the five build matrix group results succeeded "
              "for the planned fifteen normal build cells.")
    if values["FULL_PLATFORM_RESULT"] == "success":
        print("CI scope verdict: the explicitly requested full-platform matrix group "
              "result succeeded for the planned three cells.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

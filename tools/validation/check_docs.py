#!/usr/bin/env python3
"""Huayan Docs Anti-Regression Check.

Usage:
    python tools/validation/check_docs.py

Checks:
1. docs/ directory whitelist: only allowed top-level directories
2. Status header presence in canonical docs (skipping operational subtrees)
"""

import os
import re
import sys

DOCS_ROOT = "docs"

# Allowed top-level directories in docs/
ALLOWED_DIRS = {
    "documentation-map.md",
    "README.md",
    "00-project", "01-product", "02-roadmap", "03-architecture",
    "04-development", "05-ai-project-os", "06-design", "07-release",
    "08-records", "09-archive", "archive",
    # Superseded directories with valid README markers (migration period)
    "product", "design", "release", "developer", "architecture",
    "project-brain", "ai-governance", "epics", "roles", "user",
    "07-audits", "02-architecture", "03-design", "06-epics",
    # Other existing top-level roots
    "records", "schema",
}

# Known operational subtrees that are exempt from status-header checks.
# These directories contain reference docs, skill definitions, or operational
# configuration files, not canonical project documentation.
# Known operational subtrees exempt from status-header checks.
# Paths are relative to DOCS_ROOT (e.g. "05-ai-project-os/skills").
EXEMPT_SUBTREES = {
    "05-ai-project-os/skills",
    "04-development/agent-profiles",
    "04-development/dependencies",
    "07-audits",
    "archive",
    "schema",
    "records",
}


def check_directory_whitelist():
    """Check that only allowed directories exist under docs/."""
    errors = []
    try:
        entries = os.listdir(DOCS_ROOT)
    except FileNotFoundError:
        return ["docs/ directory not found"]

    for entry in entries:
        if entry.startswith("."):
            continue
        full = os.path.join(DOCS_ROOT, entry)
        is_dir = os.path.isdir(full)
        key = entry if is_dir else entry

        if is_dir:
            if key not in ALLOWED_DIRS:
                errors.append(f"Unexpected directory: {full}/")
        else:
            if key not in ALLOWED_DIRS:
                errors.append(f"Unexpected file: {full}")

    return errors


def check_status_headers():
    """Check that canonical .md files in numbered directories have Status headers.

    Skips known operational subtrees (skills/, agent-profiles/, dependencies/,
    audits/, archive/, schema/, records/) and README.md files.
    """
    errors = []
    warnings = []
    numbered_dirs = [d for d in ALLOWED_DIRS if re.match(r"^\d{2}", d)]

    for root, dirs, files in os.walk(DOCS_ROOT):
        rel = os.path.relpath(root, DOCS_ROOT)
        if rel == ".":
            continue
        top_dir = rel.split(os.sep)[0]
        if top_dir not in numbered_dirs and top_dir != "05-ai-project-os":
            continue

        # Skip exempt subtrees
        if rel in EXEMPT_SUBTREES or any(rel.startswith(e) for e in EXEMPT_SUBTREES):
            continue

        for f in files:
            if not f.endswith(".md") or f == "README.md":
                continue
            if top_dir == "archive":
                continue

            fpath = os.path.join(root, f)
            try:
                with open(fpath, encoding="utf-8") as fh:
                    content = fh.read(500)
                if not re.search(r">\s*Status:\s*\w+", content):
                    # Determine if this is a canonical doc or operational
                    warnings.append(f"Missing Status header: {fpath}")

            except Exception as e:
                errors.append(f"Error reading {fpath}: {e}")

    return errors, warnings


def main():
    dir_errors = check_directory_whitelist()
    header_errors, header_warnings = check_status_headers()

    all_pass = True
    if dir_errors:
        all_pass = False
        print("=== Directory whitelist FAILED ===")
        for e in dir_errors:
            print(f"  - {e}")

    if header_errors:
        all_pass = False
        print("=== Status header errors (blocking) ===")
        for e in header_errors:
            print(f"  - {e}")

    if header_warnings:
        print("=== Status header warnings (non-blocking) ===")
        for w in header_warnings:
            print(f"  - {w}")

    if all_pass:
        print("\nDocs check PASSED")
        sys.exit(0)
    else:
        print("\nDocs check FAILED")
        sys.exit(1)


if __name__ == "__main__":
    main()

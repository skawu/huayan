#!/usr/bin/env python3
"""Huayan Docs Anti-Regression Check.

Usage:
    python tools/validation/check_docs.py

Checks:
1. docs/ directory whitelist: only allowed top-level directories
2. Status header presence in canonical docs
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
    """Check that .md files in numbered directories have Status headers."""
    errors = []
    numbered_dirs = [d for d in ALLOWED_DIRS if re.match(r"^\d{2}", d)]
    
    for root, dirs, files in os.walk(DOCS_ROOT):
        # Only check numbered directories
        rel = os.path.relpath(root, DOCS_ROOT)
        if rel == ".":
            continue
        top_dir = rel.split(os.sep)[0]
        if top_dir not in numbered_dirs and top_dir != "05-ai-project-os":
            continue
        
        for f in files:
            if not f.endswith(".md") or f == "README.md":
                continue
            if top_dir == "archive":
                continue
            
            fpath = os.path.join(root, f)
            try:
                with open(fpath) as fh:
                    content = fh.read(500)
                if not re.search(r">\s*Status:\s*\w+", content):
                    errors.append(f"Missing Status header: {fpath}")
            except Exception as e:
                errors.append(f"Error reading {fpath}: {e}")
    
    return errors

def main():
    errors = []
    errors.extend(check_directory_whitelist())
    errors.extend(check_status_headers())
    
    if errors:
        print("Docs check FAILED:")
        for e in errors:
            print(f"  - {e}")
        sys.exit(1)
    else:
        print("Docs check PASSED")
        sys.exit(0)

if __name__ == "__main__":
    main()

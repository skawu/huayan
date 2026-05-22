#!/usr/bin/env python3
"""
V0.1 Local Validation Script

Usage:
    python tools/validation/validate_v0_1.py [--build-dir BUILD_DIR] [--base BASE]

Runs the standard V0.1 pre-PR validation suite:
  1. git diff $BASE...HEAD --check (PR diff whitespace check, default origin/main)
  2. git diff --check (working tree check, optional via --working-tree)
  3. Text encoding check
  4. CMake build (if --build-dir provided)
  5. CTest (if --build-dir provided)

Exit code: 0 if all checks pass, 1 if any check fails.
"""

import argparse
import subprocess
import sys
import os


def run_command(cmd, description):
    print(f"\n=== {description} ===")
    print(f"$ {' '.join(cmd)}")
    result = subprocess.run(cmd, capture_output=False)
    if result.returncode != 0:
        print(f"FAILED: {description}")
    return result.returncode


def main():
    parser = argparse.ArgumentParser(description="V0.1 Local Validation Script")
    parser.add_argument("--build-dir", default=None,
                        help="Path to CMake build directory (enables build + ctest)")
    parser.add_argument("--base", default="origin/main",
                        help="Git base ref for PR diff check (default: origin/main)")
    parser.add_argument("--working-tree", action="store_true",
                        help="Also check working tree via git diff --check")
    args = parser.parse_args()

    exit_code = 0

    # Check 1: git diff BASE...HEAD --check (PR diff vs base)
    ret = run_command(
        ["git", "diff", f"{args.base}...HEAD", "--check"],
        f"Git PR diff whitespace check (base: {args.base})"
    )
    exit_code |= ret

    # Check 2: git diff --check (working tree, optional)
    if args.working_tree:
        ret = run_command(
            ["git", "diff", "--check"],
            "Git working tree whitespace check"
        )
        exit_code |= ret
    exit_code |= ret

    # Check 3: Text encoding
    script_dir = os.path.dirname(os.path.abspath(__file__))
    encoding_script = os.path.join(script_dir, "..", "ai-governance", "check_text_encoding.py")
    encoding_script = os.path.normpath(encoding_script)
    if os.path.exists(encoding_script):
        ret = run_command(
            [sys.executable, encoding_script],
            "Text encoding check"
        )
        exit_code |= ret
    else:
        print(f"WARNING: {encoding_script} not found, skipping")

    # Check 4: CMake build
    if args.build_dir:
        ret = run_command(
            ["cmake", "--build", args.build_dir, "--parallel"],
            "CMake build"
        )
        exit_code |= ret

        # Check 5: CTest
        ret = run_command(
            ["ctest", "--test-dir", args.build_dir, "--output-on-failure"],
            "CTest"
        )
        exit_code |= ret
    else:
        print("\n=== CMake build + CTest (skipped, use --build-dir) ===")

    print(f"\n{'=' * 40}")
    if exit_code == 0:
        print("All checks passed.")
    else:
        print(f"Some checks failed (exit code={exit_code}).")
    return exit_code


if __name__ == "__main__":
    sys.exit(main())

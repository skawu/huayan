#!/usr/bin/env python3
"""
V1.0.0.0 Local Validation Script

Usage:
    python tools/validation/validate_v1_0_0.py [--build-dir BUILD_DIR]

Runs V1.0 pre-release validation:
  1. CMake build (if --build-dir provided)
  2. CTest (if --build-dir provided)
  3. Text encoding check
  4. Example project validation (≥3 bindings + ≥1 action per sample)
  5. Install + packaging verification
  6. Offscreen launch smoke test

Exit code: 0 if all checks pass.
"""

import argparse
import json
import os
import subprocess
import sys


def check(description, ok, detail=""):
    """Print check result and return 0/1."""
    status = "PASS" if ok else "FAIL"
    print(f"  [{status}] {description}")
    if detail:
        print(f"         {detail}")
    return 0 if ok else 1


def run_command(cmd, description, timeout=300):
    print(f"\n=== {description} ===")
    print(f"$ {' '.join(cmd)}")
    try:
        result = subprocess.run(cmd, capture_output=True, text=True, timeout=timeout)
        print(result.stdout[-500:] if len(result.stdout) > 500 else result.stdout)
        if result.returncode != 0:
            print(result.stderr[-300:] if len(result.stderr) > 300 else result.stderr)
            print(f"FAILED: {description} (exit code {result.returncode})")
        return result.returncode
    except subprocess.TimeoutExpired:
        print(f"TIMEOUT: {description}")
        return 1


def validate_examples(root_dir):
    """Validate all .hy projects in examples/projects/v1/."""
    errors = 0
    example_dir = os.path.join(root_dir, "examples", "projects", "v1")
    if not os.path.isdir(example_dir):
        return check("Example projects directory found", False, f"not found: {example_dir}")

    hy_files = []
    for f in os.listdir(example_dir):
        if f.endswith(".hy"):
            hy_files.append(os.path.join(example_dir, f))
    scenario_dir = os.path.join(example_dir, "scenarios")
    if os.path.isdir(scenario_dir):
        for f in os.listdir(scenario_dir):
            if f.endswith(".hy"):
                hy_files.append(os.path.join(scenario_dir, f))

    if not hy_files:
        return check("Example .hy files exist", False, "no .hy files found")
    errors += check(f"Found {len(hy_files)} example project(s)", True)

    # V1.0 gate: ≥3 bindings + ≥1 action per sample
    for fp in hy_files:
        try:
            with open(fp) as f:
                doc = json.load(f)
        except (json.JSONDecodeError, OSError) as e:
            errors += check(f"Valid JSON: {os.path.basename(fp)}", False, str(e))
            continue

        proj = doc.get("project", doc)
        schema_ver = proj.get("schemaVersion", proj.get("schemaVersion", "missing"))
        errors += check(f"  schemaVersion={schema_ver}", schema_ver == "1.0.0",
                        f"file={os.path.basename(fp)}")

        pages = proj.get("pages", [])
        total_items = sum(len(p.get("items", [])) for p in pages)
        total_bindings = sum(len(it.get("bindingModels", [])) for p in pages for it in p.get("items", []))
        total_actions = sum(len(it.get("actionModels", [])) for p in pages for it in p.get("items", []))
        tags_count = len(proj.get("tags", []))

        is_baseline = os.path.basename(fp) == "huayan-v1-baseline.hy"
        is_mining = "mining" in os.path.basename(fp)
        # Scenarios need ≥3 bindings + ≥1 action; baseline and mining have higher targets
        if is_baseline:
            errors += check(f"  {os.path.basename(fp)}: {len(pages)}p {total_items}i {total_bindings}b {total_actions}a {tags_count}t tags",
                            total_items >= 10 and total_bindings >= 15,
                            "baseline: need ≥10 items, ≥15 bindings")
        elif is_mining:
            errors += check(f"  {os.path.basename(fp)}: {len(pages)}p {total_items}i {total_bindings}b {total_actions}a {tags_count}t tags",
                            total_items >= 10 and total_bindings >= 5 and total_actions >= 3,
                            "mining: need ≥10 items, ≥5 bindings, ≥3 actions")
        else:
            # Scenario: need ≥3 bindings + ≥1 action
            errors += check(f"  {os.path.basename(fp)}: {len(pages)}p {total_items}i {total_bindings}b {total_actions}a {tags_count}t tags",
                            total_bindings >= 3 and total_actions >= 1,
                            "scenario: need ≥3 bindings, ≥1 action")

    return errors


def validate_assets(root_dir):
    """Check release assets per release-assets-v1.md."""
    errors = 0
    # 1. Example files
    errors += check("Baseline: huayan-v1-baseline.hy",
                    os.path.isfile(os.path.join(root_dir, "examples", "projects", "v1", "huayan-v1-baseline.hy")))

    scenarios_dir = os.path.join(root_dir, "examples", "projects", "v1", "scenarios")
    scenario_count = len([f for f in os.listdir(scenarios_dir) if f.endswith(".hy")]) if os.path.isdir(scenarios_dir) else 0
    errors += check(f"Scenarios: ≥5 .hy files", scenario_count >= 5, f"found {scenario_count}")

    errors += check("Mining template: mining-deep-template.hy",
                    os.path.isfile(os.path.join(root_dir, "examples", "projects", "v1", "mining-deep-template.hy")))

    # 2. Docs
    errors += check("Docs: sample-projects-v1.md",
                    os.path.isfile(os.path.join(root_dir, "docs", "user", "sample-projects-v1.md")))
    errors += check("Docs: quick-start-from-package-v1.md",
                    os.path.isfile(os.path.join(root_dir, "docs", "user", "quick-start-from-package-v1.md")))

    # 3. README_CN
    errors += check("README_CN.md at root",
                    os.path.isfile(os.path.join(root_dir, "README_CN.md")))

    return errors


def main():
    parser = argparse.ArgumentParser(description="V1.0.0.0 Local Validation Script")
    parser.add_argument("--build-dir", default=None,
                        help="Path to CMake build directory (enables build + ctest + packaging)")
    args = parser.parse_args()
    root_dir = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
    exit_code = 0

    print("=" * 60)
    print("V1.0.0.0 Local Validation")
    print("=" * 60)

    # Section 1: Build + Test
    print("\n── Build & Test ──")
    if args.build_dir:
        ret = run_command(["cmake", "--build", args.build_dir], "CMake build", timeout=600)
        exit_code += check("CMake build passes", ret == 0)

        ret = run_command(["ctest", "--test-dir", args.build_dir, "--output-on-failure"],
                          "CTest", timeout=120)
        exit_code += check("All CTest pass", ret == 0)
    else:
        print("  SKIP (no --build-dir)")

    # Section 2: Encoding check
    print("\n── Encoding Check ──")
    ret = run_command([sys.executable,
                       os.path.join(root_dir, "tools", "ai-governance", "check_text_encoding.py")],
                      "Text encoding check", timeout=30)
    exit_code += check("Encoding check passes", ret == 0)

    # Section 3: Example validation
    print("\n── Example Validation ──")
    exit_code += validate_examples(root_dir)

    # Section 4: Release assets
    print("\n── Release Assets ──")
    exit_code += validate_assets(root_dir)

    # Section 5: Offscreen smoke (if build-dir provided)
    print("\n── Offscreen Smoke ──")
    if args.build_dir:
        bin_dir = os.path.join(args.build_dir, "bin") if args.build_dir else os.path.join(root_dir, "build", "bin")
        runtime_bin = os.path.join(bin_dir, "SCADARuntime")
        designer_bin = os.path.join(bin_dir, "SCADADesigner")

        baseline = os.path.join(root_dir, "examples", "projects", "v1", "huayan-v1-baseline.hy")
        if os.path.isfile(runtime_bin) and os.path.isfile(baseline):
            ret = run_command(
                ["timeout", "8", "env", "QT_QPA_PLATFORM=offscreen", runtime_bin, "--project", baseline],
                "Runtime offscreen smoke (baseline)", timeout=15
            )
            exit_code += check("Runtime loads baseline project", ret in (0, 124))
        else:
            print("  SKIP Runtime smoke (binary or project missing)")

        if os.path.isfile(designer_bin):
            ret = run_command(
                ["timeout", "5", "env", "QT_QPA_PLATFORM=offscreen", designer_bin],
                "Designer offscreen smoke", timeout=10
            )
            exit_code += check("Designer launches", ret in (0, 124))
        else:
            print("  SKIP Designer smoke (binary missing)")

        # Mining template smoke
        mining = os.path.join(root_dir, "examples", "projects", "v1", "mining-deep-template.hy")
        if os.path.isfile(runtime_bin) and os.path.isfile(mining):
            ret = run_command(
                ["timeout", "8", "env", "QT_QPA_PLATFORM=offscreen", runtime_bin, "--project", mining],
                "Runtime offscreen smoke (mining template)", timeout=15
            )
            exit_code += check("Runtime loads mining template", ret in (0, 124))
    else:
        print("  SKIP (no --build-dir)")

    # Section 6: Packaging verification
    print("\n── Packaging ──")
    if args.build_dir:
        deb_path = os.path.join(args.build_dir, "HuayanSCADA-1.0.0.0-Linux.deb")
        tgz_path = os.path.join(args.build_dir, "HuayanSCADA-1.0.0.0-Linux.tar.gz")
        deb_ok = os.path.isfile(deb_path)
        tgz_ok = os.path.isfile(tgz_path)
        if not deb_ok or not tgz_ok:
            ret = run_command(["cpack", "-G", "DEB;TGZ", "--config",
                               os.path.join(args.build_dir, "CPackConfig.cmake")],
                              "CPack DEB+TGZ", timeout=120)
            deb_ok = ret == 0 or os.path.isfile(deb_path)
            tgz_ok = ret == 0 or os.path.isfile(tgz_path)
        exit_code += check("DEB package exists", os.path.isfile(deb_path))
        exit_code += check("TGZ package exists", os.path.isfile(tgz_path))
        if os.path.isfile(deb_path):
            size_mb = os.path.getsize(deb_path) / (1024 * 1024)
            exit_code += check(f"DEB size ({size_mb:.1f} MB)", size_mb > 10)
    else:
        print("  SKIP (no --build-dir)")

    # Summary
    print("\n" + "=" * 60)
    total = exit_code
    if total == 0:
        print("ALL CHECKS PASSED")
    else:
        print(f"{total} CHECK(S) FAILED")
    print("=" * 60)
    return 1 if total > 0 else 0


if __name__ == "__main__":
    sys.exit(main())

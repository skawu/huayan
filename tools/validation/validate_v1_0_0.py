#!/usr/bin/env python3
"""
Huayan 工程数据 / 契约验证门禁（validate_v1_0_0）
================================================

验证「可保存 / 可恢复 / 可验证」闭环的 **数据层与契约层**：

  VERIFY  : 全部 .hy 工业工程必须合法 JSON；canonical 例**严格**通过
            schemas/project-document.schema.json（契约 1.0.0，
            additionalProperties:false）；
            legacy 例结构完整（pages / items / bindings / actions / tags）。
  SAVE    : 由 C++ 单元测试把关（test_engineering_project_atomic_commit 等），
            在本工具中以 INFO 声明，不重复实现。
  RESTORE : 由 C++ 单元测试把关（test_engineering_project_reader /
            test_engineering_project_legacy_converter 等）；传入 --build-dir 时
            额外对 Runtime/Designer 作 offscreen 恢复冒烟。
  USE     : 传入 --build-dir 时，对 Designer/Runtime 作 offscreen 启动/加载冒烟。

这是一份**构建体系外、由 CI / `ctest -L validate` 显式执行**的校验脚本
（与 D11 既定的 Python 校验脚本同源），不进入 build.cmd verify 的 CMake 原生阶段，
以保证 verify 链不依赖 Python。

退出码： 0 = 全部（非跳过）检查通过。
"""

import argparse
import json
import os
import subprocess
import sys


def check(description, ok, detail=""):
    """打印单条检查结果，返回 0/1。"""
    status = "PASS" if ok else "FAIL"
    print(f"  [{status}] {description}")
    if detail:
        print(f"         {detail}")
    return 0 if ok else 1


def find_hy_files(root_dir):
    """遍历 examples/projects/，收集 .hy 工程文件。

    排除： IEC61499 模型夹具（tests/iec61499，另一套格式）、archive、build。
    """
    example_dir = os.path.join(root_dir, "examples", "projects")
    out = []
    if not os.path.isdir(example_dir):
        return out
    for dp, dirs, files in os.walk(example_dir):
        rel = os.path.relpath(dp, root_dir).replace("\\", "/")
        if "iec61499" in rel.split("/") or "archive" in rel.split("/"):
            dirs[:] = []
            continue
        for f in files:
            if f.endswith(".hy"):
                out.append(os.path.join(dp, f))
    return sorted(out)


def classify(doc):
    """canonical 文档含顶层 `content`（数据/呈现/监控模型）；否则判为 legacy。"""
    return "canonical" if ("content" in doc and "metadata" in doc) else "legacy"


def load_schema(schema_dir):
    path = os.path.join(schema_dir, "project-document.schema.json")
    if not os.path.isfile(path):
        return None, f"schema 缺失: {path}"
    try:
        with open(path, encoding="utf-8") as f:
            return json.load(f), None
    except Exception as e:  # noqa: BLE001
        return None, f"schema 读取失败: {e}"


def validate_canonical(doc, schema):
    """canonical 严格校验（jsonschema，draft-04）。缺失 jsonschema 时返回 ('skip', msg)。"""
    try:
        import jsonschema  # type: ignore
        from jsonschema import Draft4Validator  # type: ignore
    except Exception:  # noqa: BLE001
        return "skip", "jsonschema 未安装，跳过 canonical 严格校验（CI 应安装）"
    try:
        Draft4Validator(schema).validate(doc)
        return "ok", ""
    except Exception as e:  # noqa: BLE001
        return "fail", str(e)


def validate_legacy(doc, path):
    """legacy 结构完整性校验。返回 (ok, detail)。

    legacy .hy 顶层为 `{documentVersion, documentType, storageFormat, project{...}}`，
    工程字段（projectId/schemaVersion/name/pages/items/...）位于 `project` 子对象内。
    """
    proj = doc.get("project", doc) if isinstance(doc, dict) else {}
    problems = []
    for key in ("projectId", "schemaVersion", "name", "pages"):
        if key not in proj:
            problems.append(f"缺少字段 project.{key}")
    raw_pages = proj.get("pages")
    if "pages" in proj and not isinstance(raw_pages, list):
        problems.append("project.pages 不是数组")
    pages = raw_pages if isinstance(raw_pages, list) else []
    n_items = n_bind = n_act = 0
    for p in pages:
        if not isinstance(p, dict):
            problems.append("page 不是对象")
            continue
        items = p.get("items")
        if not isinstance(items, list):
            problems.append(f"page {p.get('pageId', '?')} 的 items 不是数组")
            continue
        for it in items:
            if not isinstance(it, dict):
                continue
            n_items += 1
            n_bind += len(it.get("bindingModels", []) or [])
            n_act += len(it.get("actionModels", []) or [])
    tags = len(proj.get("tags", []) or [])
    detail = f"{len(pages)}p {n_items}i {n_bind}b {n_act}a {tags}t tags"
    return (len(problems) == 0), (detail if not problems else "; ".join(problems) + " | " + detail)


def validate_examples(root_dir):
    """校验全部 .hy：canonical 严格 schema + legacy 结构。返回错误计数。"""
    errors = 0
    hy_files = find_hy_files(root_dir)
    if not hy_files:
        return check("发现 .hy 工程文件", False, "examples/projects 下无任何 .hy")
    total = len(hy_files)
    n_canonical = n_legacy = 0
    verticals = set()
    print(f"\n── VERIFY · 工程数据校验（共 {total} 个 .hy）──────────────")
    schema_dir = os.path.join(root_dir, "schemas")
    schema, schema_err = load_schema(schema_dir)
    if schema_err:
        errors += check("加载 project-document.schema.json", False, schema_err)

    for fp in hy_files:
        rel = os.path.relpath(fp, root_dir).replace("\\", "/")
        # 行业垂直：取 examples/projects 之后的第一段目录名
        parts = rel.split("/")
        if len(parts) > 3:
            verticals.add(parts[2])
        try:
            with open(fp, encoding="utf-8") as f:
                doc = json.load(f)
        except Exception as e:  # noqa: BLE001
            errors += check(f"合法 JSON: {rel}", False, str(e))
            continue

        kind = classify(doc)
        if kind == "canonical":
            n_canonical += 1
            if schema is None:
                errors += check(f"canonical 例: {rel}", False, "schema 不可用，无法严格校验")
                continue
            state, detail = validate_canonical(doc, schema)
            if state == "ok":
                errors += check(f"canonical 严格 schema 通过: {rel}", True)
            elif state == "skip":
                print(f"  [SKIP] canonical 严格 schema: {rel} — {detail}")
            else:
                errors += check(f"canonical 严格 schema 通过: {rel}", False, detail[:400])
        else:
            n_legacy += 1
            ok, detail = validate_legacy(doc, rel)
            errors += check(f"legacy 结构完整: {rel}", ok, detail)

    print(f"\n  ── 覆盖度：共 {total} 个（canonical {n_canonical} / legacy {n_legacy}），"
          f"行业垂直 {len(verticals)} 类：{', '.join(sorted(verticals)) or '—'}")
    errors += check("至少存在 1 个 canonical 例（契约基线）", n_canonical >= 1,
                    f"canonical={n_canonical}")
    return errors


def encoding_check(root_dir):
    """轻量 UTF-8 校验：.hy 工程文件必须可解码为 UTF-8。返回错误计数。"""
    errors = 0
    print("\n── VERIFY · 文本编码（UTF-8）────────────────────────────")
    hy_files = find_hy_files(root_dir)
    bad = 0
    for fp in hy_files:
        rel = os.path.relpath(fp, root_dir).replace("\\", "/")
        try:
            with open(fp, encoding="utf-8") as f:
                f.read()
        except UnicodeDecodeError as e:
            bad += 1
            errors += check(f"UTF-8 解码: {rel}", False, str(e))
    if bad == 0:
        errors += check(f"全部 {len(hy_files)} 个 .hy 为合法 UTF-8", True)
    return errors


def run_command(cmd, description, timeout=300):
    print(f"\n=== {description} ===")
    print(f"$ {' '.join(cmd)}")
    try:
        result = subprocess.run(cmd, capture_output=True, text=True, timeout=timeout)
        out = (result.stdout or "") + (result.stderr or "")
        print(out[-600:] if len(out) > 600 else out)
        return result.returncode
    except subprocess.TimeoutExpired:
        print("TIMEOUT")
        return 1
    except FileNotFoundError as e:
        print(f"SKIP: {e}")
        return 0


def platform_suffix():
    return ".exe" if sys.platform.startswith("win") else ""


def smoke_with_build_dir(root_dir, build_dir):
    """传入 --build-dir 时：offscreen 冒烟 Runtime/Designer（恢复/使用）。"""
    errors = 0
    suffix = platform_suffix()
    bin_dir = os.path.join(build_dir, "bin")
    runtime = os.path.join(bin_dir, "HuayanRuntime" + suffix)
    designer = os.path.join(bin_dir, "HuayanDesigner" + suffix)
    canonical = os.path.join(root_dir, "examples", "projects",
                             "pump-station-monitoring-canonical.hy")

    print("\n── RESTORE · Runtime offscreen 恢复冒烟 ──────────────────")
    if os.path.isfile(runtime) and os.path.isfile(canonical):
        env = dict(os.environ)
        env["QT_QPA_PLATFORM"] = "offscreen"
        # --datasource 解析 canonical 工程并提取数据源后退出
        ret = run_command([runtime, "--datasource", "-p", canonical],
                          "Runtime 加载 canonical 工程", timeout=30)
        errors += check("Runtime 恢复 canonical 工程", ret in (0, 124))
    else:
        print("  SKIP Runtime 冒烟（二进制或工程缺失）")

    print("\n── USE · Designer offscreen 启动冒烟 ─────────────────────")
    if os.path.isfile(designer):
        env = dict(os.environ)
        env["QT_QPA_PLATFORM"] = "offscreen"
        ret = run_command([designer], "Designer 启动", timeout=30)
        errors += check("Designer 启动", ret in (0, 124))
    else:
        print("  SKIP Designer 冒烟（二进制缺失）")
    return errors


def main():
    parser = argparse.ArgumentParser(description="Huayan 工程数据/契约验证门禁")
    parser.add_argument("--build-dir", default=None,
                        help="CMake 构建目录（提供则额外执行 offscreen 冒烟）")
    args = parser.parse_args()
    root_dir = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
    exit_code = 0

    print("=" * 64)
    print("Huayan 工程数据 / 契约验证门禁")
    print("=" * 64)

    print("\n── SAVE ─────────────────────────────────────────────────")
    print("  [INFO] 保存/原子提交由 C++ 单元测试把关：")
    print("         test_engineering_project_atomic_commit / physical_commit")
    print("         （build.cmd verify 的 contract 阶段运行）")

    exit_code += encoding_check(root_dir)
    exit_code += validate_examples(root_dir)

    if args.build_dir:
        exit_code += smoke_with_build_dir(root_dir, args.build_dir)
    else:
        print("\n── RESTORE / USE ─────────────────────────────────────")
        print("  [INFO] 未传 --build-dir：恢复/使用冒烟由 C++ 单元测试与")
        print("         `ctest -L contract` / Designer.Persistence.* 把关。")
        print("         传入 --build-dir 可对 Runtime/Designer 作 offscreen 冒烟。")

    print("\n" + "=" * 64)
    if exit_code == 0:
        print("ALL CHECKS PASSED")
    else:
        print(f"{exit_code} CHECK(S) FAILED")
    print("=" * 64)
    return 1 if exit_code > 0 else 0


if __name__ == "__main__":
    sys.exit(main())

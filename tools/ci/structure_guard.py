#!/usr/bin/env python3
"""Huayan repository structure guard.

自 `#2745` P1-5 / `#2836`（裁定 D58 取证 → D59=A / D60）起，本门禁除"必选/禁止目录"外，
还承担**与治理事实源的一致性校验**，以消除"第二套目录治理"——
历史上本文件硬编码的目录清单与 `tools/docs/rules.json` / `root-directory-manifest.json`
三方并存且互相矛盾，导致 `Structure Guard` 在 main 上**长期红灯**（每次 PR 均被同一失败阻塞）。

四项校验：
1. **必选/禁止目录**（原有能力）：`REQUIRED_DIRS` 必须存在；`FORBIDDEN_ROOT_DIRS` / `FORBIDDEN_PATHS` 不得存在。
2. **退役根冲突**：`REQUIRED_DIRS` / `FORBIDDEN_PATHS` 不得指向 `tools/docs/rules.json` 的
   `retired_roots` 或其子路径（实测曾要求 `docs/architecture`，而该路径被 `retired_roots` 明令禁止）。
3. **服务命名一致性**：`services/` 的一级目录必须形如 `hy-service-*`；`REQUIRED_DIRS` 中的服务条目必须存在
   （实测曾要求 `hy-runtime-service` 等**已废弃名**，而实际为 `hy-service-runtime-*`）。
4. **清单白名单一致性**：`REQUIRED_DIRS` 的一级段必须登记在
   `tools/project-gates/root-directory-manifest.json` 的 `directories[].name` 中
   （防止门禁要求治理未授权的目录）。`rules.json` / manifest 缺失 ⇒ fail-closed。
"""

from __future__ import annotations

import json
import re
import sys
from pathlib import Path


ROOT = Path(__file__).resolve().parents[2]

FORBIDDEN_ROOT_DIRS = {
    "designer": "Application entrypoints must live under apps/designer.",
    "runtime": "Application entrypoints must live under apps/runtime.",
    "core": "Reusable C++ modules must live under src/.",
    "gateways": "Gateway framework code must live under src/gateways.",
    "extensions": "Extension code must live under src/.",
    "integrations": "Integration code must live under src/ or deploy/.",
    "shared": "Shared code, QML, and resources must be split into src/common, apps/common, and assets.",
    "design-system": "Design system documents/assets must live under docs/06-design or assets/foundation.",
    "charts": "Helm charts must live under deploy/charts.",
}

FORBIDDEN_PATHS = {
    "src/i18n": "Qt application i18n code must live under apps/common/i18n.",
}

REQUIRED_DIRS = [
    "apps",
    "apps/common/i18n",
    "apps/common/qml",
    "apps/designer",
    "apps/runtime",
    "services",
    # 服务实现（命名口径：`hy-service-*`；#2836 D58/D59 由废弃名 hy-*-service 更正）
    "services/hy-service-adapter-modbus",
    "services/hy-service-adapter-mqtt",
    "services/hy-service-adapter-opcua",
    "services/hy-service-engineering-asset",
    "services/hy-service-engineering-deployment",
    "services/hy-service-engineering-package",
    "services/hy-service-engineering-project",
    "services/hy-service-engineering-release",
    "services/hy-service-governance-version",
    "services/hy-service-runtime-binding",
    "services/hy-service-runtime-engine",
    "services/hy-service-runtime-monitor",
    "services/hy-service-storage-history",
    "src",
    "src/foundation",
    "src/domain",
    "src/domain/include/huayan/domain/project",
    "src/domain/include/huayan/domain/tag",
    "src/application",
    "src/application/include/huayan/application/project",
    "src/application/include/huayan/application/tag",
    "src/infrastructure",
    "src/protocols",
    "src/runtime",
    "src/runtime/include/huayan/runtime/project",
    "src/runtime/include/huayan/runtime/session",
    "src/runtime/include/huayan/runtime/tag",
    "src/common",
    "src/contracts/services",
    "src/gateways",
    "src/gateways/include/huayan/gateway",
    "src/gateways/include/huayan/gateway/tag",
    "src/iec61499",
    "src/storage",
    "src/storage/include/huayan/storage",
    "src/storage/rustfs",
    "schemas",
    "schemas/project",
    "schemas/runtime",
    "schemas/gateway",
    "schemas/tag",
    "schemas/alarm",
    "schemas/storage",
    "deploy",
    "deploy/charts",
    "docs",
    "tests",
    "tools",
    "assets",
    # 现行资产布局（`assets/CATALOG.md` 三层体系 foundation → primitives → domains）；
    # 旧的 assets/resources 属 V1 布局（#2836 D58），不再作为必选项。
    "assets/foundation",
    "assets/primitives",
]

SERVICE_DIR_PATTERN = re.compile(r"^hy-service-[a-z0-9-]+$")


def _load_json(path: Path) -> tuple[dict | None, str | None]:
    """读取 JSON；失败返回 (None, 原因)。"""
    try:
        return json.loads(path.read_text(encoding="utf-8")), None
    except FileNotFoundError:
        return None, f"缺少治理事实源：{path.name}"
    except (OSError, json.JSONDecodeError) as detail:  # pragma: no cover - 环境异常
        return None, f"无法读取 {path.name}：{detail}"


def check_retired_conflicts(
    retired_roots: list[str], required: list[str], forbidden_paths: dict[str, str]
) -> list[str]:
    """校验：必选/禁止清单不得与治理事实源的 `retired_roots` 冲突。"""
    errors: list[str] = []
    retired = [r.rstrip("/") for r in retired_roots]

    def conflicts(candidate: str) -> str | None:
        for retired_root in retired:
            if candidate == retired_root or candidate.startswith(retired_root + "/"):
                return retired_root
        return None

    for entry in required:
        hit = conflicts(entry)
        if hit:
            errors.append(
                f"Required directory conflicts with retired root: {entry}/ (retired: {hit}/). "
                "必选项不得指向已退役路径（治理事实源：tools/docs/rules.json）。"
            )
    for entry in forbidden_paths:
        hit = conflicts(entry)
        if hit:
            errors.append(
                f"Forbidden path conflicts with retired root: {entry}/ (retired: {hit}/). "
                "禁止项与治理事实源冲突，会形成互相矛盾的双重约束。"
            )
    return errors


def check_service_naming(root: Path, required: list[str]) -> list[str]:
    """校验：`services/` 一级目录命名口径，以及必选服务条目真实存在。

    注意：必选服务条目"是否存在"由 `check_required_dirs` 统一判定；本函数只负责
    **命名一致性**与**清单中的服务项是否形如 `hy-service-*`**，避免废弃名回流。
    """
    errors: list[str] = []
    services_root = root / "services"
    if services_root.is_dir():
        for child in sorted(services_root.iterdir()):
            if not child.is_dir():
                continue
            if not SERVICE_DIR_PATTERN.match(child.name):
                errors.append(
                    f"Service directory naming violation: services/{child.name}/ "
                    "（服务目录必须形如 hy-service-*）"
                )
    for entry in required:
        parts = Path(entry).parts
        if len(parts) < 2 or parts[0] != "services":
            continue
        if not SERVICE_DIR_PATTERN.match(parts[1]):
            errors.append(
                f"Required service naming violation: {entry}/ "
                "（必选服务条目必须形如 services/hy-service-*）"
            )
    return errors


def check_manifest_allowlist(required: list[str], allowed_names: set[str]) -> list[str]:
    """校验：必选项的一级段必须登记在 root-directory-manifest 白名单内。"""
    errors: list[str] = []
    for entry in required:
        top = Path(entry).parts[0]
        if top not in allowed_names:
            errors.append(
                f"Required directory not allow-listed: {entry}/ "
                f"（一级目录 {top}/ 未登记于 root-directory-manifest.json）"
            )
    return errors


def check_required_dirs(root: Path, required: list[str]) -> list[str]:
    return [f"Required directory missing: {d}/" for d in required if not (root / d).is_dir()]


def check_forbidden(
    root: Path, forbidden_root_dirs: dict[str, str], forbidden_paths: dict[str, str]
) -> list[str]:
    errors: list[str] = []
    for dirname, reason in forbidden_root_dirs.items():
        if (root / dirname).exists():
            errors.append(f"Forbidden root directory exists: {dirname}/. {reason}")
    for dirname, reason in forbidden_paths.items():
        if (root / dirname).exists():
            errors.append(f"Forbidden path exists: {dirname}/. {reason}")
    return errors


def run_checks(
    root: Path,
    required: list[str],
    forbidden_root_dirs: dict[str, str],
    forbidden_paths: dict[str, str],
) -> list[str]:
    """执行全部校验；返回错误清单（空 = 通过）。"""
    errors: list[str] = []

    errors.extend(check_forbidden(root, forbidden_root_dirs, forbidden_paths))
    errors.extend(check_required_dirs(root, required))
    errors.extend(check_service_naming(root, required))

    rules, rules_error = _load_json(root / "tools" / "docs" / "rules.json")
    if rules_error:
        errors.append(f"Structure guard fail-closed：{rules_error}")
    else:
        errors.extend(check_retired_conflicts(rules.get("retired_roots", []), required, forbidden_paths))
        manifest_file = root / "tools" / "ai-governance" / "root-directory-manifest.json"
        manifest, manifest_error = _load_json(manifest_file)
        if manifest_error:
            errors.append(f"Structure guard fail-closed：{manifest_error}")
        else:
            names = {
                entry.get("name")
                for entry in manifest.get("directories", [])
                if isinstance(entry, dict) and entry.get("name")
            }
            errors.extend(check_manifest_allowlist(required, names))

    return errors


def main(root: Path | None = None) -> int:
    errors = run_checks(
        Path(root) if root is not None else ROOT,
        REQUIRED_DIRS,
        FORBIDDEN_ROOT_DIRS,
        FORBIDDEN_PATHS,
    )
    if errors:
        print("Huayan structure guard failed:")
        for error in errors:
            print(f"- {error}")
        return 1

    print("Huayan structure guard passed.")
    return 0


if __name__ == "__main__":
    sys.exit(main())

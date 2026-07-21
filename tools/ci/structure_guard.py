#!/usr/bin/env python3
"""Huayan repository structure guard."""

from __future__ import annotations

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
    "shared": "Shared code, QML, and resources must be split into src/qt-shared, apps/common, and assets.",
    "design-system": "Design system documents/assets must live under docs/06-design or assets/design-system.",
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
    "src",
    "src/foundation",
    "src/domain",
    "src/domain/include/huayan/domain/alarm",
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
    "src/qt-shared",
    "src/qt-shared/core/services/contracts",
    "src/gateways",
    "src/gateways/include/huayan/gateway",
    "src/gateways/include/huayan/gateway/tag",
    "src/runtime/iec61499",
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
    "services/hy-runtime-service",
    "services/hy-project-service",
    "services/hy-gateway-service",
    "services/hy-storage-service",
    "deploy",
    "deploy/charts",
    "docs",
    "docs/architecture",
    "tests",
    "tools",
    "assets",
    "assets/resources",
    "assets/design-system",
]


def main() -> int:
    errors: list[str] = []

    for dirname, reason in FORBIDDEN_ROOT_DIRS.items():
        path = ROOT / dirname
        if path.exists():
            errors.append(f"Forbidden root directory exists: {dirname}/. {reason}")

    for dirname, reason in FORBIDDEN_PATHS.items():
        path = ROOT / dirname
        if path.exists():
            errors.append(f"Forbidden path exists: {dirname}/. {reason}")

    for dirname in REQUIRED_DIRS:
        path = ROOT / dirname
        if not path.is_dir():
            errors.append(f"Required directory missing: {dirname}/")

    if errors:
        print("Huayan structure guard failed:")
        for error in errors:
            print(f"- {error}")
        return 1

    print("Huayan structure guard passed.")
    return 0


if __name__ == "__main__":
    sys.exit(main())

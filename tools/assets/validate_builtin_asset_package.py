#!/usr/bin/env python3
"""Validate Huayan's built-in asset package without network or Qt.

This validator intentionally uses only the Python standard library. It proves
that the installation asset package is self-contained, version-locked and can
produce a deterministic template instantiation plan. Runtime/Designer adapters
may consume the same package, but must not introduce a second catalog.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import sys
from dataclasses import dataclass
from pathlib import Path
from typing import Any


class ValidationError(RuntimeError):
    pass


@dataclass(frozen=True, order=True)
class AssetKey:
    asset_id: str
    version: str

    @classmethod
    def from_document(cls, document: dict[str, Any], source: Path) -> "AssetKey":
        asset_id = document.get("id")
        version = document.get("version")
        if not isinstance(asset_id, str) or not asset_id:
            raise ValidationError(f"{source}: id must be a non-empty string")
        if not isinstance(version, str) or not version:
            raise ValidationError(f"{source}: version must be a non-empty string")
        return cls(asset_id, version)


@dataclass(frozen=True)
class LoadedAsset:
    key: AssetKey
    kind: str
    source: Path
    document: dict[str, Any]
    sha256: str


def _read_json(path: Path) -> tuple[dict[str, Any], bytes]:
    try:
        raw = path.read_bytes()
    except OSError as exc:
        raise ValidationError(f"cannot read {path}: {exc}") from exc
    try:
        value = json.loads(raw.decode("utf-8"))
    except (UnicodeDecodeError, json.JSONDecodeError) as exc:
        raise ValidationError(f"invalid UTF-8 JSON in {path}: {exc}") from exc
    if not isinstance(value, dict):
        raise ValidationError(f"{path}: top-level JSON value must be an object")
    return value, raw


def _resolve_package_path(package_root: Path, relative: str) -> Path:
    if not isinstance(relative, str) or not relative:
        raise ValidationError("package entry path must be a non-empty string")
    candidate = (package_root / relative).resolve()
    try:
        candidate.relative_to(package_root.resolve())
    except ValueError as exc:
        raise ValidationError(f"package entry escapes package root: {relative}") from exc
    return candidate


def _require_unique_strings(values: Any, field: str, source: Path) -> list[str]:
    if not isinstance(values, list):
        raise ValidationError(f"{source}: {field} must be an array")
    if any(not isinstance(value, str) or not value for value in values):
        raise ValidationError(f"{source}: {field} contains an empty/non-string value")
    if len(values) != len(set(values)):
        raise ValidationError(f"{source}: {field} contains duplicates")
    return values


def _read_reference(value: Any, field: str, source: Path) -> AssetKey:
    if not isinstance(value, dict):
        raise ValidationError(f"{source}: {field} reference must be an object")
    asset_id = value.get("id")
    version = value.get("version")
    if not isinstance(asset_id, str) or not asset_id:
        raise ValidationError(f"{source}: {field}.id must be a non-empty string")
    if not isinstance(version, str) or not version:
        raise ValidationError(f"{source}: {field}.version must be a non-empty string")
    return AssetKey(asset_id, version)


def _validate_component(asset: LoadedAsset) -> None:
    document = asset.document
    for field in ("type", "name", "category", "designerEntryUri", "runtimeEntryUri"):
        if not isinstance(document.get(field), str) or not document[field]:
            raise ValidationError(f"{asset.source}: {field} must be a non-empty string")
    size = document.get("defaultSize")
    if not isinstance(size, dict):
        raise ValidationError(f"{asset.source}: defaultSize must be an object")
    if not isinstance(size.get("width"), int) or size["width"] <= 0:
        raise ValidationError(f"{asset.source}: defaultSize.width must be positive")
    if not isinstance(size.get("height"), int) or size["height"] <= 0:
        raise ValidationError(f"{asset.source}: defaultSize.height must be positive")


def _validate_kit_shape(asset: LoadedAsset) -> None:
    document = asset.document
    if not isinstance(document.get("name"), str) or not document["name"]:
        raise ValidationError(f"{asset.source}: name must be a non-empty string")
    components = document.get("components")
    if not isinstance(components, list):
        raise ValidationError(f"{asset.source}: components must be an array")
    component_keys = [_read_reference(value, "components[]", asset.source) for value in components]
    if len(component_keys) != len(set(component_keys)):
        raise ValidationError(f"{asset.source}: components contains duplicate id/version references")

    state_machines = document.get("stateMachines", [])
    if not isinstance(state_machines, list):
        raise ValidationError(f"{asset.source}: stateMachines must be an array")
    state_ids: set[str] = set()
    for state_machine in state_machines:
        if not isinstance(state_machine, dict):
            raise ValidationError(f"{asset.source}: stateMachines[] must be an object")
        state_id = state_machine.get("id")
        if not isinstance(state_id, str) or not state_id:
            raise ValidationError(f"{asset.source}: state machine id must be non-empty")
        if state_id in state_ids:
            raise ValidationError(f"{asset.source}: duplicate state machine id {state_id}")
        state_ids.add(state_id)
        _require_unique_strings(state_machine.get("states"), "stateMachines[].states", asset.source)

    object_types = document.get("objectTypes", [])
    if not isinstance(object_types, list):
        raise ValidationError(f"{asset.source}: objectTypes must be an array")
    object_type_ids: set[str] = set()
    for object_type in object_types:
        if not isinstance(object_type, dict):
            raise ValidationError(f"{asset.source}: objectTypes[] must be an object")
        object_type_id = object_type.get("id")
        if not isinstance(object_type_id, str) or not object_type_id:
            raise ValidationError(f"{asset.source}: object type id must be non-empty")
        if object_type_id in object_type_ids:
            raise ValidationError(f"{asset.source}: duplicate object type id {object_type_id}")
        object_type_ids.add(object_type_id)
        state_ref = object_type.get("stateMachineRef")
        if state_ref is not None and state_ref not in state_ids:
            raise ValidationError(
                f"{asset.source}: object type {object_type_id} references unknown state machine {state_ref}"
            )


def _validate_template_shape(asset: LoadedAsset) -> None:
    document = asset.document
    if document.get("kind") not in {"project", "page"}:
        raise ValidationError(f"{asset.source}: kind must be project or page")
    for value in document.get("requiredKits", []):
        _read_reference(value, "requiredKits[]", asset.source)
    pages = document.get("pages")
    if not isinstance(pages, list) or not pages:
        raise ValidationError(f"{asset.source}: pages must be a non-empty array")
    page_ids: set[str] = set()
    for page in pages:
        if not isinstance(page, dict):
            raise ValidationError(f"{asset.source}: pages[] must be an object")
        for field in ("id", "title", "templateType"):
            if not isinstance(page.get(field), str) or not page[field]:
                raise ValidationError(f"{asset.source}: pages[].{field} must be non-empty")
        if page["id"] in page_ids:
            raise ValidationError(f"{asset.source}: duplicate page id {page['id']}")
        page_ids.add(page["id"])
        for value in page.get("starterItems", []):
            _read_reference(value, "pages[].starterItems[]", asset.source)


def _load_assets(package_root: Path, catalog: dict[str, Any]) -> dict[AssetKey, LoadedAsset]:
    assets: dict[AssetKey, LoadedAsset] = {}
    seen_paths: set[Path] = set()
    kind_by_section = {
        "components": "component",
        "kits": "kit",
        "templates": "template",
    }
    for section, kind in kind_by_section.items():
        entries = catalog.get(section)
        if not isinstance(entries, list):
            raise ValidationError(f"catalog: {section} must be an array")
        for relative in entries:
            source = _resolve_package_path(package_root, relative)
            if source in seen_paths:
                raise ValidationError(f"catalog lists the same file more than once: {relative}")
            seen_paths.add(source)
            document, raw = _read_json(source)
            key = AssetKey.from_document(document, source)
            if key in assets:
                raise ValidationError(f"duplicate asset id/version: {key.asset_id}@{key.version}")
            assets[key] = LoadedAsset(
                key=key,
                kind=kind,
                source=source,
                document=document,
                sha256=hashlib.sha256(raw).hexdigest(),
            )

    discovered = {
        path.resolve()
        for directory in ("components", "kits", "templates")
        for path in (package_root / directory).glob("*.json")
    }
    if discovered != seen_paths:
        missing_from_catalog = sorted(str(path.relative_to(package_root)) for path in discovered - seen_paths)
        missing_from_disk = sorted(str(path.relative_to(package_root)) for path in seen_paths - discovered)
        raise ValidationError(
            "catalog/file inventory mismatch: "
            f"unlisted={missing_from_catalog}, missing={missing_from_disk}"
        )
    return assets


def validate_package(package_root: Path) -> dict[str, Any]:
    catalog_path = package_root / "catalog.json"
    catalog, catalog_raw = _read_json(catalog_path)
    expected_catalog = {
        "kind": "builtin-asset-package",
        "source": "installation",
        "readOnly": True,
        "offline": True,
    }
    for field, expected in expected_catalog.items():
        if catalog.get(field) != expected:
            raise ValidationError(f"catalog: {field} must equal {expected!r}")
    if catalog.get("license") != "Apache-2.0":
        raise ValidationError("catalog: built-in package license must be Apache-2.0")

    assets = _load_assets(package_root, catalog)
    by_kind: dict[str, dict[AssetKey, LoadedAsset]] = {
        "component": {},
        "kit": {},
        "template": {},
    }
    for key, asset in assets.items():
        by_kind[asset.kind][key] = asset
        if asset.kind == "component":
            _validate_component(asset)
        elif asset.kind == "kit":
            _validate_kit_shape(asset)
        elif asset.kind == "template":
            _validate_template_shape(asset)

    for kit in by_kind["kit"].values():
        for value in kit.document["components"]:
            reference = _read_reference(value, "components[]", kit.source)
            if reference not in by_kind["component"]:
                raise ValidationError(
                    f"{kit.source}: unresolved component {reference.asset_id}@{reference.version}"
                )

    plans: list[dict[str, Any]] = []
    for template in by_kind["template"].values():
        required_kits = [
            _read_reference(value, "requiredKits[]", template.source)
            for value in template.document.get("requiredKits", [])
        ]
        for reference in required_kits:
            if reference not in by_kind["kit"]:
                raise ValidationError(
                    f"{template.source}: unresolved kit {reference.asset_id}@{reference.version}"
                )

        pages: list[dict[str, Any]] = []
        for page in template.document["pages"]:
            starter_items = [
                _read_reference(value, "pages[].starterItems[]", template.source)
                for value in page.get("starterItems", [])
            ]
            for reference in starter_items:
                if reference not in by_kind["component"]:
                    raise ValidationError(
                        f"{template.source}: unresolved component {reference.asset_id}@{reference.version}"
                    )
            pages.append(
                {
                    "id": page["id"],
                    "title": page["title"],
                    "templateType": page["templateType"],
                    "components": [
                        {"id": reference.asset_id, "version": reference.version}
                        for reference in starter_items
                    ],
                }
            )
        plans.append(
            {
                "template": {
                    "id": template.key.asset_id,
                    "version": template.key.version,
                },
                "requiredKits": [
                    {"id": reference.asset_id, "version": reference.version}
                    for reference in required_kits
                ],
                "pages": pages,
            }
        )

    return {
        "package": {
            "id": catalog.get("id"),
            "version": catalog.get("version"),
            "sha256": hashlib.sha256(catalog_raw).hexdigest(),
            "readOnly": catalog["readOnly"],
            "offline": catalog["offline"],
        },
        "assets": [
            {
                "id": asset.key.asset_id,
                "version": asset.key.version,
                "kind": asset.kind,
                "path": str(asset.source.relative_to(package_root)).replace("\\", "/"),
                "sha256": asset.sha256,
            }
            for asset in sorted(assets.values(), key=lambda item: (item.kind, item.key))
        ],
        "plans": sorted(plans, key=lambda item: (item["template"]["id"], item["template"]["version"])),
    }


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("package_root", type=Path)
    parser.add_argument("--report", type=Path)
    args = parser.parse_args()

    try:
        report = validate_package(args.package_root.resolve())
    except ValidationError as exc:
        print(f"asset package validation failed: {exc}", file=sys.stderr)
        return 1

    rendered = json.dumps(report, ensure_ascii=False, indent=2, sort_keys=True) + "\n"
    if args.report:
        args.report.parent.mkdir(parents=True, exist_ok=True)
        args.report.write_text(rendered, encoding="utf-8")
    else:
        sys.stdout.write(rendered)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

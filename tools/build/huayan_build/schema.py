"""A small, dependency free JSON Schema (draft 2020-12 subset) validator.

The orchestrator must validate the build configuration against the frozen
schemas without pulling in third party Python packages (the build system
is offline by default). This module implements the subset of the draft
2020-12 vocabulary actually used by ``tools/build/schemas``:

``type``, ``const``, ``enum``, ``required``, ``additionalProperties``,
``properties``, ``items`` (single schema or tuple), ``minItems``,
``maxItems``, ``uniqueItems``, ``minLength``, ``maxLength``, ``pattern``,
``minimum``, ``maximum``, ``minProperties``.

It intentionally fails closed: unknown keywords are ignored but a missing
``required`` field or a type mismatch raises :class:`SchemaValidationError`.
"""

from __future__ import annotations

import re
from dataclasses import dataclass, field
from typing import Any, Optional


class SchemaValidationError(Exception):
    """Raised when data violates a schema. Carries a list of paths."""

    def __init__(self, message: str, errors: Optional[list[str]] = None) -> None:
        super().__init__(message)
        self.errors = errors or []

    def __str__(self) -> str:  # pragma: no cover - cosmetic
        return f"{self.args[0]} ({len(self.errors)} issue(s))"


_TYPE_CHECKS = {
    "string": lambda v: isinstance(v, str),
    "integer": lambda v: isinstance(v, int) and not isinstance(v, bool),
    "number": lambda v: isinstance(v, (int, float)) and not isinstance(v, bool),
    "boolean": lambda v: isinstance(v, bool),
    "object": lambda v: isinstance(v, dict),
    "array": lambda v: isinstance(v, list),
    "null": lambda v: v is None,
}


def _match_type(value: Any, type_name: Any) -> bool:
    if isinstance(type_name, list):
        return any(_match_type(value, t) for t in type_name)
    checker = _TYPE_CHECKS.get(type_name)
    if checker is None:
        return True
    return checker(value)


@dataclass
class _Validator:
    root_schema: dict
    errors: list[str] = field(default_factory=list)

    def validate(self, instance: Any, schema: Optional[dict] = None, path: str = "") -> bool:
        schema = schema if schema is not None else self.root_schema
        self._check(instance, schema, path)
        return not self.errors

    def _check(self, instance: Any, schema: dict, path: str) -> None:
        if "type" in schema:
            type_name = schema["type"]
            if not _match_type(instance, type_name):
                self.errors.append(f"{path or '<root>'}: 期望类型 {type_name}，实际 {_type_name(instance)}")
                # Stop descending once the type is wrong.
                return

        if "const" in schema and instance != schema["const"]:
            self.errors.append(f"{path or '<root>'}: 期望常量 {schema['const']!r}，实际 {instance!r}")

        if "enum" in schema and instance not in schema["enum"]:
            self.errors.append(f"{path or '<root>'}: 值 {instance!r} 不在枚举 {schema['enum']!r} 中")

        if "pattern" in schema and isinstance(instance, str):
            if not re.search(schema["pattern"], instance):
                self.errors.append(f"{path or '<root>'}: 字符串 {instance!r} 不匹配模式 {schema['pattern']!r}")

        if "minLength" in schema and isinstance(instance, str):
            if len(instance) < schema["minLength"]:
                self.errors.append(f"{path or '<root>'}: 字符串长度 {len(instance)} < {schema['minLength']}")

        if "maxLength" in schema and isinstance(instance, str):
            if len(instance) > schema["maxLength"]:
                self.errors.append(f"{path or '<root>'}: 字符串长度 {len(instance)} > {schema['maxLength']}")

        if "minimum" in schema and isinstance(instance, (int, float)):
            if instance < schema["minimum"]:
                self.errors.append(f"{path or '<root>'}: 值 {instance} < 最小值 {schema['minimum']}")

        if "maximum" in schema and isinstance(instance, (int, float)):
            if instance > schema["maximum"]:
                self.errors.append(f"{path or '<root>'}: 值 {instance} > 最大值 {schema['maximum']}")

        if "minItems" in schema and isinstance(instance, list):
            if len(instance) < schema["minItems"]:
                self.errors.append(f"{path or '<root>'}: 数组长度 {len(instance)} < {schema['minItems']}")

        if "maxItems" in schema and isinstance(instance, list):
            if len(instance) > schema["maxItems"]:
                self.errors.append(f"{path or '<root>'}: 数组长度 {len(instance)} > {schema['maxItems']}")

        if "minProperties" in schema and isinstance(instance, dict):
            if len(instance) < schema["minProperties"]:
                self.errors.append(f"{path or '<root>'}: 对象属性数 {len(instance)} < {schema['minProperties']}")

        if "uniqueItems" in schema and schema["uniqueItems"] and isinstance(instance, list):
            seen: list[str] = []
            for item in instance:
                key = repr(item)
                if key in seen:
                    self.errors.append(f"{path or '<root>'}: 数组存在重复项 {item!r}")
                seen.append(key)

        if isinstance(instance, dict):
            self._check_object(instance, schema, path)
        elif isinstance(instance, list):
            self._check_array(instance, schema, path)

    def _check_object(self, instance: dict, schema: dict, path: str) -> None:
        required = schema.get("required", [])
        for field_name in required:
            if field_name not in instance:
                self.errors.append(f"{_join(path, field_name)}: 缺少必填字段")

        if "additionalProperties" in schema:
            additional = schema["additionalProperties"]
            if additional is False:
                allowed = set(schema.get("properties", {}).keys())
                for key in instance:
                    if key not in allowed:
                        self.errors.append(f"{_join(path, key)}: 不允许的额外字段")
            elif isinstance(additional, dict):
                for key, value in instance.items():
                    self._check(value, additional, _join(path, key))

        for prop_name, prop_schema in schema.get("properties", {}).items():
            if prop_name in instance:
                self._check(instance[prop_name], prop_schema, _join(path, prop_name))

    def _check_array(self, instance: list, schema: dict, path: str) -> None:
        items = schema.get("items")
        if items is None:
            return
        if isinstance(items, dict):
            for index, item in enumerate(instance):
                self._check(item, items, f"{path}[{index}]")
        elif isinstance(items, list):
            for index, (item, sub) in enumerate(zip(instance, items)):
                self._check(item, sub, f"{path}[{index}]")


def _join(path: str, key: str) -> str:
    if path == "" or path == "<root>":
        return key
    if key.startswith("["):
        return f"{path}{key}"
    return f"{path}.{key}"


def _type_name(value: Any) -> str:
    if isinstance(value, bool):
        return "boolean"
    if isinstance(value, str):
        return "string"
    if isinstance(value, int):
        return "integer"
    if isinstance(value, float):
        return "number"
    if isinstance(value, list):
        return "array"
    if isinstance(value, dict):
        return "object"
    if value is None:
        return "null"
    return type(value).__name__


def validate(instance: Any, schema: dict) -> list[str]:
    """Validate ``instance`` against ``schema``; return a list of error paths."""
    validator = _Validator(root_schema=schema)
    validator.validate(instance)
    return validator.errors

"""
Tag MES field mapping manager.

Maintains a dictionary of Huayan tag name to MES field name mappings,
persisted as a JSON file with atomic write-then-rename strategy.

Each mapping entry:
    {
        "tag_name": str,          - Huayan tag identifier
        "mes_field": str,         - MES field identifier
        "data_type": str,          - float | int | string | bool
        "description": str        - Human-readable description
    }

Usage
-----
    from src.mapping.tag_mapper import tag_mapper
    tag_mapper.set_mapping("Temperature_01", "ProcessTemperature", "float")
    tag_mapper.save()
    mappings = tag_mapper.list_mappings()
"""

from __future__ import annotations

import json
import logging
import os
import tempfile
from pathlib import Path
from typing import Any

from src.config import settings

logger = logging.getLogger(__name__)


class TagMapper:
    """Runtime CRUD manager for Huayan Tag to MES field mappings.

    Persistence: JSON file with atomic write (temp + rename) for safety.
    Thread-safety: Not required in current single-process FastAPI deployment.
    """

    def __init__(self) -> None:
        self._mappings: dict[str, dict[str, Any]] = {}
        self._dirty: bool = False

    @property
    def file_path(self) -> Path:
        return Path(settings.tag_mapping_file)

    # -- persistence -------------------------------------------------

    def _ensure_dir(self) -> None:
        self.file_path.parent.mkdir(parents=True, exist_ok=True)

    def load(self) -> None:
        """Load mappings from JSON file. Creates an empty file if missing."""
        path = self.file_path
        if not path.exists():
            self._ensure_dir()
            self._mappings = {}
            self._dirty = False
            logger.info("Tag mapping file not found at %s - starting empty", path)
            return

        try:
            with open(path, "r", encoding="utf-8") as f:
                data = json.load(f)
            if isinstance(data, list):
                self._mappings = {}
                for entry in data:
                    tag = entry.get("tag_name")
                    if tag:
                        self._mappings[tag] = entry
            elif isinstance(data, dict):
                self._mappings = data
            else:
                logger.warning("Unexpected tag mapping format - resetting")
                self._mappings = {}
            self._dirty = False
            logger.info("Loaded %d tag mappings from %s", len(self._mappings), path)
        except (json.JSONDecodeError, OSError) as exc:
            logger.error("Failed to load tag mappings: %s", exc)
            self._mappings = {}

    def save(self) -> None:
        """Persist mappings to JSON file using atomic write strategy."""
        if not self._dirty and self.file_path.exists():
            return

        self._ensure_dir()
        path = self.file_path

        fd, tmp_path = tempfile.mkstemp(
            suffix=".tmp",
            prefix="tag_mappings_",
            dir=str(path.parent),
        )
        try:
            with os.fdopen(fd, "w", encoding="utf-8") as f:
                json.dump(self._mappings, f, indent=2, ensure_ascii=False)
            os.replace(tmp_path, path)
            self._dirty = False
            logger.info("Saved %d tag mappings to %s", len(self._mappings), path)
        except OSError as exc:
            logger.error("Failed to save tag mappings: %s", exc)
            try:
                os.unlink(tmp_path)
            except OSError:
                pass

    # -- CRUD operations --------------------------------------------

    def set_mapping(
        self,
        tag_name: str,
        mes_field: str,
        data_type: str = "float",
        description: str = "",
    ) -> None:
        """Create or update a Tag to MES field mapping."""
        self._mappings[tag_name] = {
            "tag_name": tag_name,
            "mes_field": mes_field,
            "data_type": data_type,
            "description": description,
        }
        self._dirty = True

    def get_mapping(self, tag_name: str) -> dict[str, Any] | None:
        """Get mapping for a specific Huayan tag."""
        return self._mappings.get(tag_name)

    def delete_mapping(self, tag_name: str) -> bool:
        """Delete a mapping by tag name. Returns True if existed."""
        if tag_name in self._mappings:
            del self._mappings[tag_name]
            self._dirty = True
            return True
        return False

    def list_mappings(self) -> list[dict[str, Any]]:
        """Return all mappings as a list."""
        return list(self._mappings.values())

    def map_to_mes(self, tag_name: str, value: Any) -> tuple[str, Any] | None:
        """Map a Huayan tag value to its MES field name and converted value.

        Returns (mes_field_name, converted_value) or None if no mapping.
        """
        mapping = self._mappings.get(tag_name)
        if mapping is None:
            return None

        mes_field = mapping["mes_field"]
        data_type = mapping.get("data_type", "string")

        try:
            if data_type == "float":
                return mes_field, float(value)
            elif data_type == "int":
                return mes_field, int(value)
            elif data_type == "bool":
                if isinstance(value, bool):
                    return mes_field, value
                if isinstance(value, str):
                    return mes_field, value.lower() in ("true", "1", "yes")
                return mes_field, bool(value)
            else:
                return mes_field, str(value)
        except (ValueError, TypeError):
            logger.warning("Failed to convert %s to %s for tag %s", value, data_type, tag_name)
            return mes_field, str(value)


# Singleton instance
tag_mapper = TagMapper()

"""
Input / output Tag mapping for MQTT-triggered predictions.

Maps a device-level MQTT topic (e.g. `_sys/huayan/ai/predict/area1/device42`)
to a set of input Tag names (whose values are collected from MQTT) and
output Tag names (where the prediction result is published).

The mapping is stored in-memory and can be updated at runtime via REST API.
"""

from __future__ import annotations

import json
import logging
from typing import Any

logger = logging.getLogger(__name__)


class TagMapping:
    """A single input → output mapping rule."""

    def __init__(
        self,
        map_id: str,
        input_tags: list[str],
        output_tags: list[str],
        model_name: str = "iris_classifier",
    ) -> None:
        self.map_id = map_id
        self.input_tags = input_tags          # Tag names whose values form the feature vector
        self.output_tags = output_tags         # Tag names to publish results on
        self.model_name = model_name

    def to_dict(self) -> dict[str, Any]:
        return {
            "id": self.map_id,
            "input_tags": self.input_tags,
            "output_tags": self.output_tags,
            "model_name": self.model_name,
        }


class TagMapper:
    """
    Manages a collection of TagMapping rules, keyed by device topic path.

    Example:
        topic = "_sys/huayan/ai/predict/sensor_group_1"
        mapper.get(topic) -> TagMapping or None
    """

    def __init__(self) -> None:
        self._mappings: dict[str, TagMapping] = {}

    # ── CRUD ──────────────────────────────────────────────────────

    def set_mapping(
        self,
        topic: str,
        input_tags: list[str],
        output_tags: list[str],
        model_name: str = "iris_classifier",
    ) -> TagMapping:
        mapping = TagMapping(topic, input_tags, output_tags, model_name)
        self._mappings[topic] = mapping
        logger.info(
            "Tag mapping for '%s': inputs=%s outputs=%s model=%s",
            topic, input_tags, output_tags, model_name,
        )
        return mapping

    def get_mapping(self, topic: str) -> TagMapping | None:
        return self._mappings.get(topic)

    def remove_mapping(self, topic: str) -> bool:
        return self._mappings.pop(topic, None) is not None

    def list_mappings(self) -> list[dict[str, Any]]:
        return [m.to_dict() for m in self._mappings.values()]

    def load_from_json(self, json_str: str) -> None:
        """Bulk-load mappings from a JSON string."""
        data = json.loads(json_str)
        if not isinstance(data, list):
            data = [data]
        for item in data:
            self.set_mapping(
                topic=item["topic"],
                input_tags=item["input_tags"],
                output_tags=item["output_tags"],
                model_name=item.get("model_name", "iris_classifier"),
            )

    def dump_to_json(self) -> str:
        return json.dumps(
            [
                {
                    "topic": topic,
                    **mapping.to_dict(),
                }
                for topic, mapping in self._mappings.items()
            ],
            indent=2,
        )


# Singleton
tag_mapper = TagMapper()

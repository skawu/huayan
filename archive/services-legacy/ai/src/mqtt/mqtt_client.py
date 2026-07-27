"""
MQTT client for Tag-triggered predictions.

Subscribes to ``_sys/huayan/ai/predict/#``, resolves the Tag mapping,
collects input Tag values, runs the model, and publishes results to
``_sys/huayan/ai/result/<topic_suffix>``.
"""

from __future__ import annotations

import json
import logging
from datetime import datetime, timezone
from typing import Any

import paho.mqtt.client as mqtt

from src.config import settings
from src.ml.model_manager import model_manager
from src.mqtt.tag_mapper import tag_mapper

logger = logging.getLogger(__name__)


class AiMqttClient:
    """
    Wraps a paho-mqtt client with auto-reconnect and the AI-predict workflow.
    """

    def __init__(self) -> None:
        self._client = mqtt.Client(
            client_id=settings.mqtt_client_id,
            callback_api_version=mqtt.CallbackAPIVersion.VERSION2,
        )
        self._client.on_connect = self._on_connect
        self._client.on_message = self._on_message
        self._client.on_disconnect = self._on_disconnect
        self._connected = False

    # ── lifecycle ─────────────────────────────────────────────────

    def start(self) -> None:
        logger.info(
            "Connecting to MQTT broker at %s:%s",
            settings.mqtt_broker,
            settings.mqtt_port,
        )
        self._client.connect_async(settings.mqtt_broker, settings.mqtt_port)
        self._client.loop_start()

    def stop(self) -> None:
        logger.info("Stopping MQTT client")
        self._client.loop_stop()
        self._client.disconnect()

    @property
    def connected(self) -> bool:
        return self._connected

    # ── publish helper ────────────────────────────────────────────

    def publish(self, topic: str, payload: dict[str, Any]) -> None:
        self._client.publish(topic, json.dumps(payload), qos=1)

    # ── callbacks ─────────────────────────────────────────────────

    def _on_connect(
        self,
        _client: mqtt.Client,
        _userdata: Any,
        _flags: dict[str, Any],
        reason_code: mqtt.ReasonCode,
    ) -> None:
        if reason_code == 0:
            self._connected = True
            logger.info("MQTT connected (reason=%s)", reason_code)
            # Subscribe to prediction trigger topics
            topic = f"{settings.predict_topic_prefix}/#"
            self._client.subscribe(topic, qos=1)
            logger.info("Subscribed to %s", topic)
        else:
            self._connected = False
            logger.warning("MQTT connection failed (reason=%s)", reason_code)

    def _on_disconnect(
        self,
        _client: mqtt.Client,
        _userdata: Any,
        reason_code: mqtt.ReasonCode,
    ) -> None:
        self._connected = False
        if reason_code != 0:
            logger.warning("MQTT disconnected unexpectedly (reason=%s)", reason_code)
        else:
            logger.info("MQTT disconnected cleanly")

    def _on_message(
        self,
        _client: mqtt.Client,
        _userdata: Any,
        msg: mqtt.MQTTMessage,
    ) -> None:
        topic: str = msg.topic
        logger.debug("MQTT message on %s: %s", topic, msg.payload[:200])

        try:
            payload = json.loads(msg.payload.decode("utf-8"))
        except (json.JSONDecodeError, UnicodeDecodeError) as exc:
            logger.warning("Invalid JSON payload on %s: %s", topic, exc)
            return

        # Determine the device-specific topic suffix
        prefix = settings.predict_topic_prefix
        if topic.startswith(prefix):
            suffix = topic[len(prefix):].strip("/")
        else:
            suffix = topic

        # Resolve Tag mapping
        mapping = tag_mapper.get_mapping(suffix)
        if mapping is None:
            # Try the full topic as key
            mapping = tag_mapper.get_mapping(topic)
        if mapping is None:
            logger.debug("No Tag mapping for '%s' — ignoring", suffix)
            return

        # Build feature vector from the incoming payload
        # The payload is expected to contain tag values keyed by input_tag name
        features: list[float] = []
        for tag_name in mapping.input_tags:
            raw = payload.get(tag_name)
            try:
                features.append(float(raw))
            except (TypeError, ValueError):
                logger.warning(
                    "Missing or non-numeric input tag '%s' on %s", tag_name, topic
                )
                return

        # Run model
        model_rec = model_manager.get(mapping.model_name)
        if model_rec is None:
            logger.warning("Model '%s' not loaded", mapping.model_name)
            return

        try:
            pred, proba = model_rec.predict(features)
        except Exception:
            logger.exception("Prediction failed for model '%s'", mapping.model_name)
            return

        # Build result payload
        result: dict[str, Any] = {
            "prediction": pred,
            "probabilities": proba,
            "model": mapping.model_name,
            "timestamp": datetime.now(timezone.utc).isoformat(),
            "input_tags": {t: payload.get(t) for t in mapping.input_tags},
        }

        # Publish to each output tag topic
        for out_tag in mapping.output_tags:
            result_topic = f"{settings.result_topic_prefix}/{out_tag}"
            self.publish(result_topic, result)

        logger.info(
            "Prediction on '%s' → %d  (model=%s)",
            suffix, pred, mapping.model_name,
        )


# Singleton
ai_mqtt_client = AiMqttClient()

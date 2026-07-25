# hy-adapter-mqtt-bridge-service Deployment

Status: skeleton

This service is the deployable entry point for the MQTT adapter.

Current V0.2 scope:

- Standard C++ service lifecycle.
- Uses `src/gateways/adapters/mqtt/HyMqttAdapter`.
- Uses `HyGatewayRuntime` and `HyEmbeddedBus`.
- Real MQTT client is not included yet.

Dependency rule:

- Real MQTT client library selection requires license review.
- Keep this service free of Qt.
- Use `HyGatewayRuntime` as the service boundary.

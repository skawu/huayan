# hy-adapter-mqtt-bridge-service

`hy-adapter-mqtt-bridge-service` is the deployable service entry for the Huayan MQTT adapter.

## Position

- Library/framework code lives in `src/gateways/`.
- Deployable service entry lives here.
- The service is standard C++ and must not depend on Qt.

## V0.2 Scope

- Service lifecycle skeleton.
- Default service config model.
- Gateway runtime assembly.
- MQTT adapter mock ingestion path.

Real MQTT client integration is intentionally deferred until dependency and license review is completed.

## Current Flow

```text
HyMqttBridgeService
  -> HyGatewayRuntime
  -> HyMqttAdapter
  -> HyProtocolMessage
  -> HyEmbeddedBus
```

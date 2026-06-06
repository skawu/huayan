# Docker Compose — Designer Online Mode (V0.4.3.0)

> Status: skeleton for local development
> Target: Mosquitto + Protocol Gateway + Runtime Service

This directory provides a Docker Compose stack for the Designer Online Mode
(V0.4.3.0). It runs the infrastructure that the Designer connects to when
online mode is active.

## Services

| Service | Image / Build | Port | Description |
|---------|--------------|------|-------------|
| `mosquitto` | `eclipse-mosquitto:2` | 1883 (MQTT), 9001 (WS) | MQTT broker |
| `gateway` | `deploy/compose/gateway.Dockerfile` | — | Protocol gateway (OPC UA / Modbus → MQTT) |
| `runtime` | `deploy/compose/runtime.Dockerfile` | — | Headless Runtime backend |

## Usage

```bash
# Start the stack
docker compose up -d

# Check logs
docker compose logs -f

# Stop the stack
docker compose down

# Stop and clean volumes
docker compose down -v
```

## Connecting the Designer

1. Start the Docker Compose stack.
2. Launch SCADADesigner.
3. Click the **Offline/Online** status bar at the bottom to toggle online mode.
4. The Designer auto-connects to `tcp://localhost:1883`.

## V0.4.3.0 Notes

- The Protocol Gateway and Runtime Service containers are **stubs** that echo a
  message and exit. They will be implemented in a later iteration.
- Mosquitto is fully functional and the Designer can connect to it.
- The Designer's MqttConnectionManager connects to Mosquitto and publishes
  discovery requests; the gateway/runtime stubs can be replaced once the real
  service binaries are ready.

## Reference

- [Deployment Architecture](../../docs/03-architecture/deployment-architecture.md)
- [Runtime Frontend/Backend/MQTT Architecture](../../docs/03-architecture/runtime-frontend-backend-mqtt-architecture.md)

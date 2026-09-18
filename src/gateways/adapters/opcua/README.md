# Hy OPC UA Adapter

Status: skeleton

This adapter will convert OPC UA data to `huayan::Gateway::HyProtocolMessage`.

Rules:

- Standard C++ core first.
- Do not introduce UI logic.
- Do not write directly to TagService.
- Publish normalized protocol messages through HyGatewayRuntime.
- Third-party dependency selection must pass license review before implementation.

# Hy Modbus Adapter

Status: skeleton

This adapter will convert Modbus data to `huayan::Gateway::HyProtocolMessage`.

Rules:

- Standard C++ core first.
- Do not introduce UI logic.
- Do not write directly to TagService.
- Publish normalized protocol messages through HyGatewayRuntime.
- Third-party dependency selection must pass license review before implementation.

# Hy CAN Adapter

Status: skeleton

This adapter will convert field bus data to `huayan::Gateway::HyProtocolMessage`.

Rules:

- Standard C++ core first.
- Do not introduce UI logic.
- Do not write directly to TagService.
- Publish normalized protocol messages through HyGatewayRuntime.
- Project-specific frame parsing must stay isolated in this adapter.

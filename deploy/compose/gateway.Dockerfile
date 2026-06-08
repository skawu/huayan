# Huayan Protocol Gateway — Dockerfile (V0.4.3 skeleton)
# Builds the protocol-gateway service from services/realtime/protocol-gateway/
#
# NOTE: This is a stub for V0.4.3.0. The actual gateway service
# implementation is not yet complete. Replace the CMD once the
# binary is built.

FROM ubuntu:24.04 AS base

RUN apt-get update && apt-get install -y --no-install-recommends \
    ca-certificates \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app

# Stub: in production, COPY the gateway binary here
CMD ["echo", "Huayan Protocol Gateway — stub. Replace with actual binary."]

# Huayan Runtime Service — Dockerfile (V0.4.3 skeleton)
# Builds the headless runtime-service from services/realtime/runtime-service/
#
# NOTE: This is a stub for V0.4.3.0. The actual runtime service
# implementation is not yet complete. Replace the CMD once the
# binary is built.

FROM ubuntu:24.04 AS base

RUN apt-get update && apt-get install -y --no-install-recommends \
    ca-certificates \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app

RUN mkdir -p /app/projects

# Stub: in production, COPY the runtime-service binary here
CMD ["echo", "Huayan Runtime Service — stub. Replace with actual binary."]

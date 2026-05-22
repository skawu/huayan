# Huayan Deploy

> Status: placeholder
> Last updated: 2026-05-22
> Architecture baseline: docs/03-architecture/deployment-architecture.md

## Purpose

This directory holds deployment-related documents, scripts, and configuration
templates for Huayan Runtime and Designer.

## Deployment modes

Huayan supports three deployment modes defined in the deployment architecture:

| Mode | Status in V0.1 | Description |
|------|----------------|-------------|
| **single** (single-process embedded) | ✅ Default for V0.1 | Runtime Frontend + Backend in one process |
| **separated** (frontend/backend split) | 🔲 Placeholder — target architecture | MQTT-based split deployment |
| **k3s** (Kuberenetes cluster) | 🔲 Placeholder — target architecture | High-availability cluster deployment |

## V0.1 scope

V0.1 implements **single-process embedded backend only**. The `compose/`, `k3s/`,
and `package/` subdirectories are placeholders for future separated/k3s deployment
work. No real deployment scripts or Dockerfiles are provided in V0.1.

## References

- [Deployment Architecture](../docs/03-architecture/deployment-architecture.md)
- [Runtime Embedded Backend Boundary V0.1](../docs/03-architecture/runtime-embedded-backend-boundary-v0.1.md)

# Huayan History Service — multi-stage Docker image
#
# Build:
#   docker build -t huayan-history-service:0.5.3.0 -f services/history/Dockerfile .
#
# Run:
#   docker run --rm -p 8086:8086 \
#     -e MQTT_BROKER=host.docker.internal \
#     huayan-history-service:0.5.3.0

# ── Stage 1: base (Python 3.10) ──────────────────────────────────
FROM python:3.10-slim AS base

ENV PYTHONDONTWRITEBYTECODE=1 \
    PYTHONUNBUFFERED=1 \
    PIP_NO_CACHE_DIR=1

WORKDIR /app

# ── Stage 2: install dependencies ─────────────────────────────────
FROM base AS builder

COPY requirements.txt .
RUN pip install --no-cache-dir --user -r requirements.txt

# ── Stage 3: runtime ─────────────────────────────────────────────
FROM base AS runtime

COPY --from=builder /root/.local /root/.local
ENV PATH=/root/.local/bin:$PATH

COPY pyproject.toml .
COPY src/ src/

# Create data directory for JSON fallback persistence
RUN mkdir -p /app/data

EXPOSE 8086

# Default: mock mode with JSON file persistence (TDengine not required)
ENV HISTORY_MOCK_MODE=true

CMD ["python", "-m", "src.main"]

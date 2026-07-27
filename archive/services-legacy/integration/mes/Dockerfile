# Huayan MES Integration Service — multi-stage Docker image
#
# Build:
#   docker build -t huayan-mes-integration:0.7.2.0 -f services/integration/mes/Dockerfile .
#
# Run:
#   docker run --rm -p 8085:8085 \
#     -e MES_API_KEY=changeme \
#     huayan-mes-integration:0.7.2.0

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

EXPOSE 8085

CMD ["python", "-m", "src.main"]

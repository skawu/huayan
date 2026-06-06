# Huayan Project Management Service — V0.5.0.0 Dockerfile
# Multi-stage: Alpine-based build + Alpine runtime
# Builds the project management service with PostgreSQL support.
#
# Build context: repository root (../..)
#   docker build -f deploy/compose/project-mgmt.Dockerfile -t huayan-project-service ../..

FROM alpine:3.21 AS builder

RUN apk add --no-cache \
    build-base \
    cmake \
    ninja \
    postgresql-dev \
    linux-headers \
    spdlog-dev \
    && rm -rf /var/cache/apk/*

WORKDIR /build

# ── Huayan Project Management Service ────────────────────────────
COPY services/project-mgmt/CMakeLists.txt services/project-mgmt/
COPY services/project-mgmt/src/ services/project-mgmt/src/
COPY services/project-mgmt/sql/ services/project-mgmt/sql/

# cpp-httplib is header-only; fetch at build time
RUN cmake -B build -G Ninja -S services/project-mgmt \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX=/app \
    && cmake --build build --target huayan_project_service -j$(nproc) \
    && cmake --install build

# ── Runtime stage ────────────────────────────────────────────────
FROM alpine:3.21

RUN apk add --no-cache \
    ca-certificates \
    libpq \
    libstdc++ \
    && rm -rf /var/cache/apk/*

WORKDIR /app

COPY --from=builder /app/bin/huayan_project_service /usr/local/bin/
COPY --from=builder /build/services/project-mgmt/sql/ /app/sql/

HEALTHCHECK --interval=30s --timeout=10s --start-period=5s --retries=3 \
    CMD ["/usr/local/bin/huayan_project_service", "--help"]

ENTRYPOINT ["/usr/local/bin/huayan_project_service"]

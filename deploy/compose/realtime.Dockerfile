# Huayan Real-time Data Service — V0.5.0.0 Dockerfile
# Multi-stage: Alpine-based build + Alpine runtime
# Builds paho-mqtt-c and paho-mqtt-cpp from source, then the realtime service.
#
# Build context: repository root (../..)
#   docker build -f deploy/compose/realtime.Dockerfile -t huayan-realtime ../..

FROM alpine:3.21 AS builder

RUN apk add --no-cache \
    build-base \
    cmake \
    ninja \
    linux-headers \
    openssl-dev \
    openssl-libs-static \
    spdlog-dev \
    && rm -rf /var/cache/apk/*

WORKDIR /build

# ── paho-mqtt-c (C library) ──────────────────────────────────────
RUN wget -qO paho-c.tar.gz https://github.com/eclipse/paho.mqtt.c/archive/refs/tags/v1.3.13.tar.gz \
    && tar -xzf paho-c.tar.gz && mv paho.mqtt.c-* paho-c

RUN cmake -B paho-c/build -G Ninja -S paho-c \
    -DPAHO_WITH_SSL=ON \
    -DPAHO_ENABLE_TESTING=OFF \
    -DPAHO_BUILD_EXAMPLES=OFF \
    -DPAHO_BUILD_DOCUMENTATION=OFF \
    -DPAHO_BUILD_DEB_PACKAGE=OFF \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX=/usr/local \
    && cmake --build paho-c/build --target install -j$(nproc)

# ── paho-mqtt-cpp (C++ wrapper) ──────────────────────────────────
RUN wget -qO paho-cpp.tar.gz https://github.com/eclipse/paho.mqtt.cpp/archive/refs/tags/v1.5.0.tar.gz \
    && tar -xzf paho-cpp.tar.gz && mv paho.mqtt.cpp-* paho-cpp

RUN cmake -B paho-cpp/build -G Ninja -S paho-cpp \
    -DPAHO_WITH_MQTT_C=ON \
    -DPAHO_BUILD_SHARED=OFF \
    -DPAHO_BUILD_STATIC=ON \
    -DPAHO_ENABLE_TESTING=OFF \
    -DPAHO_BUILD_EXAMPLES=OFF \
    -DPAHO_BUILD_DOCUMENTATION=OFF \
    -DPAHO_BUILD_DEB_PACKAGE=OFF \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX=/usr/local \
    && cmake --build paho-cpp/build --target install -j$(nproc)

# ── Huayan Realtime Service ──────────────────────────────────────
COPY services/realtime/CMakeLists.txt services/realtime/
COPY services/realtime/src/ services/realtime/src/

RUN cmake -B build -G Ninja -S services/realtime \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX=/app \
    && cmake --build build --target huayan_realtime_service -j$(nproc) \
    && cmake --install build

# ── Runtime stage ────────────────────────────────────────────────
FROM alpine:3.21

RUN apk add --no-cache \
    ca-certificates \
    libstdc++ \
    openssl \
    && rm -rf /var/cache/apk/*

WORKDIR /app

COPY --from=builder /app/bin/huayan_realtime_service /usr/local/bin/

HEALTHCHECK --interval=30s --timeout=10s --start-period=5s --retries=3 \
    CMD ["/usr/local/bin/huayan_realtime_service", "--help"]

ENTRYPOINT ["/usr/local/bin/huayan_realtime_service"]

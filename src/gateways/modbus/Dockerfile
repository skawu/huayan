# Huayan Modbus TCP Gateway Dockerfile
# Multi-stage build: compile with CMake, run minimal runtime.
#
# Build context is the repository root (..).

FROM ubuntu:22.04 AS builder

RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential cmake ninja-build git ca-certificates \
    libspdlog-dev \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /build

# Copy CMakeLists.txt files and source
COPY CMakeLists.txt .
COPY src/gateways/CMakeLists.txt src/gateways/
COPY src/gateways/mqtt-bus/ src/gateways/mqtt-bus/
COPY src/gateways/modbus/CMakeLists.txt src/gateways/modbus/
COPY src/gateways/modbus/src/ src/gateways/modbus/src/

# Build only the modbus gateway
RUN cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DHUAYAN_BUILD_CORE=OFF -DHUAYAN_BUILD_REALTIME=OFF \
    -DHUAYAN_BUILD_GATEWAYS=ON -DHUAYAN_BUILD_TESTS=OFF \
    && cmake --build build --target huayan_modbus_gateway -j$(nproc)

# ── Runtime stage ──────────────────────────────────────────────
FROM ubuntu:22.04

RUN apt-get update && apt-get install -y --no-install-recommends \
    ca-certificates \
    && rm -rf /var/lib/apt/lists/*

COPY --from=builder /build/build/bin/huayan_modbus_gateway /usr/local/bin/

ENTRYPOINT ["/usr/local/bin/huayan_modbus_gateway"]
CMD ["--help"]

# Huayan SDK v1.0.0 — Quickstart

Header-only C++20 client library for the Huayan microservice platform.

---

## Installation

### Single-header mode (no build system required)

```cpp
#define HUAYAN_SDK_IMPLEMENTATION  // only needed in one .cpp file
#include <huayan.hpp>

// Use nlohmann/json — must be available in your include path.
// Ubuntu/Debian:  sudo apt install nlohmann-json3-dev
// macOS:          brew install nlohmann-json
// Manual:         https://github.com/nlohmann/json/releases
```

Compile:

```bash
g++ -std=c++20 -I sdk/cpp your_app.cpp -o your_app
```

### CMake integration

```cmake
add_subdirectory(sdk/cpp)
target_link_libraries(your_target PRIVATE huayan::sdk)
```

---

## Quickstart

```cpp
#include "sdk/cpp/huayan.hpp"

int main() {
    huayan::sdk::Client client;

    // Check all services
    auto health = client.health();
    // health["project-mgmt"] == true/false

    // Login
    auto token = client.login("admin", "secret-password");
    // token.accessToken, token.refreshToken, token.username, token.expiresIn

    // Get current user
    auto me = client.auth().getMe();
    // me.username, me.email, me.roles

    // List projects
    auto projects = client.projects().list();
    for (auto& p : projects)
        std::cout << p.id << ": " << p.name << "\n";

    // Create project
    auto proj = client.projects().create("My Project", "Description");

    // Query history
    auto hist = client.history().query("plant1/boiler1/temperature",
                                        "2025-01-01T00:00:00Z",
                                        "2025-01-02T00:00:00Z",
                                        100);
    for (auto& dp : hist.data)
        std::cout << dp.timestamp << " " << dp.value << "\n";

    // Query trends (multiple tags)
    auto trend = client.history().trend({"temp", "pressure"});

    // AI prediction
    auto result = client.ai().predict({5.1, 3.5, 1.4, 0.2});
    // result.prediction, result.probabilities

    // MES orders
    auto order = client.mes().createOrder("ORD-001", "PART-A", 100);
    auto orders = client.mes().listOrders("released");
}
```

---

## Service clients

| Client | Class | Default URL | Key methods |
|---|---|---|---|
| Auth | `sdk::AuthClient` | `http://localhost:8082` | `login()`, `getMe()`, `listUsers()` |
| Projects | `sdk::ProjectClient` | `http://localhost:8081` | `create()`, `list()`, `get()`, `remove()` |
| History | `sdk::HistoryClient` | `http://localhost:8086` | `query()`, `trend()` |
| AI | `sdk::AIClient` | `http://localhost:8083` | `predict()` |
| MES | `sdk::MesClient` | `http://localhost:8085` | `createOrder()`, `listOrders()` |

---

## Configuration

```cpp
huayan::sdk::Config config;
config.userUrl    = "https://auth.example.com:8082";
config.projectUrl = "https://projects.example.com:8081";
config.historyUrl = "https://history.example.com:8086";
config.timeoutMs  = 10000;

huayan::sdk::Client client(config);
```

---

## Running the examples

```bash
# Basic read (check health, list projects, query history, login)
g++ -std=c++20 -I../cpp sdk/examples/basic_read.cpp -o basic_read
./basic_read

# Write/control (CRUD projects, MES orders, AI prediction)
g++ -std=c++20 -I../cpp sdk/examples/write_control.cpp -o write_control
./write_control http://localhost:8081
```

---

## Error handling

```cpp
try {
    auto result = client.history().query("missing_tag");
} catch (const huayan::sdk::Error& e) {
    std::cerr << "HTTP " << e.httpStatus << ": " << e.what() << "\n";
    // e.httpStatus == 400, 404, 500, 503
    // e.what() contains the error message
}
```

---

## API reference

Full OpenAPI 3.0 specification: [`docs/03-architecture/api-reference/openapi.yaml`](openapi.yaml)

---

## License

Apache 2.0 — same as Huayan.

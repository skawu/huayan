# Example: Security Review for a PR

## Scenario

PR adds an MQTT connection helper and modifies CMakeLists.txt to link a new dependency.

## Input Materials

- PR diff
- New: `shared/core/protocol/MqttConnector.cpp` (example path — not verified)
- Modified: `CMakeLists.txt`
- New dependency: `mqtt-client` (example — license not verified)

## Invoked Skill

- `security-buddy`

## Execution Steps

1. Secrets scan for hardcoded broker URLs, passwords, client IDs.
2. Config check for .env or production config.
3. Log leak check for credentials in logs.
4. License check for GPL-only / Commercial-only (example — verify per dependency).
5. Command injection and path traversal checks.

## Expected Output

| Check | Status | Finding |
|-------|--------|---------|
| Secrets | pass | No hardcoded credentials |
| License | (example) | Verify per actual dependency |

## Forbidden

- Do not approve if secrets or GPL-only dependencies found.
- Do not commit secrets — report and rotate.

# Example: Security Review for a PR

## Scenario

A PR adds a new MQTT connection helper in `shared/core/protocol/` and modifies `CMakeLists.txt` to link a new dependency.

## Input Materials

- PR diff
- New file: `shared/core/protocol/MqttConnector.cpp` (example path)
- Modified: `CMakeLists.txt`
- New dependency: `mqtt-client` library (example — license not verified)

## Invoked Skill / Command

- `security-buddy` skill (via `review` command)

## Execution Steps

1. **Secrets scan**: search for hardcoded broker URLs, passwords, client IDs.
2. **Config check**: no .env or production config committed.
3. **Log leak check**: no credentials written to logs.
4. **License check**: verify new dependency license for GPL-only or Commercial-only risk (example — actual license result must be verified per dependency).
5. **Command injection**: no shell commands with unsanitized input.
6. **Path traversal**: no file operations with user-controlled paths.

## Expected Output

| Check | Status | Finding |
|-------|--------|---------|
| Secrets | pass | No hardcoded credentials |
| Config | pass | No production config |
| Log leaks | pass | No sensitive data in logs |
| License | (example) | mqtt-client — verify license result per actual dependency |
| Command injection | pass | No shell commands |
| Path traversal | pass | No file operations |

## Forbidden

- Do not approve if any secrets or GPL-only dependencies are found.
- Do not commit secrets — report and rotate.

## Huayan Checkpoints

- [ ] GPL-only / Commercial-only dependency check
- [ ] Hardcoded credentials scan
- [ ] ProtocolAdapter chain not bypassed

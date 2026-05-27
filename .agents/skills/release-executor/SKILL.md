# release-executor

## When to use

When a release gate is triggered and release assets need to be prepared, verified, and documented.

## Inputs

- Release version (e.g. `v0.1`, `v1.0.0.0`)
- Release gate doc path (e.g. `docs/02-roadmap/v0.1-runtime-release-gate.md`)
- Release readiness checklist (e.g. `docs/07-release/v0.1-release-readiness-checklist.md`)
- Manual acceptance doc (e.g. `docs/07-release/v1.0-manual-acceptance.md`)

## Execution flow

### 1. Pre-release validation

```bash
# Build
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build

# Test
cd build && ctest --output-on-failure

# Encoding
python tools/ai-governance/check_text_encoding.py

# Visual startup check
pwsh tools/validation/visual/Invoke-VisualStartupCheck.ps1
```

### 2. Release evidence collection

- Capture screenshots (use `screenshot-capture` skill)
- Capture screen recordings (use `screen-recording` skill)
- Run manual acceptance steps from the applicable acceptance doc

### 3. Version bump

Update version in:
- `CMakeLists.txt` — `project(... VERSION ...)`
- `docs/07-release/release-assets-v1.md` (if applicable)

### 4. Release note

Draft release summary covering:
- New features (since last release)
- Fixed issues
- Known limitations
- Release assets (binaries, packages)

### 5. Release gate decision

Check each criteria from the release gate doc. If any fails → block with reason.
If all pass → flag for Owner Gate final approval.

## Output

```markdown
## Release Gate Check — v<x.y.z>

| Criteria | Status | Evidence |
|----------|--------|----------|
| Build | ✅ pass | build exit 0 |
| Tests | ✅ pass | ctest all pass |
| Encoding | ✅ pass | no encoding errors |
| Visual startup | ✅ pass | window handle OK |
| Screenshots | ✅ captured | docs/07-release/screenshots/ |
| Manual acceptance | ✅ pass | checklist complete |

## Release assets
- Binary: `build/bin/SCADARuntime`
- Binary: `build/bin/SCADADesigner`
- Package: `build/HuayanSCADA-<version>-Linux.deb`
```

## Forbidden

- Do not merge a release PR without Owner Gate final approval.
- Do not create release assets that skip the validation steps.
- Do not modify release gate criteria mid-cycle without a new Issue.

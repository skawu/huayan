# screen-recording

## When to use

When screen recordings are needed for release demonstration, acceptance evidence, or product documentation.

## Policy reference

See `docs/07-release/screenshot-and-visual-evidence-policy.md` for shared governance rules (screenshot policy also applies to recordings).

## Capture methods

### Runtime `--record` mode

Runtime supports a built-in recording mode (commit `b405cc3`):

```bash
./build/bin/SCADARuntime --record <output.mp4>
```

### Manual recording

Use system tools:
- Windows: `OBS Studio`, `ShareX`, Windows Game Bar (`Win+G`)
- Linux: `OBS Studio`, `gnome-screen-recorder`

### Key parameters

| Parameter | Recommendation |
|-----------|---------------|
| Format | MP4 (H.264) |
| Resolution | Native window resolution |
| FPS | 15-30 (balance quality vs size) |
| Duration | Keep under 30s per clip unless demonstrating complex workflow |
| File size | Max 50MB per file |

## Content requirements

Same as screenshots (`screenshot-capture` skill):

✅ Allowed:
- Product window only
- Feature demonstration flow

❌ Forbidden:
- Desktop background / IDE window
- Personal information
- Local file paths / usernames
- Terminal commands

## Storage

| Type | Path | Can commit? |
|------|------|-------------|
| Debug/temp | `build/validation/visual/` | ❌ No |
| Release evidence | `docs/07-release/screenshots/` | ✅ Yes, after review |

File naming: `<version>_<component>_<description>.mp4`

## Evidence output

```markdown
## Recordings captured
| File | Component | Duration | Size | Status |
|------|-----------|----------|------|--------|
| docs/07-release/screenshots/v1.0_runtime_mining.mp4 | Runtime | 15s | 8MB | ✅ verified |
```

# screenshot-capture

## When to use

When screenshots are needed for release evidence, product documentation, or visual acceptance.

## Policy reference

See `docs/07-release/screenshot-and-visual-evidence-policy.md` for governance rules.

## Capture rules

### Tooling

Use `tools/validation/visual/Invoke-VisualStartupCheck.ps1` with `-CaptureScreenshot` flag:

```powershell
pwsh tools/validation/visual/Invoke-VisualStartupCheck.ps1 -CaptureScreenshot
```

Or use system screenshot tool for manual capture:
- Windows: `Snipping Tool`, `ShareX`
- Linux: `gnome-screenshot`, `flameshot`

### Content requirements

Screenshot must contain ONLY product window content:

✅ Allowed:
- Designer / Runtime window
- Dialog boxes
- Tool windows

❌ Forbidden:
- Desktop background
- IDE window
- Local file paths
- Username
- Terminal commands
- Personal information
- Unrelated windows

### Temp vs permanent

| Type | Path | Can commit? |
|------|------|-------------|
| Debug/temp | `build/validation/visual/` | ❌ No |
| Release evidence | `docs/07-release/screenshots/` | ✅ Yes, after review |

### Before committing

1. Human review: verify content compliance.
2. File format: PNG preferred, max 2MB each.
3. File naming: `<version>_<component>_<description>.png` (e.g. `v1.0_runtime_overview.png`).
4. Verify no personal info leaked.

## Evidence output

```markdown
## Screenshots captured
| File | Component | Content | Status |
|------|-----------|---------|--------|
| docs/07-release/screenshots/v1.0_runtime_overview.png | Runtime | Main window overview | ✅ verified |
```

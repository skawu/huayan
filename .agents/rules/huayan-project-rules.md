# Huayan Project Rules

## Project Definition

Huayan is a **model-driven industrial application platform**. SCADA/HMI is only one runtime visualization, monitoring, and delivery form. It must not be used as the top-level project definition.

## AI Agent Rules

- `.agents/` is the only canonical AI Agent asset directory.
- Tool-specific directories are compatibility layers only.
- Only Atomic Tasks can be implemented directly.
- Chat only carries GitHub pointers, never full task bodies.
- `Issue completed = PR merged-main + source branch deleted + result written back`.
- External Skills or Plugins require Owner Gate before use.
- Workers may not add external tools to default project config.

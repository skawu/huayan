# Architecture Note

Updated: 2026-06-16  
Related: #741, #743

This directory is a historical mixed implementation area.

For V0.2 work, new feature development should use the new architecture locations:

- `src/model/project-model/`
- `src/messaging/`
- `src/adapters/`
- `services/hy-*`

Worker rule:

- Do not add new feature work here.
- Use this directory only as migration reference or temporary compatibility area.
- Check #741 and #743 before changing files here.

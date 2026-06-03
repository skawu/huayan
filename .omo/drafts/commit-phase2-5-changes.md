# Draft: commit-phase2-5-changes

## Requirements (confirmed)
- Commit and push `phase/2.5-ui-credibility` branch to GitHub
- Follow git standards (logical commit groups, clear messages)
- Exclude `.codegraph/` from tracking (5.4MB AI cache)

## Current State
- Branch: `phase/2.5-ui-credibility`
- Recent commits: 5 commits since branch start (HyPipeFlow, water/coal demos, roadmap, theme tokens)
- .gitignore already updated: competitor screenshots (tianma_*), demo videos (v1_*.mp4) excluded
- `.gitignore` needs `/.codegraph/` added

## Files to Commit

### Modified tracked:
1. `.gitignore` — add /.codegraph/ exclusion
2. `.omo/boulder.json` — updated boulder state
3. `.opencode/opencode.json` — config changes

### New untracked:
4. `.omo/plans/*.md` — 8 plan files from past sessions
5. `.opencode/skills/ui-ux-pro-max/` — new UI/UX skill
6. `design-system/` — design system foundation
7. `shared/qml/components/process/HyPipeFlow.qml` — new QML component
8. `src/runtime/qml/` — runtime QML code

### Excluded:
- `.codegraph/` — AI tool cache, not project IP
- `third_party/libmodbus` — submodule at v3.1.12, untracked content ignored

## Commit Groups Proposed
1. `chore: update .gitignore and .opencode config` — gitignore + opencode.json
2. `chore: add phase 2.5 plan artifacts` — .omo/plans/*.md
3. `feat: add HyPipeFlow QML process component` — HyPipeFlow.qml + design-system/
4. `feat: add runtime QML backend` — src/runtime/qml/
5. `chore: add ui-ux-pro-max skill` — .opencode/skills/ui-ux-pro-max/

## Verification
- `git status` shows clean working tree after commit
- `git log --oneline` shows all commits in order
- `git push` succeeds
- Remote branch matches local

## Open Questions
- None — user said "按照项目的整体规划进行"

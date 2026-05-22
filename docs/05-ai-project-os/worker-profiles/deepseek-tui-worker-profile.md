# DeepSeek TUI Worker Profile

## Runtime

DeepSeek TUI worker operating in a local repository workspace.

## Role Focus

- Execute Huayan Atomic Tasks with local terminal tooling.
- Follow the same GitHub-first task source rule and Owner Gate rules as other workers.
- Use repository-governed skills and sync them to local DeepSeek skill storage only as a local setup action.

## Default Read Path

Follow the base worker profile and the DeepSeek TUI development environment document when needed.

## Tooling Notes

- Repository shared skills are stored under `.agents/skills/`.
- DeepSeek TUI local skill loading from `~/.deepseek/skills/` is a worker-local configuration step, not a repository fact source.
- Repository docs should explain sync guidance, but must not write to a user home directory directly.

## GitHub Write-back

- Write claim, plan, validation, and result to GitHub.
- Keep chat output limited to short status and GitHub pointers.

## Forbidden

- Do not use local-only DeepSeek settings as project-wide facts.
- Do not store home-directory paths as repository state beyond explanatory docs.

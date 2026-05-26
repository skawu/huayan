---
name: security-buddy
description: Scan for security risks: secrets, tokens, certificates, production config, customer data, log leaks, license risks, path traversal, and command injection.
---

# security-buddy

## When to use

- Before creating a PR that touches runtime, shared/core, tools, or scripts.
- When reviewing a PR that involves network, file I/O, or external tool calls.
- When adopting a new dependency or tool.

## Inputs

- PR diff or branch name
- List of changed files
- Any new dependency metadata (for license check)

## Execution flow

1. **Secrets scan**: Search for hardcoded API keys, tokens, passwords, certificates, private keys.
2. **Production config**: Check for committed .env, production URLs, database connection strings.
3. **Customer data**: Check for example files containing real customer names, IPs, or device IDs.
4. **Log leaks**: Check if sensitive data is written to logs.
5. **License**: Check new dependencies for GPL-only or Commercial-only licenses.
6. **Path traversal**: Check file read/write operations for unsanitized user input.
7. **Command injection**: Check shell command calls for unsanitized user input.
8. **MCP / network**: Check for MCP server setup or external network calls without Owner Gate.

## Output format

```markdown
## Security Review

| Check | Status | Finding |
|-------|--------|---------|
| Secrets | pass / fail | ... |
| Production config | pass / fail | ... |
| Customer data | pass / fail | ... |
| Log leaks | pass / fail | ... |
| License | pass / fail | ... |
| Path traversal | pass / fail | ... |
| Command injection | pass / fail | ... |
| MCP / network | pass / fail | ... |

## Remediation
...
```

## Forbidden

- Do not commit secrets to fix them — report them and ask the owner to rotate.
- Do not disable security checks to unblock a PR.
- Do approve GPL-only or Commercial-only dependencies without explicit Owner Gate.

## Huayan-specific rules

- Block any PR with hardcoded API keys, tokens, certs, passwords, or production URLs.
- GPL-only and Commercial-only dependencies are forbidden without Owner Gate approval.
- MCP server setup, credentials, webhooks, or network permissions require Owner Gate.

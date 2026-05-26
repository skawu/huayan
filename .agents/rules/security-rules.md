# Security Rules

> Status: canonical

## Secrets

Never commit:
- API keys, tokens, certificates, passwords
- Production configuration or URLs
- Customer data

## Code Security

- No command injection — sanitize all user input passed to shell commands.
- No path traversal — validate file paths when reading/writing files.
- No credentials in logs.

## External Access

- MCP server setup, credentials, webhooks, and network permissions require Owner Gate.
- External Skills and Plugins require Owner Gate before use or evaluation.
- Workers may not add external tools to default project config.

## Licensing

- GPL-only and Commercial-only dependencies are forbidden without explicit Owner Gate.
- All new dependencies must have their license verified before PR merge.

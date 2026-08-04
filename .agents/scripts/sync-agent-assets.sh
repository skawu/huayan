#!/usr/bin/env bash
# Thin Unix wrapper for the canonical offline adapter sync implementation.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
PYTHON_BIN="${PYTHON:-python3}"

if [ "$#" -eq 0 ]; then
  set -- --check
fi

exec "$PYTHON_BIN" "$ROOT/.agents/scripts/sync_agent_assets.py" --repo-root "$ROOT" "$@"

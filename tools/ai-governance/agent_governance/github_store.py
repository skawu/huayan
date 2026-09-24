"""Root-bound public façade for the ONE GitHub canonical-facts Store.

#2776 Availability A2 keeps the accepted Store implementation intact in the
private ``_github_store_core`` module while making production Store construction
carry an exact repository root.  Fake/injected transports may omit the root;
real ``gh`` children may not.

This is an implementation extraction, not a second Store: all parsing,
pagination, CAS, write exclusion and retry policy remain owned by the core; this
façade only binds the child-process cwd authority.
"""
from __future__ import annotations

import io
import json
import os
from pathlib import Path
from typing import Any, Callable, Sequence

from agent_governance import _github_store_core as _core

# Preserve the historical module surface, including private helpers consumed by
# maintained sibling modules/tests.  Overridden public names are rebound below.
for _name in dir(_core):
    if not _name.startswith("__"):
        globals()[_name] = getattr(_core, _name)

# Stable Host launcher binding.  This is an input, never cwd inference.
ENV_REPO_ROOT = "HUAYAN_ADS_REPO_ROOT"


def _production_root(
    repo_root: str | os.PathLike[str] | None,
    *,
    transport: Callable[..., Any] | None,
) -> Path | None:
    """Resolve explicit Host root; fake transports may stay filesystem-free."""
    raw = repo_root
    if raw is None and transport is None:
        raw = os.environ.get(ENV_REPO_ROOT)
    if raw is None:
        if transport is not None:
            return None
        raise GitHubStoreError(
            "production GitHubStore requires explicit repository root "
            f"(repo_root or {ENV_REPO_ROOT}); cwd inference is forbidden"
        )
    try:
        root = Path(raw).resolve(strict=True)
    except (OSError, RuntimeError) as exc:
        raise GitHubStoreError(f"repository root is unreadable: {exc}") from exc
    if not root.is_dir():
        raise GitHubStoreError(f"repository root is not a directory: {root}")
    return root


class _RepoRootGhTransport(_core.GhTransport):
    """The canonical GhTransport policy with an explicit child cwd."""

    def __init__(self, *, repo_root: Path,
                 policy: TransportPolicy | None = None,
                 progress: ProgressHook | None = None,
                 transport: Callable[..., Any] | None = None) -> None:
        self.repo_root = Path(repo_root)
        super().__init__(policy=policy, progress=progress, transport=transport)

    def _run(self, cmd: Sequence[str], context: str) -> Any:
        transcript = io.StringIO()
        result = obs.run_observable(
            list(cmd),
            step_id=f"github-store:{context}",
            cwd=str(self.repo_root),
            timeout=self.policy.timeout_s,
            heartbeat_interval=self.policy.heartbeat_s,
            stream=transcript,
            no_progress_limit=self.policy.stall_timeout_s,
            first_output_limit=self.policy.first_output_s,
        )
        if (getattr(result, "classification", "")
                == obs.CLASSIFICATION_FIRST_OUTPUT_TIMEOUT):
            raise GitHubStoreError(
                "gh transport produced no first child output within "
                f"{self.policy.first_output_s:.1f}s (bounded provider-response "
                f"liveness), killed at runtime [{context}]")
        if result.stalled:
            raise GitHubStoreError(
                f"gh transport stalled {result.stall_seconds:.1f}s with no child "
                f"output (> {self.policy.stall_timeout_s}s), killed at runtime "
                f"[{context}]")
        if result.timed_out:
            raise GitHubStoreError(f"gh transport exceeded wall-time [{context}]")
        if result.rc != 0:
            raise GitHubStoreError(
                f"gh failed rc={result.rc} [{context}]: "
                f"{(result.stderr or result.stdout or '').strip()[:300]}",
                retryable=True)
        try:
            return json.loads(result.stdout)
        except json.JSONDecodeError as exc:
            raise GitHubStoreError(f"gh JSON invalid [{context}]: {exc}") from exc


class GitHubStore(_core.GitHubStore):
    """ONE Store with production child cwd bound to canonical repository root.

    Production (``transport is None``) fails closed without a root.  Tests may
    inject a fake transport and stay independent of a physical checkout.
    """

    def __init__(self, repo: str, *,
                 repo_root: str | os.PathLike[str] | None = None,
                 transport: Callable[..., Any] | None = None,
                 policy: TransportPolicy | None = None,
                 project_number: int | None = None,
                 write_capability: WriteCapability | None = None,
                 progress: ProgressHook | None = None,
                 default_branch: str | None = None,
                 carrier_lease_reader: (
                     Callable[[], ActiveCarrierLease | None] | None) = None) -> None:
        root = _production_root(repo_root, transport=transport)
        super().__init__(
            repo,
            transport=transport,
            policy=policy,
            project_number=project_number,
            write_capability=write_capability,
            progress=progress,
            default_branch=default_branch,
            carrier_lease_reader=carrier_lease_reader,
        )
        self.repo_root = root
        if transport is None:
            assert root is not None
            self._gh = _RepoRootGhTransport(
                repo_root=root,
                policy=self.policy,
                progress=progress,
                transport=None,
            )


# ``GhTransport`` remains exported for compatibility with deterministic unit
# tests.  Production Store callers never construct it directly; all Store child
# execution goes through the root-bound transport above.  The module-level
# legacy seams are migrated separately before A2 Acceptance.
GhTransport = _core.GhTransport
transport_json = _core.transport_json
make_gh_cmd = _core.make_gh_cmd

__all__ = list(_core.__all__) + ["ENV_REPO_ROOT"]

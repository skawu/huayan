"""Root-bound public façade for the ONE GitHub canonical-facts Store.

#2776 Availability A2 keeps the accepted Store implementation intact in the
private ``_github_store_core`` module while making every real ``gh`` child carry
an exact repository root. Fake/injected transports may stay filesystem-free.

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

for _name in dir(_core):
    if not _name.startswith("__"):
        globals()[_name] = getattr(_core, _name)

ENV_REPO_ROOT = "HUAYAN_ADS_REPO_ROOT"


def _production_root(
    repo_root: str | os.PathLike[str] | None,
    *,
    transport: Callable[..., Any] | None,
) -> Path | None:
    """Resolve an explicitly supplied Host root; never infer it from cwd."""
    raw = repo_root
    if raw is None and transport is None:
        raw = os.environ.get(ENV_REPO_ROOT)
    if raw is None:
        if transport is not None:
            return None
        raise GitHubStoreError(
            "production GitHub transport requires explicit repository root "
            f"(repo_root or {ENV_REPO_ROOT}); cwd inference is forbidden"
        )
    try:
        root = Path(raw).resolve(strict=True)
    except (OSError, RuntimeError) as exc:
        raise GitHubStoreError(f"repository root is unreadable: {exc}") from exc
    if not root.is_dir():
        raise GitHubStoreError(f"repository root is not a directory: {root}")
    return root


class GhTransport(_core.GhTransport):
    """The ONE transport policy with explicit cwd for every real child."""

    def __init__(self, *, repo_root: str | os.PathLike[str] | None = None,
                 policy: TransportPolicy | None = None,
                 progress: ProgressHook | None = None,
                 transport: Callable[..., Any] | None = None) -> None:
        self.repo_root = _production_root(repo_root, transport=transport)
        super().__init__(policy=policy, progress=progress, transport=transport)

    def _run(self, cmd: Sequence[str], context: str) -> Any:
        if self.repo_root is None:
            raise GitHubStoreError(
                f"real child refused without bound repository root [{context}]")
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
    """ONE Store whose production transport is bound to canonical repo root."""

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
            self._gh = GhTransport(
                repo_root=root,
                policy=self.policy,
                progress=progress,
                transport=None,
            )


def transport_json(cmd: Sequence[str], context: str, *,
                   repo_root: str | os.PathLike[str] | None = None,
                   policy: TransportPolicy | None = None,
                   transport: Callable[..., Any] | None = None,
                   write_capability: WriteCapability | None = None) -> Any:
    """Root-bound module seam; write default-deny remains unchanged."""
    args = _command_args(cmd)
    if _is_write_argv(args) and write_capability is None:
        raise GitHubStoreError(
            f"{context}: mutating argv refused by the read-only transport seam; "
            "use an explicit writable Store method or pass a WriteCapability")
    return GhTransport(
        repo_root=repo_root,
        policy=policy,
        transport=transport,
    ).json(list(cmd), context)


def make_gh_cmd(policy: TransportPolicy | None = None,
                transport: Callable[..., Any] | None = None,
                *, repo_root: str | os.PathLike[str] | None = None,
                write_capability: WriteCapability | None = None,
                ) -> Callable[[Sequence[str]], tuple[int, str, str]]:
    """Root-bound legacy tuple adapter over the ONE transport policy."""
    gh = GhTransport(repo_root=repo_root, policy=policy, transport=transport)

    def _adapter(cmd: Sequence[str]) -> tuple[int, str, str]:
        args = _command_args(cmd)
        if _is_write_argv(args) and write_capability is None:
            return 1, "", ("mutating argv refused by the read-only Store "
                           "adapter; use an explicit writable Store method")
        try:
            payload = gh.json(list(cmd), "legacy gh_cmd adapter")
        except GitHubStoreError as exc:
            return 1, "", str(exc)
        return 0, json.dumps(payload), ""

    return _adapter


__all__ = list(_core.__all__) + ["ENV_REPO_ROOT"]

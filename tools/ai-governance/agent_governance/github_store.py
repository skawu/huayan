"""The ONE GitHub canonical-facts Store boundary (#2687 R2).

This module is the single owner of production GitHub I/O for the ADS control
plane:

* one bounded ``gh api`` transport with ONE retry/timeout/error-classification
  policy (no caller may define a second one);
* bounded pagination: page cursors are monotonic and hard-capped, and a
  non-advancing / repeating cursor fails closed instead of silently returning a
  partial snapshot;
* Issue / PR / comments / branch / compare reads;
* append-only canonical record publication with exact post-write readback;
* Issue-body CAS write (read basis -> fingerprint proof -> write -> exact
  readback);
* repository identity as an **explicit constructor input** -- this module never
  embeds a Huayan repository constant;
* explicit separation between read-only (test/fake) transports and the
  production writable capability.

What this Store deliberately does NOT own: resolver decisions, state/lifecycle
legality, Owner/Developer loop policy, admission/priority policy, evidence
business semantics, schedulers, daemons, second queues or second record stores.
"""

from __future__ import annotations

import hashlib
import io
import json
import re
import time
from dataclasses import dataclass, field
from typing import Any, Callable, Iterable, Sequence

from agent_governance import observable_process as obs

# Parse ONLY complete canonical heartbeat records produced by observable_process.
# Never search arbitrary transcript substrings: GitHub JSON payloads may contain
# source/diff/test text that itself mentions ``last_child_output_age=...`` and
# must not be allowed to impersonate liveness metadata (#2687 incident).
_STALL_HEARTBEAT = re.compile(
    r"^HEARTBEAT/LIVENESS step=\S+ "
    r"elapsed=[0-9]+(?:\.[0-9]+)?s "
    r"alive=(?:True|False) "
    r"last_child_output_age=([0-9]+(?:\.[0-9]+)?)s$",
    re.MULTILINE,
)


class GitHubStoreError(RuntimeError):
    """Transport/shape/policy failure at the Store boundary.

    ``retryable`` is set only for transport-class failures (``gh`` exited
    non-zero / could not start).  A silent stall, an exhausted wall-time and an
    unparsable payload are semantic/authority failures and are never retried.
    """

    def __init__(self, message: str, *, retryable: bool = False) -> None:
        super().__init__(message)
        self.retryable = bool(retryable)


#: Pagination safety caps.  ``max_pages`` bounds one enumeration; a cursor that
#: fails to advance fails closed well before the cap is reached.
DEFAULT_MAX_PAGES = 200
DEFAULT_PER_PAGE = 100


@dataclass(frozen=True)
class TransportPolicy:
    """The ONE retry/timeout/progress policy for production GitHub transport."""

    attempts: int = 3
    #: backoff after 1-based attempt k (never used for the final attempt).
    backoffs: tuple[float, ...] = (0.5, 1.0, 0.0)
    #: hard wall-time for one ``gh`` invocation.
    timeout_s: float = 120.0
    #: canonical liveness heartbeat interval while the child runs.
    heartbeat_s: float = 1.0
    #: consecutive seconds with no child output/semantic progress => fail closed.
    stall_timeout_s: float = 3.0
    max_pages: int = DEFAULT_MAX_PAGES
    per_page: int = DEFAULT_PER_PAGE

    def backoff(self, attempt: int) -> float:
        index = attempt - 1
        if 0 <= index < len(self.backoffs):
            return float(self.backoffs[index])
        return 0.0


@dataclass
class ReadBack:
    """Result of an append/CAS write: the live fact re-read after the write."""

    payload: dict[str, Any]
    fingerprint: str
    attempts: int = 1
    extra: dict[str, Any] = field(default_factory=dict)


ProgressHook = Callable[[str, str], None]


class GhTransport:
    """The ONE ``gh`` transport policy (retry / timeout / stall / progress).

    ``transport`` is the single deterministic injection point: production
    passes ``None`` (subprocess via the observable-process contract), tests
    pass a fake.
    """

    def __init__(self, *, policy: TransportPolicy | None = None,
                 progress: ProgressHook | None = None,
                 transport: Callable[..., Any] | None = None) -> None:
        self.policy = policy or TransportPolicy()
        self.progress = progress
        self.transport = transport

    def emit(self, stage: str, detail: str) -> None:
        if self.progress is not None:
            self.progress(stage, detail)

    def json(self, cmd: Sequence[str], context: str) -> Any:
        if self.transport is not None:
            return self.transport(list(cmd), context)
        last: Exception | None = None
        for attempt in range(1, self.policy.attempts + 1):
            try:
                self.emit("transport", f"{context} attempt={attempt}")
                return self._run(cmd, context)
            except GitHubStoreError as exc:
                last = exc
                if not exc.retryable:
                    raise  # stall / wall-time / semantic failure: never retried
                if attempt < self.policy.attempts:
                    self.emit("transport-retry", f"{context} attempt={attempt}")
                    time.sleep(self.policy.backoff(attempt))
        raise GitHubStoreError(f"gh transport failed [{context}]: {last}")

    def _run(self, cmd: Sequence[str], context: str) -> Any:
        """Run one child through the observable-process contract.

        The child always emits canonical liveness heartbeats and is bounded by a
        hard wall-time.  A gap between real child outputs longer than
        ``stall_timeout_s`` is a silent stall: the attempt fails closed instead
        of being masked by a retry.
        """
        transcript = io.StringIO()
        result = obs.run_observable(
            list(cmd),
            step_id=f"github-store:{context}",
            timeout=self.policy.timeout_s,
            heartbeat_interval=self.policy.heartbeat_s,
            stream=transcript,
        )
        stall = max_stall_seconds(transcript.getvalue())
        if stall > self.policy.stall_timeout_s:
            raise GitHubStoreError(
                f"gh transport stalled {stall:.1f}s with no child output "
                f"(> {self.policy.stall_timeout_s}s) [{context}]")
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


class GitHubStore:
    """One repo-scoped GitHub canonical-facts Store.

    ``transport`` is the single injection point for deterministic tests: it is
    called as ``transport(cmd, context) -> parsed-json``.  When no transport is
    injected the production ``gh`` transport (with ``TransportPolicy``) is used.

    ``allow_write`` is the production writable capability.  Test/fake stores are
    constructed with ``allow_write=False`` so a test path can never mutate the
    real GitHub repository (#2646).
    """

    def __init__(self, repo: str, *, transport: Callable[..., Any] | None = None,
                 policy: TransportPolicy | None = None,
                 project_number: int | None = None,
                 allow_write: bool = True,
                 progress: ProgressHook | None = None) -> None:
        value = str(repo or "").strip()
        if value.count("/") != 1 or any(not part for part in value.split("/")):
            raise GitHubStoreError(f"repository identity must be 'owner/name': {repo!r}")
        self.repo = value
        self.policy = policy or TransportPolicy()
        self.project_number = project_number
        self.allow_write = bool(allow_write)
        self._progress = progress
        self._gh = GhTransport(policy=self.policy, progress=progress,
                               transport=transport)
        self.requests = 0

    def _emit(self, stage: str, detail: str) -> None:
        self._gh.emit(stage, detail)

    def json(self, cmd: Sequence[str], context: str) -> Any:
        """One transport call with the single bounded retry policy."""
        self.requests += 1
        return self._gh.json(list(cmd), context)

    def _api(self, endpoint: str, context: str) -> Any:
        return self.json(["gh", "api", endpoint], context)

    # ------------------------------------------------------------------ #
    # reads
    # ------------------------------------------------------------------ #
    def read_issue(self, issue: int) -> dict[str, Any]:
        data = self._api(f"repos/{self.repo}/issues/{int(issue)}",
                         f"read issue #{issue}")
        if not isinstance(data, dict):
            raise GitHubStoreError(f"issue payload unreadable for #{issue}")
        return data

    def read_issue_body(self, issue: int) -> str:
        return str(self.read_issue(issue).get("body") or "")

    def fetch_comments(self, issue: int, *, per_page: int | None = None) -> list[dict]:
        """Complete paged comments for one Issue (fail-closed pagination)."""
        page_size = int(per_page or self.policy.per_page)
        out: list[dict] = []
        for batch in self._paginate(
                f"repos/{self.repo}/issues/{int(issue)}/comments",
                f"comments #{issue}", per_page=page_size):
            out.extend(batch)
        return out

    def list_open_issues(self, *, per_page: int | None = None) -> list[dict]:
        """Page-bounded OPEN Issue snapshot (Pull Requests excluded).

        The list response already carries each Issue ``body``, so callers that
        only need Work Control state never have to issue per-Issue detail GETs
        (#2687 N+1 elimination).
        """
        page_size = int(per_page or self.policy.per_page)
        out: list[dict] = []
        for batch in self._paginate(
                f"repos/{self.repo}/issues?state=open",
                "open issues", per_page=page_size):
            out.extend(item for item in batch if "pull_request" not in item)
        return out

    def fetch_open_prs_for_branch(self, branch: str,
                                  *, per_page: int | None = None) -> list[dict]:
        """Canonical-branch-exact OPEN PR facts (fail-closed)."""
        page_size = int(per_page or self.policy.per_page)
        out: list[dict] = []
        for batch in self._paginate(
                f"repos/{self.repo}/pulls?state=open&base=main",
                f"open PRs for {branch}", per_page=page_size):
            for item in batch:
                head = item.get("head") or {}
                if head.get("ref") == branch:
                    out.append(item)
        return out

    def read_pr(self, pr: int) -> dict[str, Any]:
        data = self._api(f"repos/{self.repo}/pulls/{int(pr)}", f"read PR #{pr}")
        if not isinstance(data, dict):
            raise GitHubStoreError(f"PR payload unreadable for #{pr}")
        return data

    def read_branch_head(self, branch: str) -> str:
        data = self._api(f"repos/{self.repo}/branches/{branch}",
                         f"branch {branch}")
        sha = str(((data or {}).get("commit") or {}).get("sha") or "").lower()
        if not sha:
            raise GitHubStoreError(f"branch {branch} has no readable head")
        return sha

    def compare(self, base: str, head: str) -> dict[str, Any]:
        data = self._api(f"repos/{self.repo}/compare/{base}...{head}",
                         f"compare {base[:12]}..{head[:12]}")
        if not isinstance(data, dict):
            raise GitHubStoreError("compare payload unreadable")
        return data

    def repository_visibility(self) -> str:
        data = self._api(f"repos/{self.repo}", "repository visibility")
        return str((data or {}).get("visibility") or "")

    def _paginate(self, endpoint: str, context: str, *,
                  per_page: int) -> Iterable[list[dict]]:
        """Monotonic, hard-capped pagination.

        A page that repeats a previously seen fingerprint (cursor not moving) or
        exceeds ``max_pages`` fails closed: a partial snapshot is never returned
        as if it were complete.
        """
        seen: set[str] = set()
        page = 1
        while True:
            if page > self.policy.max_pages:
                raise GitHubStoreError(
                    f"{context}: pagination exceeded cap "
                    f"{self.policy.max_pages} pages")
            sep = "&" if "?" in endpoint else "?"
            batch = self._api(
                f"{endpoint}{sep}per_page={per_page}&page={page}",
                f"{context} p{page}")
            if not isinstance(batch, list):
                raise GitHubStoreError(f"{context} returned non-list at p{page}")
            fingerprint = hashlib.sha256(
                json.dumps(batch, sort_keys=True, default=str).encode("utf-8")
            ).hexdigest()
            if fingerprint in seen:
                raise GitHubStoreError(
                    f"{context}: page {page} repeated a previous cursor "
                    "(pagination not advancing)")
            seen.add(fingerprint)
            if not batch:
                return
            if page > 1:
                self._emit("pagination", f"{context} p{page}")
            yield [item for item in batch if isinstance(item, dict)]
            if len(batch) < per_page:
                return
            page += 1

    # ------------------------------------------------------------------ #
    # writes (append-only publication + CAS)
    # ------------------------------------------------------------------ #
    def _require_write(self, action: str) -> None:
        if not self.allow_write:
            raise GitHubStoreError(
                f"{action} refused: this Store is read-only "
                "(test/fake capability; production writable capability required)")

    def create_comment(self, issue: int, body: str,
                       verifier: Callable[[dict[str, Any]], bool] | None = None,
                       ) -> ReadBack:
        """Append-only publication + exact post-write readback.

        The readback re-reads the live comment facts and asserts the intended
        record is present; a missing/mismatching readback fails closed.
        """
        self._require_write("create_comment")
        payload = self.json(
            ["gh", "api", f"repos/{self.repo}/issues/{int(issue)}/comments",
             "-f", f"body={body}"],
            f"append comment #{issue}")
        if not isinstance(payload, dict) or not payload.get("id"):
            raise GitHubStoreError("comment write did not return identity")
        readback = self._reread_comment(issue, int(payload["id"]))
        if verifier is not None and not verifier(readback):
            raise GitHubStoreError("append readback did not prove the record")
        return ReadBack(payload=readback,
                        fingerprint=_fingerprint(readback))

    def _reread_comment(self, issue: int, comment_id: int) -> dict[str, Any]:
        for comment in self.fetch_comments(issue):
            if int(comment.get("id") or 0) == int(comment_id):
                return comment
        raise GitHubStoreError(
            f"post-write readback missing comment {comment_id} on #{issue}")

    def patch_issue_body(self, issue: int, body: str, *,
                         expected_basis: str) -> ReadBack:
        """Issue-body CAS: read basis -> fingerprint proof -> write -> readback."""
        self._require_write("patch_issue_body")
        live = self.read_issue_body(issue)
        if _fingerprint(live) != _fingerprint(expected_basis):
            raise GitHubStoreError(
                f"issue #{issue} body changed since the read basis; "
                "refusing a non-CAS write")
        payload = self.json(
            ["gh", "api", "--method", "PATCH", f"repos/{self.repo}/issues/{int(issue)}",
             "-F", f"body={body}"],
            f"patch issue #{issue}")
        readback = self.read_issue_body(issue)
        if _fingerprint(readback) != _fingerprint(body):
            raise GitHubStoreError(
                f"issue #{issue} readback does not match the intended body")
        return ReadBack(payload={"body": readback},
                        fingerprint=_fingerprint(readback))


def transport_json(cmd: Sequence[str], context: str, *,
                   policy: TransportPolicy | None = None,
                   transport: Callable[..., Any] | None = None) -> Any:
    """The ONE production transport policy, usable without Store state.

    Native-v2 consumers that still build explicit ``gh`` argv delegate here so
    that no second retry/timeout/classification policy exists in the tree.
    """
    return GhTransport(policy=policy, transport=transport).json(list(cmd),
                                                                context)


def _fingerprint(value: str) -> str:
    return hashlib.sha256(str(value).encode("utf-8")).hexdigest()


def max_stall_seconds(transcript: str) -> float:
    """Largest real child-output gap from canonical observable heartbeats only.

    The transcript also carries child stdout/stderr.  Those payloads are
    untrusted data and may contain source, diff or test strings that mention
    ``last_child_output_age``.  Only complete heartbeat records emitted by the
    observable-process control channel are eligible liveness facts; arbitrary
    payload substrings are ignored.
    """
    ages = [
        float(match.group(1))
        for match in _STALL_HEARTBEAT.finditer(transcript or "")
    ]
    return max(ages) if ages else 0.0


__all__ = [
    "DEFAULT_MAX_PAGES",
    "DEFAULT_PER_PAGE",
    "GitHubStore",
    "GitHubStoreError",
    "ReadBack",
    "TransportPolicy",
]

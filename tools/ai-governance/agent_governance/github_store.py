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
import json
import re
import sys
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

    ``outcome_unknown`` (F11) marks a **mutation** whose client-side outcome is
    unknown: the request may already have been applied even though the response
    was lost.  Such a failure is never retried and never counted as "not done";
    the canonical record must be fresh-read before any further action.
    """

    def __init__(self, message: str, *, retryable: bool = False,
                 outcome_unknown: bool = False,
                 excluded: bool = False) -> None:
        super().__init__(message)
        self.retryable = bool(retryable)
        self.outcome_unknown = bool(outcome_unknown)
        #: F12: the write was refused because another mutation-capable writer
        #: holds the carrier's active source-write lease.
        self.excluded = bool(excluded)


#: F11 ``store_mutation_ambiguous_retry``: stable code for an ambiguous mutation
#: outcome.  A mutation that may have been applied is reported with this code and
#: is never blindly retried (a lost-response POST must not duplicate the canonical
#: record; a lost-response PATCH must fresh-read instead of retrying a stale
#: basis).
MUTATION_OUTCOME_UNKNOWN = "MUTATION_OUTCOME_UNKNOWN"


#: Pagination safety caps.  ``max_pages`` bounds one enumeration; a cursor that
#: fails to advance fails closed well before the cap is reached.
DEFAULT_MAX_PAGES = 200
#: Independent TOTAL-item cap.  ``max_pages`` alone is not sufficient: a page
#: that returns fewer items than ``per_page`` still terminates the walk, so a
#: provider that keeps yielding under-sized pages could otherwise accumulate
#: unbounded items.  Exceeding this cap fails closed rather than returning a
#: partial snapshot as if it were complete.
DEFAULT_MAX_ITEMS = 5000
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
    #: consecutive seconds with no real child output/semantic progress => the
    #: child is killed *during execution* and the attempt fails closed.  This is
    #: a runtime stop predicate, never a post-hoc transcript judgement.
    stall_timeout_s: float = 3.0
    #: Bounded wait for the FIRST real child output (#2770 packet-006).  ``gh``
    #: JSON reads are atomic/end-buffered: a healthy cold invocation may
    #: legitimately emit nothing until the provider response completes, so the
    #: post-output stall budget alone would misclassify cold provider latency as
    #: a semantic stall.  Once the first real byte arrives, ``stall_timeout_s``
    #: governs again and a later silent stall still fails closed.
    first_output_s: float = 15.0
    max_pages: int = DEFAULT_MAX_PAGES
    max_items: int = DEFAULT_MAX_ITEMS
    per_page: int = DEFAULT_PER_PAGE

    def backoff(self, attempt: int) -> float:
        index = attempt - 1
        if 0 <= index < len(self.backoffs):
            return float(self.backoffs[index])
        return 0.0


class WriteCapability:
    """Explicit production writable capability.

    Write ability is a **capability object**, not a boolean flag, so that a
    default-constructed or fake Store cannot accidentally become writable: the
    production call site must construct this deliberately and pass it in.  This
    keeps the Store default-deny (frozen #2687 R2 contract).

    F12 ``owner_cloud_source_write_guard``: the capability may also carry the
    stable writer/workspace and the **active** lease it believes it holds, so a
    Store whose carrier is currently owned by a different lease can refuse a
    second mutation-capable writer before any transport call.
    """

    __slots__ = ("reason", "writer_id", "workspace_id", "lease_id")

    def __init__(self, reason: str, *, writer_id: str = "",
                 workspace_id: str = "", lease_id: str = ""):
        value = str(reason or "").strip()
        if not value:
            raise GitHubStoreError("WriteCapability requires a non-empty reason")
        self.reason = value
        self.writer_id = str(writer_id or "").strip()
        self.workspace_id = str(workspace_id or "").strip()
        self.lease_id = str(lease_id or "").strip()

    def __repr__(self) -> str:  # pragma: no cover - diagnostics only
        return f"WriteCapability({self.reason!r})"


#: F12: stable code for a source/ref write refused because the carrier is held by
#: another active mutation-capable writer (an active Local invocation lease).
CARRIER_SOURCE_WRITE_EXCLUDED = "CARRIER_SOURCE_WRITE_EXCLUDED"


@dataclass(frozen=True)
class ActiveCarrierLease:
    """The carrier's active source-write lease as observed by its reader (F12)."""

    lease_id: str
    writer_id: str = ""
    workspace_id: str = ""
    carrier: str = ""


#: GraphQL operation keywords that make a ``gh api graphql`` call a mutation.
_GRAPHQL_WRITE_KEYWORDS = ("mutation", "subscription")

#: The only endpoint this classifier can inspect, and the only channel it can
#: prove an operation class from: an explicitly **raw** ``query`` field value.
_GRAPHQL_ENDPOINT = "graphql"
_GRAPHQL_QUERY_FIELD = "query"
_GRAPHQL_RAW_FLAGS = ("-f", "--raw-field")
_GRAPHQL_TYPED_FLAGS = ("-F", "--field")
_GH_API_SUBCOMMAND = "api"

#: ``gh api`` options that consume a following value in the separated form.
#: The endpoint proof must skip these, otherwise an option *value* equal to
#: ``graphql`` could masquerade as the endpoint token (RC-1).
_VALUE_TAKING_OPTIONS = frozenset({
    "-X", "--method", "-f", "--raw-field", "-F", "--field", "-H", "--header",
    "-q", "--jq", "-t", "--template", "--input", "--hostname", "--cache",
    "-p", "--preview", "-R", "--repo", "--log",
})


def _api_endpoint(args: Sequence[str]) -> str | None:
    """Return the positional endpoint token of a ``gh api`` argv, else ``None``.

    RC-1: the GraphQL carve-out may only be activated by the *real* endpoint
    token.  An argv-wide token scan would let an option value (for example
    ``--hostname graphql``) or an unrelated positional argument activate it.

    Both canonical argv shapes are handled: the raw ``["gh", "api", ...]`` form
    and the ``_command_args()`` normalized ``[<endpoint>, ...]`` form the Store
    actually hands to :func:`_is_write_argv`.
    """
    tokens = [str(a) for a in args]
    if tokens[:2] == ["gh", _GH_API_SUBCOMMAND]:
        index = 2
    elif tokens[:1] == [_GH_API_SUBCOMMAND]:
        index = 1
    else:
        index = 0
    while index < len(tokens):
        token = tokens[index]
        if token.startswith("-"):
            index += 2 if token in _VALUE_TAKING_OPTIONS else 1
            continue
        return token
    return None


def _field_name(value: str) -> str:
    """Field name of a ``name=value`` gh api field argument (lowercased)."""
    return value.split("=", 1)[0].strip().lower()


def _is_field_arg(value: str) -> bool:
    """A recognized field option must carry a parseable ``name=value`` (RC-2)."""
    return "=" in value and bool(_field_name(value))


def _graphql_is_read_only(args: Sequence[str]) -> bool | None:
    """Classify a ``gh api graphql`` argv: ``True``/``False``, else ``None``.

    F1 (#2788/#2840): ``gh api graphql`` is POST-only, so method pinning can
    never prove a read; only a directly inspectable operation text can.  This
    classifier is deliberately minimal and fails closed for every shape it
    cannot prove:

    * the **endpoint token** must be exactly ``graphql`` (case-sensitive);
      ``GraphQL``, ``graphql?...`` and ``graphql/...`` are graphql-like but not
      inspectable, and neither an option value nor another positional argument
      equal to ``graphql`` may activate the carve-out;
    * exactly one **raw** ``query`` field (``-f``/``--raw-field``) may prove the
      operation class; a typed ``-F``/``--field query=...`` value is not
      inspectable and fails closed (raw/typed identity is never collapsed);
    * a recognized field option whose argument is missing or is not a parseable
      ``name=value`` fails closed instead of being silently skipped;
    * ``--input`` bodies, missing or multiple query channels, and any
      ``mutation``/``subscription`` operation text fail closed;
    * other channels (e.g. ``variables``) may coexist but prove nothing.
    """
    endpoint = _api_endpoint(args)
    if endpoint is None:
        return None
    if endpoint != _GRAPHQL_ENDPOINT:
        if endpoint.lower().startswith(_GRAPHQL_ENDPOINT):
            # ``GraphQL`` / ``graphql?...`` / ``graphql/...``: graphql-like but
            # not the inspectable endpoint -> fail closed, never the REST path.
            return False
        return None

    raw_args = [str(a) for a in args]
    lowered = [a.lower() for a in raw_args]
    if any(a == "--input" or a.startswith("--input=") for a in lowered):
        return False

    raw_fields: list[str] = []
    typed_fields: list[str] = []
    index = 0
    while index < len(raw_args):
        token = raw_args[index]
        if token in _GRAPHQL_RAW_FLAGS:
            if index + 1 >= len(raw_args) or not _is_field_arg(raw_args[index + 1]):
                return False
            raw_fields.append(raw_args[index + 1])
            index += 2
            continue
        if token in _GRAPHQL_TYPED_FLAGS:
            if index + 1 >= len(raw_args) or not _is_field_arg(raw_args[index + 1]):
                return False
            typed_fields.append(raw_args[index + 1])
            index += 2
            continue
        if token.startswith("-f=") or token.startswith("-F="):
            # undocumented attached short-form shapes are never inspectable
            return False
        if token.startswith("--raw-field="):
            value = token.split("=", 1)[1]
            if not _is_field_arg(value):
                return False
            raw_fields.append(value)
        elif token.startswith("--field="):
            value = token.split("=", 1)[1]
            if not _is_field_arg(value):
                return False
            typed_fields.append(value)
        index += 1

    if any(_field_name(value) == _GRAPHQL_QUERY_FIELD for value in typed_fields):
        return False

    queries = [
        value.split("=", 1)[1]
        for value in raw_fields
        if _field_name(value) == _GRAPHQL_QUERY_FIELD
    ]
    if len(queries) != 1:
        return False
    body = queries[0].lower()
    return not any(keyword in body for keyword in _GRAPHQL_WRITE_KEYWORDS)


def _is_write_argv(args: Sequence[str]) -> bool:
    """Classify a ``gh api`` argument vector as mutating (default: write).

    ``gh api`` infers POST whenever field args are present and no method is
    pinned, so for REST the only read shape is an explicit ``--method GET``/
    ``-X GET`` with no field args.  ``gh api graphql`` is handled by
    :func:`_graphql_is_read_only` because its transport is POST regardless of
    intent.  The classifier is deliberately conservative: an argv it cannot
    prove is a read is treated as a write and must be refused unless a writable
    capability is present.
    """
    graphql_read_only = _graphql_is_read_only(args)
    if graphql_read_only is not None:
        return not graphql_read_only

    lowered = [str(a).lower() for a in args]
    method = ""
    for index, token in enumerate(lowered):
        if token in ("--method", "-x") and index + 1 < len(lowered):
            method = lowered[index + 1]
    has_field = any(a in ("-f", "--raw-field", "--input")
                    or a.startswith("--field=")
                    or a == "--field"
                    or a.startswith("-f")
                    for a in lowered)
    if method:
        return method != "get"
    return has_field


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

    def json(self, cmd: Sequence[str], context: str, *,
             attempts: int | None = None) -> Any:
        """Run one call under the ONE bounded retry policy.

        ``attempts`` may only **lower** the budget (F11 uses ``attempts=1`` for
        mutations): a mutation must never be blindly retried, because the
        request may already have been applied when its response was lost.
        """
        if self.transport is not None:
            return self.transport(list(cmd), context)
        last: Exception | None = None
        budget = self.policy.attempts if attempts is None else max(1, int(attempts))
        for attempt in range(1, budget + 1):
            try:
                self.emit("transport", f"{context} attempt={attempt}")
                return self._run(cmd, context)
            except GitHubStoreError as exc:
                last = exc
                if not exc.retryable:
                    raise  # stall / wall-time / semantic failure: never retried
                if attempt < budget:
                    self.emit("transport-retry", f"{context} attempt={attempt}")
                    time.sleep(self.policy.backoff(attempt))
        raise GitHubStoreError(f"gh transport failed [{context}]: {last}")

    def _run(self, cmd: Sequence[str], context: str) -> Any:
        """Run one child through the observable-process contract.

        The child emits canonical liveness heartbeats for observability, but the
        control-plane transport must never be kept alive by synthetic liveness.
        ``no_progress_limit`` is therefore passed to the primitive as a **runtime
        stop predicate**: the child is killed *during execution* once real child
        output has been silent past ``stall_timeout_s``.  The ``timeout_s`` wall
        remains only a hard outer bound and is never the no-progress detector.

        #2770 packet-006: this transport additionally opts into the bounded
        first-output phase because ``gh ... --json`` responses are atomic and
        end-buffered -- a healthy cold call can be silent for longer than the
        post-output budget while the provider response is still pending.  Before
        the first real child byte only ``first_output_s`` applies (heartbeats stay
        liveness-only); after it, the unchanged strict stall predicate governs
        again.  Both phases are kill-during-execution failures; neither is
        retried to green.

        Synthetic heartbeats appear in the transcript for audit, but they can
        never extend a silent child's life, so a stall cannot be masked.
        """
        # #2776 CP-A final: the CURRENT CONSOLE is the primary live progress
        # channel for every production Store child (START/LIVENESS/PROGRESS/
        # DONE|FAIL emitted by the primitive itself).  A buffered transcript may
        # exist only as bounded secondary evidence, never as the sole channel --
        # the primitive's bounded ``output_tail``/stdout capture serves JSON
        # parsing and diagnostics.
        result = obs.run_observable(
            list(cmd),
            step_id=f"github-store:{context}",
            timeout=self.policy.timeout_s,
            heartbeat_interval=self.policy.heartbeat_s,
            stream=sys.stdout,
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
                 write_capability: WriteCapability | None = None,
                 progress: ProgressHook | None = None,
                 default_branch: str | None = None,
                 carrier_lease_reader: (
                     Callable[[], ActiveCarrierLease | None] | None) = None) -> None:
        value = str(repo or "").strip()
        if value.count("/") != 1 or any(not part for part in value.split("/")):
            raise GitHubStoreError(f"repository identity must be 'owner/name': {repo!r}")
        self.repo = value
        self.policy = policy or TransportPolicy()
        self.project_number = project_number
        # Default-deny: a Store is read-only unless a deliberate production
        # writable capability is supplied by the production call site.
        self.write_capability = write_capability
        # Default branch is injected/profile-resolved; the Store never assumes
        # Huayan's ``main`` (Generic ADS/RyRemote consumers must not inherit it).
        self.default_branch = str(default_branch or "").strip()
        self._progress = progress
        #: F12: optional reader exposing the carrier's active source-write lease.
        #: When it reports a live lease that is not this writer's own, every
        #: mutation-capable method refuses before making any transport call.
        self.carrier_lease_reader = carrier_lease_reader
        self._gh = GhTransport(policy=self.policy, progress=progress,
                               transport=transport)
        self.requests = 0

    @property
    def allow_write(self) -> bool:
        """True only when an explicit production writable capability is present."""
        return self.write_capability is not None

    def _emit(self, stage: str, detail: str) -> None:
        self._gh.emit(stage, detail)

    def json(self, cmd: Sequence[str], context: str) -> Any:
        """One transport call with the single bounded retry policy.

        The public Store entry point enforces the same default-deny boundary as
        the transport seam: an argv classified as a write is refused **before**
        any transport call unless this Store carries an explicit
        :class:`WriteCapability`, so a denied write makes zero transport calls
        and never counts as a request.
        """
        if _is_write_argv(_command_args(cmd)) and not self.allow_write:
            raise GitHubStoreError(
                f"{context}: mutating argv refused by the read-only Store; use "
                "an explicit writable Store method or construct the Store with "
                "a WriteCapability")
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
        """Canonical-branch-exact OPEN PR facts (fail-closed).

        The ``base`` filter consumes the injected default branch; the Store must
        not encode a Huayan-specific branch assumption.
        """
        if not self.default_branch:
            raise GitHubStoreError(
                "fetch_open_prs_for_branch needs an injected default branch")
        page_size = int(per_page or self.policy.per_page)
        out: list[dict] = []
        for batch in self._paginate(
                f"repos/{self.repo}/pulls?state=open&base={self.default_branch}",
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
        """Head SHA of ``branch``, safe for slash-containing ref names.

        A canonical branch such as ``governance/2687-...`` cannot be interpolated
        into ``/branches/{branch}`` (the slash is a path separator).  The
        matching-refs form takes the ref as a single path segment and is correct
        for any ref shape.
        """
        name = str(branch or "").strip()
        if not name:
            raise GitHubStoreError("read_branch_head requires a branch name")
        safe = name.replace(" ", "%20")
        data = self._api(f"repos/{self.repo}/git/matching-refs/heads/{safe}",
                         f"branch {name}")
        if not isinstance(data, list):
            raise GitHubStoreError(f"branch {name} refs payload unreadable")
        expected = f"refs/heads/{name}"
        for item in data:
            if not isinstance(item, dict):
                continue
            if str(item.get("ref") or "") != expected:
                continue
            sha = str(((item.get("object") or {}).get("sha") or "")).lower()
            if not sha:
                break
            return sha
        raise GitHubStoreError(f"branch {name} has no readable head")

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

        Two independent caps apply: ``max_pages`` bounds the walk and
        ``max_items`` bounds the total number of rows collected.  A page that
        repeats a previously seen fingerprint (cursor not moving), or any cap
        breach, fails closed: a partial snapshot is never returned as if it were
        complete.
        """
        seen: set[str] = set()
        total = 0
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
            rows = [item for item in batch if isinstance(item, dict)]
            total += len(rows)
            if total > self.policy.max_items:
                raise GitHubStoreError(
                    f"{context}: pagination exceeded item cap "
                    f"{self.policy.max_items} (partial snapshot refused)")
            if page > 1:
                self._emit("pagination", f"{context} p{page}")
            yield rows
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
        self._assert_source_write_exclusion(action)

    def _assert_source_write_exclusion(self, action: str) -> None:
        """F12: refuse a second mutation-capable writer on an active carrier.

        The carrier is *active* while its reader reports a live source-write
        lease.  Only that exact lease may mutate this carrier's source/refs; any
        other would-be writer is refused **before** the first transport call, so
        an excluded attempt performs zero source/ref mutation.
        """
        reader = self.carrier_lease_reader
        if reader is None:
            return
        active = reader()
        if active is None:
            return
        held = str(getattr(active, "lease_id", "") or "").strip()
        mine = str(getattr(self.write_capability, "lease_id", "") or "").strip()
        if held and mine and held == mine:
            return
        carrier = str(getattr(active, "carrier", "") or "").strip() or "unknown"
        writer = str(getattr(active, "writer_id", "") or "").strip() or "unknown"
        workspace = str(getattr(active, "workspace_id", "") or "").strip() or "unknown"
        raise GitHubStoreError(
            f"{CARRIER_SOURCE_WRITE_EXCLUDED}: {action} refused: carrier "
            f"{carrier} is held by an active source-write lease {held[:12]}… "
            f"(writer={writer}, workspace={workspace}); a second mutation-capable "
            "writer must not mutate the same carrier's source or refs",
            excluded=True)

    def _mutate(self, cmd: Sequence[str], context: str) -> Any:
        """One **unretried** mutating transport call (F11).

        Reads may retry, mutations must not: a mutation whose client-side
        response was lost may already have been applied, so a retry can duplicate
        a canonical record or re-apply a PATCH against a basis that is no longer
        current.  The single attempt keeps the same default-deny boundary and
        request accounting as :meth:`json`, and an ambiguous failure is surfaced
        as :data:`MUTATION_OUTCOME_UNKNOWN` instead of being retried to green.
        """
        if _is_write_argv(_command_args(cmd)) and not self.allow_write:
            raise GitHubStoreError(
                f"{context}: mutating argv refused by the read-only Store; use "
                "an explicit writable Store method or construct the Store with "
                "a WriteCapability")
        self.requests += 1
        try:
            return self._gh.json(list(cmd), context, attempts=1)
        except GitHubStoreError as exc:
            if exc.outcome_unknown:
                raise
            raise GitHubStoreError(
                f"{MUTATION_OUTCOME_UNKNOWN}: {context}: {exc}",
                outcome_unknown=True) from exc
        except Exception as exc:  # noqa: BLE001 - any client failure on a mutation
            # is ambiguous: the request may already have been applied.
            raise GitHubStoreError(
                f"{MUTATION_OUTCOME_UNKNOWN}: {context}: {exc!r}",
                outcome_unknown=True) from exc

    def create_comment(self, issue: int, body: str,
                       verifier: Callable[[dict[str, Any]], bool] | None = None,
                       ) -> ReadBack:
        """Append-only publication + exact post-write readback.

        The readback re-reads the live comment facts and asserts the intended
        record is present; a missing/mismatching readback fails closed.  A lost
        response is never retried (that would risk a second identical comment):
        it surfaces as ``MUTATION_OUTCOME_UNKNOWN`` for an explicit fresh-read.
        """
        self._require_write("create_comment")
        payload = self._mutate(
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

    def read_comment(self, comment_id: int) -> dict[str, Any]:
        """Read ONE comment by its exact id.

        Acceptance requires exact-id readback where the endpoint exists, not a
        full-history rescan of every Issue comment.
        """
        data = self._api(f"repos/{self.repo}/issues/comments/{int(comment_id)}",
                         f"read comment {comment_id}")
        if not isinstance(data, dict) or not data.get("id"):
            raise GitHubStoreError(f"comment {comment_id} unreadable")
        return data

    def _reread_comment(self, issue: int, comment_id: int) -> dict[str, Any]:
        """Exact-id readback, falling back to a bounded scan only if needed."""
        try:
            return self.read_comment(comment_id)
        except GitHubStoreError:
            pass
        for comment in self.fetch_comments(issue):
            if int(comment.get("id") or 0) == int(comment_id):
                return comment
        raise GitHubStoreError(
            f"post-write readback missing comment {comment_id} on #{issue}")

    def patch_issue_body(self, issue: int, body: str, *,
                         expected_basis: str) -> ReadBack:
        """Issue-body CAS: read basis -> fingerprint proof -> write -> readback.

        F11: a lost response on the PATCH is **not** retried against the stale
        basis.  The canonical body is fresh-read instead; if it already equals the
        intended body the write demonstrably landed, otherwise the outcome stays
        ambiguous (``MUTATION_OUTCOME_UNKNOWN``) and the caller must re-derive a
        new basis before trying again.
        """
        self._require_write("patch_issue_body")
        live = self.read_issue_body(issue)
        if _fingerprint(live) != _fingerprint(expected_basis):
            raise GitHubStoreError(
                f"issue #{issue} body changed since the read basis; "
                "refusing a non-CAS write")
        try:
            self._mutate(
                ["gh", "api", "--method", "PATCH",
                 f"repos/{self.repo}/issues/{int(issue)}",
                 "-F", f"body={body}"],
                f"patch issue #{issue}")
        except GitHubStoreError as exc:
            if not exc.outcome_unknown:
                raise
            recovered = self.read_issue_body(issue)
            if _fingerprint(recovered) == _fingerprint(body):
                return ReadBack(payload={"body": recovered},
                                fingerprint=_fingerprint(recovered))
            raise
        readback = self.read_issue_body(issue)
        if _fingerprint(readback) != _fingerprint(body):
            raise GitHubStoreError(
                f"issue #{issue} readback does not match the intended body")
        return ReadBack(payload={"body": readback},
                        fingerprint=_fingerprint(readback))


def transport_json(cmd: Sequence[str], context: str, *,
                   policy: TransportPolicy | None = None,
                   transport: Callable[..., Any] | None = None,
                   write_capability: WriteCapability | None = None) -> Any:
    """Read-only-by-default transport policy, usable without Store state.

    Native-v2 consumers that still build explicit ``gh`` argv delegate here so
    that no second retry/timeout/classification policy exists in the tree.

    This seam must not stay an unguarded write escape hatch around the Store's
    default-deny boundary: an argv classified as a write is refused unless an
    explicit :class:`WriteCapability` is supplied.  Write callers should instead
    consume the explicit writable Store methods.
    """
    args = _command_args(cmd)
    if _is_write_argv(args) and write_capability is None:
        raise GitHubStoreError(
            f"{context}: mutating argv refused by the read-only transport seam; "
            "use an explicit writable Store method or pass a WriteCapability")
    return GhTransport(policy=policy, transport=transport).json(list(cmd),
                                                                context)


#: Flags whose NEXT argv token is a value rather than the endpoint.
_VALUE_TAKING_FLAGS = frozenset({
    "--method", "-x", "--jq", "-q", "--header", "-H", "--input",
    "--cache", "--hostname", "--field", "-f", "--raw-field", "--template",
    "-t", "--preview",
})


def _endpoint_index(argv: Sequence[str]) -> int | None:
    """Index of the API endpoint path in a ``gh api`` argv, if present.

    The endpoint is the first *positional* argument after ``gh api``.  Flag
    values must be skipped: ``--method GET repos/x/y`` would otherwise treat
    ``GET`` as the endpoint.  Callers historically relied on the endpoint being
    ``argv[2]`` and on being last for the query form, so both are supported.
    """
    parts = [str(a) for a in argv]
    start = 2 if parts[:2] == ["gh", "api"] else (
        1 if parts[:1] == ["api"] else 0)
    index = start
    while index < len(parts):
        token = parts[index]
        if token in _VALUE_TAKING_FLAGS:
            index += 2          # skip the flag and its value
            continue
        if token.startswith("-"):
            index += 1          # boolean flag
            continue
        if "=" in token and not token.startswith("repos/"):
            index += 1          # key=value field argument
            continue
        return index
    return None


def _command_args(cmd: Sequence[str]) -> list[str]:
    """The ``gh api`` argument vector from a ``["gh", "api", ...]`` argv."""
    parts = [str(c) for c in cmd]
    if parts[:2] == ["gh", "api"]:
        return parts[2:]
    if parts[:1] == ["api"]:
        return parts[1:]
    return parts


#: How a caller's argv shape carries the page number:
#: ``FLAG_QUERY`` appends ``page=N`` to the endpoint query, ``FLAG_FIELD``
#: appends ``-f page=N`` as a field argument.
FLAG_QUERY = "query"
FLAG_FIELD = "field"


def paginate(gh_json: Callable[[list[str], str], Any],
             argv: Sequence[str], context: str, *,
             per_page: int = 100,
             policy: TransportPolicy | None = None,
             page_flag: str = FLAG_FIELD) -> list[list[dict]]:
    """Page an endpoint through the ONE bounded pagination policy.

    Consumers that need ``gh_json``-style pagination must not hand-roll their own
    loop: this shared walk provides the monotonic-cursor proof and the hard
    page/item caps in a single place, and fails closed on a repeated page (cursor
    not advancing) or a cap breach instead of returning a partial snapshot.
    """
    pol = policy or TransportPolicy()
    base = [str(a) for a in argv]
    endpoint_index = _endpoint_index(base)
    if endpoint_index is None:
        raise GitHubStoreError(f"{context}: no endpoint in argv {base!r}")
    seen: set[str] = set()
    out: list[list[dict]] = []
    total = 0
    page = 1
    while True:
        if page > pol.max_pages:
            raise GitHubStoreError(
                f"{context}: pagination exceeded cap {pol.max_pages} pages")
        page_argv = list(base)
        if page_flag == FLAG_QUERY:
            endpoint = page_argv[endpoint_index]
            sep = "&" if "?" in endpoint else "?"
            page_argv[endpoint_index] = (
                f"{endpoint}{sep}per_page={per_page}&page={page}")
        else:
            # Legacy field form: page arguments are appended after the existing
            # argv so the endpoint keeps its position and "-f" fields follow it.
            page_argv += ["-f", f"page={page}", "-f", f"per_page={per_page}"]
        batch = gh_json(page_argv, f"{context} p{page}")
        if not isinstance(batch, list):
            raise GitHubStoreError(f"{context}: page {page} is not a list")
        if not batch:
            return out
        signature = hashlib.sha256(
            json.dumps(batch, sort_keys=True, default=str).encode("utf-8")
        ).hexdigest()
        if signature in seen:
            raise GitHubStoreError(
                f"{context}: page {page} repeated a previous cursor "
                "(pagination not advancing)")
        seen.add(signature)
        rows = [item for item in batch if isinstance(item, dict)]
        total += len(rows)
        if total > pol.max_items:
            raise GitHubStoreError(
                f"{context}: pagination exceeded item cap {pol.max_items} "
                "(partial snapshot refused)")
        out.append(rows)
        if len(batch) < per_page:
            return out
        page += 1


def make_gh_cmd(policy: TransportPolicy | None = None,
                transport: Callable[..., Any] | None = None,
                *, write_capability: WriteCapability | None = None
                ) -> Callable[[Sequence[str]], tuple[int, str, str]]:
    """Legacy ``(rc, stdout, stderr)`` adapter over the ONE Store policy.

    Consumers such as ``ready_admission`` used to build their own
    ``subprocess.run(timeout=...)`` closures, creating a second and divergent
    timeout/retry/error-classification policy.  This adapter keeps the legacy
    tuple shape while running through the canonical observable transport, so
    those call sites stop owning transport policy at all.
    """
    gh = GhTransport(policy=policy, transport=transport)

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
    "CARRIER_SOURCE_WRITE_EXCLUDED",
    "DEFAULT_MAX_ITEMS",
    "DEFAULT_MAX_PAGES",
    "DEFAULT_PER_PAGE",
    "FLAG_FIELD",
    "FLAG_QUERY",
    "MUTATION_OUTCOME_UNKNOWN",
    "ActiveCarrierLease",
    "GitHubStore",
    "GitHubStoreError",
    "ReadBack",
    "TransportPolicy",
    "WriteCapability",
    "make_gh_cmd",
    "paginate",
    "transport_json",
]

"""#2687 R2: the ONE GitHub Store boundary (deterministic fake transport only).

Zero live GitHub network: every case injects a fake transport and asserts the
canonical Store mechanics (page-bounded reads, fail-closed pagination, CAS,
read-only test capability, injected repository identity).
"""

from __future__ import annotations

import unittest

import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from agent_governance.github_store import (  # noqa: E402
    GitHubStore,
    GitHubStoreError,
    TransportPolicy,
    max_stall_seconds,
)


class _FakeTransport:
    """Deterministic transport: counts requests, serves scripted pages."""

    def __init__(self, handler):
        self.handler = handler
        self.calls: list[tuple[tuple[str, ...], str]] = []

    def __call__(self, cmd, context):
        self.calls.append((tuple(cmd), context))
        return self.handler(cmd, context)


def _page_of(issue_endpoint, page, per_page=100):
    if page <= 1:
        return [{"number": 1000 + i, "body": "b", "title": "t"}
                for i in range(per_page)]
    return []


class TestStoreReads(unittest.TestCase):
    def test_open_issue_enumeration_is_page_bounded(self):
        """Request count is bounded by PAGES, never by Issue count N."""
        issues = [{"number": 1000 + i, "body": "b", "title": "t"} for i in range(250)]
        issues.append({"number": 9, "body": "", "title": "pr",
                       "pull_request": {"url": "u"}})

        def handler(cmd, context):
            endpoint = cmd[2]
            page = 1
            for part in endpoint.split("&"):
                if part.startswith("page="):
                    page = int(part.split("=", 1)[1])
            chunk = issues[(page - 1) * 100: page * 100]
            return chunk

        transport = _FakeTransport(handler)
        store = GitHubStore("demo/other-project", transport=transport,
                            allow_write=False)
        got = store.list_open_issues()
        self.assertEqual(len(got), 250)
        self.assertTrue(all("pull_request" not in item for item in got))
        # 3 pages of data (+ terminating short page) -- not 251 per-issue GETs
        self.assertLessEqual(store.requests, 4)
        self.assertLessEqual(len(transport.calls), 4)

    def test_pagination_cap_fails_closed(self):
        def handler(cmd, context):
            return [{"number": i} for i in range(100)]

        store = GitHubStore(
            "demo/other", transport=_FakeTransport(handler), allow_write=False,
            policy=TransportPolicy(max_pages=3))
        with self.assertRaises(GitHubStoreError):
            store.list_open_issues()

    def test_non_advancing_cursor_fails_closed(self):
        def handler(cmd, context):
            return [{"number": 1} for _ in range(100)]

        store = GitHubStore("demo/other", transport=_FakeTransport(handler),
                            allow_write=False)
        with self.assertRaises(GitHubStoreError) as ctx:
            store.list_open_issues()
        self.assertIn("not advancing", str(ctx.exception))

    def test_repository_identity_is_injected_not_hardcoded(self):
        """Two repository identities; no hidden Huayan fallback."""
        for repo in ("demo/other-project", "acme/another-project"):
            seen = []

            def handler(cmd, context, seen=seen):
                seen.append(cmd[2])
                return []

            store = GitHubStore(repo, transport=_FakeTransport(handler),
                                allow_write=False)
            store.list_open_issues()
            self.assertTrue(all(repo in endpoint for endpoint in seen),
                            seen)
            self.assertNotIn("skawu/huayan", " ".join(seen))

    def test_repository_identity_is_required(self):
        with self.assertRaises(GitHubStoreError):
            GitHubStore("", transport=_FakeTransport(lambda c, x: []))


class TestStoreWrites(unittest.TestCase):
    def test_read_only_capability_refuses_real_writes(self):
        store = GitHubStore("demo/other",
                            transport=_FakeTransport(lambda c, x: {"id": 1}),
                            allow_write=False)
        with self.assertRaises(GitHubStoreError) as ctx:
            store.create_comment(1, "body")
        self.assertIn("read-only", str(ctx.exception))
        with self.assertRaises(GitHubStoreError):
            store.patch_issue_body(1, "body", expected_basis="x")

    def test_comment_append_reads_back_exactly(self):
        state = {"comments": []}

        def handler(cmd, context):
            if "-f" in cmd and any(str(part).startswith("body=") for part in cmd):
                comment = {"id": 77, "body": "record"}
                state["comments"].append(comment)
                return comment
            return list(state["comments"])

        store = GitHubStore("demo/other", transport=_FakeTransport(handler))
        readback = store.create_comment(
            5, "record", verifier=lambda c: c.get("body") == "record")
        self.assertEqual(readback.payload["id"], 77)

    def test_append_readback_mismatch_fails_closed(self):
        def handler(cmd, context):
            if "-f" in cmd:
                return {"id": 77}
            return [{"id": 78, "body": "other"}]

        store = GitHubStore("demo/other", transport=_FakeTransport(handler))
        with self.assertRaises(GitHubStoreError):
            store.create_comment(5, "record")

    def test_issue_body_cas_requires_the_read_basis(self):
        live = {"body": "live", "number": 3}
        writes = []

        def handler(cmd, context):
            if cmd[2].startswith("--method") and "PATCH" in cmd:
                writes.append(cmd)
                live["body"] = "new"
                return {}
            if cmd[2] == "--method" or cmd[2].endswith("/issues/3"):
                return dict(live)
            return dict(live)

        store = GitHubStore("demo/other", transport=_FakeTransport(handler))
        with self.assertRaises(GitHubStoreError):
            store.patch_issue_body(3, "new", expected_basis="stale")
        self.assertEqual(writes, [], "no write may happen off-basis")


class _FakeRunner:
    """Fabricated observable-process outcome (no real child process)."""

    def __init__(self, returncode=0, stdout="{}", stderr="",
                 timed_out=False, transcript=""):
        self.returncode = returncode
        self.stdout = stdout
        self.stderr = stderr
        self.timed_out = timed_out
        self.transcript = transcript

    def __call__(self, argv, **kwargs):
        stream = kwargs.get("stream")
        if stream is not None and self.transcript:
            stream.write(self.transcript)
        return type("R", (), {
            "rc": self.returncode, "stdout": self.stdout,
            "stderr": self.stderr, "timed_out": self.timed_out,
            "elapsed": 0.0, "heartbeat_count": 0,
            "classification": "PASS" if self.returncode == 0 else "FAIL",
            "output_tail": "",
        })()


class TestSingleTransportPolicy(unittest.TestCase):
    """The retry/timeout/stall classification lives in ONE place."""

    def _patch(self, outcomes):
        from unittest import mock

        from agent_governance import github_store as gs

        calls = []

        def runner(argv, **kwargs):
            calls.append(list(argv))
            outcome = outcomes[min(len(calls) - 1, len(outcomes) - 1)]
            return outcome(argv, **kwargs)

        return gs, mock.patch.object(gs.obs, "run_observable",
                                     side_effect=runner), calls

    def test_transient_then_success_uses_one_retry(self):
        outcomes = [
            lambda argv, **kw: _FakeRunner(1, "", "conn refused")(argv, **kw),
            lambda argv, **kw: _FakeRunner(0, '{"ok": 1}')(argv, **kw),
        ]
        gs, patcher, calls = self._patch(outcomes)
        with patcher:
            out = gs.transport_json(["gh", "api", "x"], "ctx")
        self.assertEqual(out, {"ok": 1})
        self.assertEqual(len(calls), 2)

    def test_exhaustion_is_fail_closed(self):
        outcomes = [lambda argv, **kw: _FakeRunner(1, "", "boom")(argv, **kw)]
        gs, patcher, calls = self._patch(outcomes)
        with patcher:
            with self.assertRaises(gs.GitHubStoreError):
                gs.transport_json(["gh", "api", "x"], "ctx")
        self.assertEqual(len(calls), gs.TransportPolicy().attempts)

    def test_invalid_json_is_never_retried(self):
        outcomes = [lambda argv, **kw: _FakeRunner(0, "not-json")(argv, **kw)]
        gs, patcher, calls = self._patch(outcomes)
        with patcher:
            with self.assertRaises(gs.GitHubStoreError):
                gs.transport_json(["gh", "api", "x"], "ctx")
        self.assertEqual(len(calls), 1,
                         "semantic/authority failure must not be retried")

    def test_stalled_child_fails_closed_without_retry(self):
        transcript = ("HEARTBEAT/LIVENESS step=s elapsed=9.0s alive=True "
                      "last_child_output_age=9.0s\n")
        outcomes = [lambda argv, **kw: _FakeRunner(
            0, '{"ok": 1}', transcript=transcript)(argv, **kw)]
        gs, patcher, calls = self._patch(outcomes)
        with patcher:
            with self.assertRaises(gs.GitHubStoreError) as ctx:
                gs.transport_json(["gh", "api", "x"], "ctx")
        self.assertIn("stalled", str(ctx.exception))
        self.assertEqual(len(calls), 1, "a silent stall is not masked by retry")


class TestTransportPolicy(unittest.TestCase):
    def test_stall_detection_reads_the_progress_contract(self):
        transcript = (
            "HEARTBEAT/LIVENESS step=s elapsed=1.0s alive=True "
            "last_child_output_age=1.0s\n"
            "HEARTBEAT/LIVENESS step=s elapsed=9.0s alive=True "
            "last_child_output_age=9.0s\n")
        self.assertEqual(max_stall_seconds(transcript), 9.0)
        self.assertEqual(max_stall_seconds(""), 0.0)

    def test_policy_backoff_is_bounded(self):
        policy = TransportPolicy()
        self.assertEqual(policy.backoff(1), 0.5)
        self.assertEqual(policy.backoff(2), 1.0)
        self.assertEqual(policy.backoff(9), 0.0)


if __name__ == "__main__":
    unittest.main()

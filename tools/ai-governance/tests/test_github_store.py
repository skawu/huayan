"""#2687 R2: the ONE GitHub Store boundary (deterministic fake transport only).

Zero live GitHub network: every case injects a fake transport and asserts the
canonical Store mechanics (page-bounded reads, page+item caps, fail-closed
pagination, CAS, default-deny write capability, injected repository/default-
branch identity, slash-safe refs, exact-id readback).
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
    WriteCapability,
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
        store = GitHubStore("demo/other-project", transport=transport)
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
            "demo/other", transport=_FakeTransport(handler),
            policy=TransportPolicy(max_pages=3))
        with self.assertRaises(GitHubStoreError):
            store.list_open_issues()

    def test_non_advancing_cursor_fails_closed(self):
        def handler(cmd, context):
            return [{"number": 1} for _ in range(100)]

        store = GitHubStore("demo/other", transport=_FakeTransport(handler))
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

            store = GitHubStore(repo, transport=_FakeTransport(handler))
            store.list_open_issues()
            self.assertTrue(all(repo in endpoint for endpoint in seen),
                            seen)
            self.assertNotIn("skawu/huayan", " ".join(seen))

    def test_repository_identity_is_required(self):
        with self.assertRaises(GitHubStoreError):
            GitHubStore("", transport=_FakeTransport(lambda c, x: []))

    def test_item_cap_fails_closed_independently_of_page_cap(self):
        """A page cap alone is insufficient; exceeding total items must fail.

        Each page is distinct (so the cursor keeps advancing) but the walk keeps
        yielding full pages, so the item cap is the only thing that can stop it
        before the page cap would.
        """
        counter = {"n": 0}

        def handler(cmd, context):
            counter["n"] += 1
            base = counter["n"] * 2
            return [{"number": base + i} for i in range(2)]

        store = GitHubStore(
            "demo/other", transport=_FakeTransport(handler),
            policy=TransportPolicy(per_page=2, max_items=4, max_pages=100))
        with self.assertRaises(GitHubStoreError) as ctx:
            store.list_open_issues(per_page=2)
        self.assertIn("item cap", str(ctx.exception))

    def test_item_cap_allows_a_complete_snapshot(self):
        """A snapshot within the item cap still returns complete."""
        counter = {"n": 0}

        def handler(cmd, context):
            counter["n"] += 1
            # page 1 -> 2 items (full page), page 2 -> 1 item (short => stop)
            if counter["n"] == 1:
                return [{"number": 1}, {"number": 2}]
            return [{"number": 3}]

        store = GitHubStore(
            "demo/other", transport=_FakeTransport(handler),
            policy=TransportPolicy(per_page=2, max_items=100, max_pages=100))
        got = store.list_open_issues(per_page=2)
        self.assertEqual([1, 2, 3], [item["number"] for item in got])

    def test_default_branch_must_be_injected(self):
        """The Store must never embed a Huayan ``main`` assumption."""
        store = GitHubStore("demo/other",
                            transport=_FakeTransport(lambda c, x: []))
        with self.assertRaises(GitHubStoreError) as ctx:
            store.fetch_open_prs_for_branch("governance/x")
        self.assertIn("default branch", str(ctx.exception))

    def test_default_branch_is_consumed_from_injection(self):
        seen = []

        def handler(cmd, context):
            seen.append(cmd[2])
            return []

        store = GitHubStore("demo/other", transport=_FakeTransport(handler),
                            default_branch="trunk")
        store.fetch_open_prs_for_branch("governance/x")
        self.assertTrue(all("base=trunk" in endpoint for endpoint in seen), seen)
        self.assertNotIn("base=main", " ".join(seen))

    def test_slash_containing_branch_head_is_read_safely(self):
        """``governance/2687-...`` must not break the ref endpoint."""
        branch = "governance/2687-V3REF-R2-GITHUB-STORE-CONSOLIDATION"
        committed = "a" * 40
        seen = []

        def handler(cmd, context):
            seen.append(cmd[2])
            return [{"ref": f"refs/heads/{branch}",
                     "object": {"sha": committed}}]

        store = GitHubStore("demo/other", transport=_FakeTransport(handler))
        self.assertEqual(committed, store.read_branch_head(branch))
        endpoint = seen[0]
        # The slash must not be interpolated as a path separator.
        self.assertNotIn(f"/branches/{branch}", endpoint)
        self.assertIn("matching-refs/heads/", endpoint)


class TestStoreWrites(unittest.TestCase):
    def test_default_store_is_read_only(self):
        """A default-constructed (test/fake) Store must never be writable."""
        store = GitHubStore("demo/other",
                            transport=_FakeTransport(lambda c, x: {"id": 1}))
        self.assertFalse(store.allow_write)
        with self.assertRaises(GitHubStoreError) as ctx:
            store.create_comment(1, "body")
        self.assertIn("read-only", str(ctx.exception))
        with self.assertRaises(GitHubStoreError):
            store.patch_issue_body(1, "body", expected_basis="x")

    def test_explicit_write_capability_is_required_to_write(self):
        store = GitHubStore(
            "demo/other", transport=_FakeTransport(lambda c, x: {"id": 1}),
            write_capability=WriteCapability("production owner write"))
        self.assertTrue(store.allow_write)

    def test_comment_append_reads_back_exactly_by_id(self):
        """Readback must use the exact comment endpoint, not a full rescan."""
        state = {"comments": []}
        endpoints = []

        def handler(cmd, context):
            endpoints.append(cmd[2])
            if "-f" in cmd and any(str(part).startswith("body=") for part in cmd):
                comment = {"id": 77, "body": "record"}
                state["comments"].append(comment)
                return comment
            if "/issues/comments/" in cmd[2]:
                cid = int(cmd[2].rsplit("/", 1)[-1])
                for comment in state["comments"]:
                    if comment["id"] == cid:
                        return comment
                raise AssertionError("exact readback missed the comment")
            return list(state["comments"])

        store = GitHubStore(
            "demo/other", transport=_FakeTransport(handler),
            write_capability=WriteCapability("production owner write"))
        readback = store.create_comment(
            5, "record", verifier=lambda c: c.get("body") == "record")
        self.assertEqual(readback.payload["id"], 77)
        self.assertTrue(any("/issues/comments/77" in e for e in endpoints),
                        f"expected an exact-id readback endpoint, saw {endpoints}")

    def test_append_readback_mismatch_fails_closed(self):
        """A readback that cannot prove the record must fail closed."""
        def handler(cmd, context):
            if "-f" in cmd:
                return {"id": 77}
            if "/issues/comments/" in cmd[2]:
                # The exact endpoint cannot prove the intended body.
                return {"id": 77, "body": "something-else"}
            return [{"id": 77, "body": "something-else"}]

        store = GitHubStore(
            "demo/other", transport=_FakeTransport(handler),
            write_capability=WriteCapability("production owner write"))
        with self.assertRaises(GitHubStoreError):
            store.create_comment(
                5, "record", verifier=lambda c: c.get("body") == "record")

    def test_issue_body_cas_requires_the_read_basis(self):
        live = {"body": "live", "number": 3}
        writes = []

        def handler(cmd, context):
            if "--method" in cmd and "PATCH" in cmd:
                writes.append(cmd)
                live["body"] = "new"
                return {}
            return dict(live)

        store = GitHubStore(
            "demo/other", transport=_FakeTransport(handler),
            write_capability=WriteCapability("production owner write"))
        with self.assertRaises(GitHubStoreError):
            store.patch_issue_body(3, "new", expected_basis="stale")
        self.assertEqual(writes, [], "no write may happen off-basis")


class StoreMutationAmbiguityTest(unittest.TestCase):
    """F11 ``store_mutation_ambiguous_retry``.

    Reads may retry; a mutation whose client response was lost may already have
    been applied, so it must never be blindly retried.
    """

    def _store(self, handler):
        return GitHubStore("demo/other", transport=_FakeTransport(handler),
                           write_capability=WriteCapability("production owner write"))

    def test_lost_response_post_is_not_retried_and_cannot_duplicate(self):
        calls = []

        def handler(cmd, context):
            calls.append(tuple(cmd))
            raise RuntimeError("client lost the response")

        with self.assertRaises(GitHubStoreError) as ctx:
            self._store(handler).create_comment(5, "record")
        self.assertTrue(ctx.exception.outcome_unknown)
        self.assertIn("MUTATION_OUTCOME_UNKNOWN", str(ctx.exception))
        self.assertEqual(1, len(calls),
                         "a lost-response POST must never be retried (duplication)")

    def test_lost_response_patch_fresh_reads_instead_of_retrying(self):
        state = {"body": "basis"}
        calls = []

        def handler(cmd, context):
            calls.append(tuple(cmd))
            if "--method" in cmd and "PATCH" in cmd:
                state["body"] = "intended"      # the PATCH did land
                raise RuntimeError("client lost the response")
            return {"body": state["body"], "number": 3}

        readback = self._store(handler).patch_issue_body(
            3, "intended", expected_basis="basis")
        self.assertEqual("intended", readback.payload["body"])
        self.assertEqual(1, len([c for c in calls if "PATCH" in c]),
                         "a lost-response PATCH must not be retried")

    def test_lost_response_patch_that_did_not_land_stays_ambiguous(self):
        calls = []

        def handler(cmd, context):
            calls.append(tuple(cmd))
            if "--method" in cmd and "PATCH" in cmd:
                raise RuntimeError("client lost the response")
            return {"body": "basis", "number": 3}

        with self.assertRaises(GitHubStoreError) as ctx:
            self._store(handler).patch_issue_body(
                3, "intended", expected_basis="basis")
        self.assertTrue(ctx.exception.outcome_unknown)
        self.assertEqual(1, len([c for c in calls if "PATCH" in c]))


class StoreCarrierSourceWriteExclusionTest(unittest.TestCase):
    """F12 ``owner_cloud_source_write_guard``: ONE mutation-capable writer.

    Negative fixture: an active Local invocation lease exists on the carrier and
    an outside (Owner/cloud or second Local) writer attempts a source write ⇒ the
    write is refused with zero transport calls, i.e. zero source/ref mutation.
    """

    def test_foreign_active_lease_refuses_the_write_with_zero_calls(self):
        transport = _FakeTransport(lambda c, x: {"id": 1})
        store = GitHubStore(
            "demo/other", transport=transport,
            write_capability=WriteCapability("owner write", lease_id="mine-lease"),
            carrier_lease_reader=lambda: _active(lease_id="other-lease"))
        with self.assertRaises(GitHubStoreError) as ctx:
            store.create_comment(5, "record")
        self.assertTrue(ctx.exception.excluded)
        self.assertIn("CARRIER_SOURCE_WRITE_EXCLUDED", str(ctx.exception))
        self.assertEqual([], transport.calls)
        self.assertEqual(0, store.requests)
        with self.assertRaises(GitHubStoreError):
            store.patch_issue_body(5, "x", expected_basis="x")
        self.assertEqual([], transport.calls)

    def test_matching_active_lease_and_no_active_lease_are_allowed(self):
        def handler(cmd, context):
            if "-f" in cmd and any(str(p).startswith("body=") for p in cmd):
                return {"id": 77, "body": "record"}
            if "/issues/comments/" in cmd[2]:
                return {"id": 77, "body": "record"}
            return [{"id": 77, "body": "record"}]

        for reader in (lambda: _active(lease_id="mine-lease"), lambda: None):
            store = GitHubStore(
                "demo/other", transport=_FakeTransport(handler),
                write_capability=WriteCapability("owner write",
                                                 lease_id="mine-lease"),
                carrier_lease_reader=reader)
            readback = store.create_comment(
                5, "record", verifier=lambda c: c.get("body") == "record")
            self.assertEqual(77, readback.payload["id"])


def _active(*, lease_id, writer_id="HR-DEV-01-R2-P1",
            workspace_id="ws-1", carrier="pr:2790"):
    from agent_governance.github_store import ActiveCarrierLease
    return ActiveCarrierLease(lease_id=lease_id, writer_id=writer_id,
                              workspace_id=workspace_id, carrier=carrier)


class _FakeRunner:
    """Fabricated observable-process outcome (no real child process)."""

    def __init__(self, returncode=0, stdout="{}", stderr="",
                 timed_out=False, transcript="", stalled=False,
                 stall_seconds=0.0, captured=None,
                 first_output_timed_out=False, first_output_seconds=0.0):
        self.returncode = returncode
        self.stdout = stdout
        self.stderr = stderr
        self.timed_out = timed_out
        self.transcript = transcript
        self.stalled = stalled
        self.stall_seconds = stall_seconds
        self.captured = captured
        self.first_output_timed_out = first_output_timed_out
        self.first_output_seconds = first_output_seconds

    def __call__(self, argv, **kwargs):
        stream = kwargs.get("stream")
        if stream is not None and self.transcript:
            stream.write(self.transcript)
        if self.captured is not None:
            self.captured.append(kwargs)
        return type("R", (), {
            "rc": self.returncode, "stdout": self.stdout,
            "stderr": self.stderr, "timed_out": self.timed_out,
            "elapsed": 0.0, "heartbeat_count": 0,
            "classification": ("STALLED" if self.stalled else
                               "FIRST_OUTPUT_TIMEOUT"
                               if self.first_output_timed_out else
                               "PASS" if self.returncode == 0 else "FAIL"),
            "output_tail": "",
            "stalled": self.stalled, "stall_seconds": self.stall_seconds,
            "first_output_timed_out": self.first_output_timed_out,
            "first_output_seconds": self.first_output_seconds,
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

    def test_runtime_stall_is_fail_closed_without_retry(self):
        """A runtime stall verdict must not be masked by the retry budget."""
        outcomes = [lambda argv, **kw: _FakeRunner(
            0, '{"ok": 1}', stalled=True, stall_seconds=3.0)(argv, **kw)]
        gs, patcher, calls = self._patch(outcomes)
        with patcher:
            with self.assertRaises(gs.GitHubStoreError) as ctx:
                gs.transport_json(["gh", "api", "x"], "ctx")
        self.assertIn("stalled", str(ctx.exception))
        self.assertEqual(len(calls), 1, "a silent stall is not masked by retry")

    def test_seam_refuses_write_argv_by_default(self):
        """The module-level seam must not be an unguarded write escape hatch."""
        gs, patcher, calls = self._patch([])
        with patcher:
            with self.assertRaises(gs.GitHubStoreError) as ctx:
                gs.transport_json(
                    ["gh", "api", "repos/a/b/issues/1", "-f", "body=x"], "ctx")
        self.assertIn("mutating", str(ctx.exception))
        self.assertEqual(calls, [], "a refused write must not reach the child")
        with patcher:
            with self.assertRaises(gs.GitHubStoreError):
                gs.transport_json(
                    ["gh", "api", "--method", "PATCH", "repos/a/b/issues/1"],
                    "ctx")
        self.assertEqual(calls, [], "PATCH must be refused too")

    def test_seam_allows_read_argv(self):
        outcomes = [lambda argv, **kw: _FakeRunner(0, '{"ok": 1}')(argv, **kw)]
        gs, patcher, calls = self._patch(outcomes)
        with patcher:
            self.assertEqual({"ok": 1},
                             gs.transport_json(["gh", "api", "repos/a/b/issues/1"],
                                               "ctx"))
        with patcher:
            self.assertEqual({"ok": 1},
                             gs.transport_json(
                                 ["gh", "api", "--method", "GET",
                                  "repos/a/b/issues/1"], "ctx"))
        self.assertEqual(len(calls), 2)

    def test_seam_allows_write_with_explicit_capability(self):
        outcomes = [lambda argv, **kw: _FakeRunner(0, '{"id": 9}')(argv, **kw)]
        gs, patcher, calls = self._patch(outcomes)
        with patcher:
            out = gs.transport_json(
                ["gh", "api", "repos/a/b/issues/1/comments", "-f", "body=x"],
                "ctx", write_capability=gs.WriteCapability("production write"))
        self.assertEqual(out, {"id": 9})
        self.assertEqual(len(calls), 1)


class TestTransportPolicy(unittest.TestCase):
    def test_store_json_refuses_mutating_argv_with_zero_transport_calls(self):
        """C: ``GitHubStore.json()`` enforces default-deny before transport.

        A read-only Store must refuse a mutating argv **without** making any
        transport call and without counting a request.
        """
        calls = []

        def transport(cmd, ctx):
            calls.append(list(cmd))
            return {}

        store = GitHubStore("demo/other", transport=transport)
        with self.assertRaises(GitHubStoreError):
            store.json(["gh", "api", "--method", "PATCH",
                        "repos/demo/other/issues/1", "-F", "body=x"], "ctx")
        self.assertEqual([], calls,
                         "a refused write must make zero transport calls")
        self.assertEqual(0, store.requests)

    def test_store_json_allows_mutating_argv_with_write_capability(self):
        """C: a deliberately writable Store keeps canonical writes functional."""
        calls = []

        def transport(cmd, ctx):
            calls.append(list(cmd))
            return {"ok": True}

        store = GitHubStore("demo/other", transport=transport,
                            write_capability=WriteCapability("production write"))
        self.assertEqual(
            {"ok": True},
            store.json(["gh", "api", "--method", "PATCH",
                        "repos/demo/other/issues/1", "-F", "body=x"], "ctx"))
        self.assertEqual(1, len(calls))

    def test_read_only_graphql_query_is_allowed_by_read_only_store(self):
        """F1: ``gh api graphql`` is POST-only, so a query must still be a read.

        A read-only Store refusing a GraphQL *query* is the F1 defect: every
        Owner Ready admission / Work-Control publication goes through
        ``collect_project_admission`` on a read-only Store, so the refusal closed
        the whole programme's Ready path.
        """
        calls = []

        def transport(cmd, ctx):
            calls.append(list(cmd))
            return {"data": {"viewer": {"login": "skawu"}}}

        store = GitHubStore("demo/other", transport=transport)
        payload = store.json(
            ["gh", "api", "graphql", "-f", "query={viewer{login}}"], "ctx")
        self.assertEqual({"data": {"viewer": {"login": "skawu"}}}, payload)
        self.assertEqual(1, len(calls), "a read query must reach transport")
        self.assertEqual(1, store.requests)

    def test_graphql_mutation_is_refused_with_zero_transport_calls(self):
        """The GraphQL carve-out must not weaken default-deny for mutations."""
        calls = []

        def transport(cmd, ctx):
            calls.append(list(cmd))
            return {}

        store = GitHubStore("demo/other", transport=transport)
        with self.assertRaises(GitHubStoreError):
            store.json(
                ["gh", "api", "graphql", "-f",
                 "query=mutation {addComment(input:{body:\"x\"}){clientMutationId}}"],
                "ctx")
        self.assertEqual([], calls)
        self.assertEqual(0, store.requests)

    def test_graphql_input_file_body_stays_a_write(self):
        """An uninspectable ``--input`` body must fail closed as a write."""
        calls = []

        def transport(cmd, ctx):
            calls.append(list(cmd))
            return {}

        store = GitHubStore("demo/other", transport=transport)
        with self.assertRaises(GitHubStoreError):
            store.json(["gh", "api", "graphql", "--input", "body.json"], "ctx")
        self.assertEqual([], calls)

    def test_rest_field_argv_stays_a_write(self):
        """The REST default-deny path is unchanged by the GraphQL carve-out."""
        calls = []

        def transport(cmd, ctx):
            calls.append(list(cmd))
            return {}

        store = GitHubStore("demo/other", transport=transport)
        with self.assertRaises(GitHubStoreError):
            store.json(["gh", "api", "repos/demo/other/issues/1", "-f",
                        "title=x"], "ctx")
        self.assertEqual([], calls)

    # --- F1 (#2840): the GraphQL carve-out is proven only by exactly one
    # directly inspectable **raw** ``query`` field; every other shape is a write.

    def _graphql_store(self, payload=None):
        calls = []

        def transport(cmd, ctx):
            calls.append(list(cmd))
            return payload if payload is not None else {}

        return GitHubStore("demo/other", transport=transport), calls

    def _assert_graphql_refused(self, argv):
        store, calls = self._graphql_store()
        with self.assertRaises(GitHubStoreError):
            store.json(argv, "ctx")
        self.assertEqual([], calls,
                         "a refused read must make zero transport calls")
        self.assertEqual(0, store.requests)

    def test_graphql_query_string_endpoint_stays_a_write(self):
        """``graphql?...`` carries a channel this classifier cannot inspect."""
        self._assert_graphql_refused(
            ["gh", "api", "graphql?query={viewer{login}}"])

    def test_graphql_typed_query_field_stays_a_write(self):
        """A typed ``-F query=...`` value cannot prove the operation class."""
        self._assert_graphql_refused(
            ["gh", "api", "graphql", "-F", "query=query{viewer{login}}"])

    def test_graphql_missing_query_channel_stays_a_write(self):
        """No raw ``query`` channel => the operation class is not provable."""
        self._assert_graphql_refused(
            ["gh", "api", "graphql", "-f", "variables={\"login\":\"skawu\"}"])

    def test_graphql_multiple_query_channels_stay_a_write(self):
        """Ambiguous/multiple query channels fail closed."""
        self._assert_graphql_refused(
            ["gh", "api", "graphql", "-f", "query={viewer{login}}",
             "-f", "query={viewer{name}}"])

    def test_graphql_typed_variables_without_raw_query_stays_a_write(self):
        """Coexisting channels never substitute for the raw query proof."""
        self._assert_graphql_refused(
            ["gh", "api", "graphql", "-F", "variables={\"a\":1}"])

    def test_read_only_graphql_query_with_variables_is_allowed(self):
        """Normal ``variables`` may coexist with the proving raw query."""
        store, calls = self._graphql_store({"data": {"viewer": {"login": "x"}}})
        payload = store.json(
            ["gh", "api", "graphql", "-f", "query=query{viewer{login}}",
             "-f", "variables={\"a\":1}"], "ctx")
        self.assertEqual({"data": {"viewer": {"login": "x"}}}, payload)
        self.assertEqual(1, len(calls))
        self.assertEqual(1, store.requests)

    def test_production_admission_graphql_argv_stays_a_read(self):
        """Production-shaped: the real Ready-admission argv.

        ``collect_project_admission`` sends one raw ``query`` field together
        with raw and typed non-query channels; only the raw ``query`` value may
        prove the operation class, and it must keep working.
        """
        store, calls = self._graphql_store({"data": {}})
        argv = [
            "gh", "api", "graphql",
            "-f", "query=query($owner:String!){repository(owner:$owner){id}}",
            "-f", "owner=demo",
            "-f", "repo=other",
            "-F", "issue=1",
            "-F", "parent=2",
        ]
        self.assertEqual({"data": {}}, store.json(argv, "ctx"))
        self.assertEqual(1, len(calls),
                         "the production admission query must reach transport")
        self.assertEqual(1, store.requests)

    # --- RC-1 (#2840 review): only the *real* endpoint token may activate the
    # GraphQL carve-out; an argv-wide token scan is not proof.

    def test_graphql_endpoint_must_be_the_real_endpoint_token(self):
        """A non-endpoint ``graphql`` token must not activate the carve-out."""
        for argv in (
            ["gh", "api", "repos/demo/issues/1", "--hostname", "graphql",
             "-f", "query={viewer{login}}"],
            ["gh", "api", "repos/demo/issues/1", "graphql",
             "-f", "query={viewer{login}}"],
        ):
            with self.subTest(argv=" ".join(argv)):
                self._assert_graphql_refused(argv)

    def test_graphql_like_endpoint_spellings_stay_a_write(self):
        """Case variants and path/query forms are never the inspectable endpoint."""
        for endpoint in ("GraphQL", "GRAPHQL",
                         "graphql?query={viewer{login}}", "graphql/query"):
            with self.subTest(endpoint=endpoint):
                self._assert_graphql_refused(["gh", "api", endpoint])

    # --- RC-2 (#2840 review): recognized field options must be structurally
    # complete, and malformed ones fail closed instead of being skipped.

    def test_malformed_recognized_field_options_stay_a_write(self):
        """A valid raw query must not survive a malformed trailing field flag."""
        for flag in ("-f", "--raw-field", "-F", "--field"):
            with self.subTest(flag=flag):
                self._assert_graphql_refused(
                    ["gh", "api", "graphql", "-f", "query={viewer{login}}",
                     flag])
        for attached in ("--raw-field=", "--field=", "--raw-field=query",
                         "--field=query", "-f=query=x", "-F=query=x"):
            with self.subTest(attached=attached):
                self._assert_graphql_refused(
                    ["gh", "api", "graphql", "-f", "query={viewer{login}}",
                     attached])

    def test_recognized_field_option_with_unparseable_argument_stays_a_write(self):
        """``name`` must be non-empty and ``=`` must be present."""
        for value in ("query", "=x", " =x"):
            with self.subTest(value=value):
                self._assert_graphql_refused(
                    ["gh", "api", "graphql", "-f", value])

    # --- remaining required security negatives

    def test_subscription_operation_stays_a_write(self):
        self._assert_graphql_refused(
            ["gh", "api", "graphql", "-f",
             "query=subscription{viewer{login}}"])

    def test_typed_query_file_and_stdin_values_stay_a_write(self):
        """Typed ``@file`` / ``@-`` query values are not inspectable here."""
        for value in ("query=@query.graphql", "query=@-"):
            with self.subTest(value=value):
                self._assert_graphql_refused(["gh", "api", "graphql", "-F", value])

    def test_raw_plus_typed_query_stays_a_write(self):
        """A typed query channel is never neutralised by a raw one."""
        self._assert_graphql_refused(
            ["gh", "api", "graphql", "-f", "query={viewer{login}}",
             "-F", "query={viewer{name}}"])

    def test_store_arms_the_runtime_no_progress_predicate(self):
        """The Store must arm the primitive's runtime stop predicate.

        A post-hoc transcript judgement is insufficient: the child could stay
        alive for the whole wall-time while synthetic heartbeats are emitted.
        """
        captured = []
        runner = _FakeRunner(0, "{}", captured=captured)
        from unittest import mock

        from agent_governance import github_store as gs

        store = GitHubStore("demo/other",
                            policy=TransportPolicy(stall_timeout_s=3.0))
        with mock.patch.object(gs.obs, "run_observable", runner):
            store.json(["gh", "api", "x"], "ctx")
        self.assertEqual(len(captured), 1)
        self.assertEqual(3.0, captured[0].get("no_progress_limit"))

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


class FirstResponseLivenessTest(unittest.TestCase):
    """#2770 packet-006: the ONE Store transport must distinguish a cold
    provider-response wait from a genuine post-output stall."""

    PY = sys.executable

    def _transport(self, **over):
        from agent_governance import github_store as gs

        settings = dict(attempts=1, timeout_s=60.0, heartbeat_s=0.2,
                        stall_timeout_s=3.0)
        settings.update(over)
        return gs, gs.GhTransport(policy=gs.TransportPolicy(**settings))

    def test_end_buffered_response_after_cold_wait_is_not_a_stall(self):
        # Default policy: a healthy atomic provider response that stays silent
        # past the post-output budget (~3.5s > 3.0s) must still succeed.
        gs, transport = self._transport()
        script = ("import json,time; time.sleep(3.5); "
                  "print(json.dumps({'ok': 1}))")
        self.assertEqual({"ok": 1},
                         transport.json([self.PY, "-c", script], "cold"))

    def test_first_output_budget_is_finite_and_more_generous_than_the_stall_budget(self):
        gs, _ = self._transport()
        policy = gs.TransportPolicy()
        self.assertIsInstance(policy.first_output_s, float)
        self.assertGreater(policy.first_output_s, policy.stall_timeout_s)

    def test_transport_arms_the_bounded_first_output_phase(self):
        captured = []
        runner = _FakeRunner(0, "{}", captured=captured)
        from unittest import mock

        from agent_governance import github_store as gs

        store = GitHubStore("demo/other",
                            policy=TransportPolicy(stall_timeout_s=3.0))
        with mock.patch.object(gs.obs, "run_observable", runner):
            store.json(["gh", "api", "x"], "ctx")
        self.assertEqual(1, len(captured))
        self.assertEqual(3.0, captured[0].get("no_progress_limit"))
        self.assertEqual(TransportPolicy().first_output_s,
                         captured[0].get("first_output_limit"))

    def test_no_first_output_fails_closed_with_a_distinct_diagnostic(self):
        gs, transport = self._transport(first_output_s=0.8)
        with self.assertRaises(gs.GitHubStoreError) as ctx:
            transport.json([self.PY, "-c", "import time; time.sleep(30)"],
                           "mute")
        message = str(ctx.exception)
        self.assertIn("first child output", message)
        self.assertNotIn("stalled", message)
        self.assertFalse(ctx.exception.retryable)

    def test_post_output_stall_still_fails_closed(self):
        gs, transport = self._transport(first_output_s=15.0, stall_timeout_s=0.8)
        script = ("import sys,time; sys.stdout.write('partial'); "
                  "sys.stdout.flush(); time.sleep(30)")
        with self.assertRaises(gs.GitHubStoreError) as ctx:
            transport.json([self.PY, "-c", script], "half")
        self.assertIn("stalled", str(ctx.exception))
        self.assertFalse(ctx.exception.retryable)


if __name__ == "__main__":
    unittest.main()

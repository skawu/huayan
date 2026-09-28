from __future__ import annotations

import json
import multiprocessing as mp
import os
import tempfile
import unittest
from pathlib import Path

from agent_governance import workspace_ownership as wo


def _race_worker(repo: str, writer: str, workspace: str, runtime: str,
                 lease: str, start, out) -> None:
    start.wait()
    try:
        record = wo.acquire_ownership(
            repo,
            writer_id=writer,
            workspace_id=workspace,
            runtime_instance_id=runtime,
            lease_id=lease,
        )
        out.put(("ok", record.runtime_instance_id))
    except wo.WorkspaceOwnershipError as exc:
        out.put((exc.code, exc.detail))


class WorkspaceOwnershipTest(unittest.TestCase):
    def setUp(self) -> None:
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.repo = Path(self.temp.name) / "repo"
        self.repo.mkdir()
        (self.repo / ".git").mkdir()
        self.writer = "exec-test"
        self.workspace = "ws-test"
        self.lease = "a" * 32

    def runtime(self, digit: str = "1") -> str:
        return digit * 32

    def acquire(self, runtime: str | None = None, lease: str | None = None):
        return wo.acquire_ownership(
            self.repo,
            writer_id=self.writer,
            workspace_id=self.workspace,
            runtime_instance_id=runtime or self.runtime(),
            lease_id=lease or self.lease,
        )

    def test_runtime_instance_id_is_fresh_hex(self):
        first = wo.new_runtime_instance_id()
        second = wo.new_runtime_instance_id()
        self.assertRegex(first, r"^[0-9a-f]{32}$")
        self.assertRegex(second, r"^[0-9a-f]{32}$")
        self.assertNotEqual(first, second)

    def test_acquire_require_release_exact_owner(self):
        runtime = self.runtime("2")
        record = self.acquire(runtime)
        self.assertEqual(wo.FENCE_SCHEMA, record.schema)
        self.assertEqual(runtime, record.runtime_instance_id)
        self.assertEqual(self.lease, record.lease_id)
        required = wo.require_ownership(
            self.repo,
            writer_id=self.writer,
            workspace_id=self.workspace,
            runtime_instance_id=runtime,
            lease_id=self.lease,
        )
        self.assertEqual(record, required)
        wo.release_ownership(
            self.repo,
            writer_id=self.writer,
            workspace_id=self.workspace,
            runtime_instance_id=runtime,
            lease_id=self.lease,
        )
        self.assertIsNone(wo.read_ownership(self.repo))

    def test_same_lease_different_runtime_is_denied_and_preserved(self):
        first = self.acquire(self.runtime("3"))
        with self.assertRaises(wo.WorkspaceOwnershipError) as ctx:
            self.acquire(self.runtime("4"))
        self.assertEqual(wo.WORKSPACE_OWNERSHIP_HELD, ctx.exception.code)
        self.assertEqual(first, wo.read_ownership(self.repo))

    def test_different_lease_different_runtime_is_denied(self):
        first = self.acquire(self.runtime("5"))
        with self.assertRaises(wo.WorkspaceOwnershipError) as ctx:
            self.acquire(self.runtime("6"), "b" * 32)
        self.assertEqual(wo.WORKSPACE_OWNERSHIP_HELD, ctx.exception.code)
        self.assertEqual(first, wo.read_ownership(self.repo))

    def test_wrong_runtime_require_and_release_fail_preserve(self):
        first = self.acquire(self.runtime("7"))
        with self.assertRaises(wo.WorkspaceOwnershipError) as ctx:
            wo.require_ownership(
                self.repo,
                writer_id=self.writer,
                workspace_id=self.workspace,
                runtime_instance_id=self.runtime("8"),
                lease_id=self.lease,
            )
        self.assertEqual(wo.WORKSPACE_OWNERSHIP_MISMATCH, ctx.exception.code)
        with self.assertRaises(wo.WorkspaceOwnershipError) as ctx:
            wo.release_ownership(
                self.repo,
                writer_id=self.writer,
                workspace_id=self.workspace,
                runtime_instance_id=self.runtime("8"),
                lease_id=self.lease,
            )
        self.assertEqual(wo.WORKSPACE_OWNERSHIP_MISMATCH, ctx.exception.code)
        self.assertEqual(first, wo.read_ownership(self.repo))

    def test_malformed_record_fails_closed_and_is_preserved(self):
        path = self.repo / ".git" / wo.FENCE_FILENAME
        raw = b"{not-json\n"
        path.write_bytes(raw)
        with self.assertRaises(wo.WorkspaceOwnershipError) as ctx:
            wo.read_ownership(self.repo)
        self.assertEqual(wo.WORKSPACE_OWNERSHIP_UNKNOWN, ctx.exception.code)
        with self.assertRaises(wo.WorkspaceOwnershipError) as ctx:
            self.acquire(self.runtime("9"))
        self.assertEqual(wo.WORKSPACE_OWNERSHIP_UNKNOWN, ctx.exception.code)
        self.assertEqual(raw, path.read_bytes())

    def test_repository_root_mismatch_fails_closed(self):
        path = self.repo / ".git" / wo.FENCE_FILENAME
        record = {
            "schema": wo.FENCE_SCHEMA,
            "repository_root": str(self.repo.parent / "other"),
            "writer_id": self.writer,
            "workspace_id": self.workspace,
            "runtime_instance_id": self.runtime("a"),
            "lease_id": self.lease,
            "pid": os.getpid(),
            "host": "test",
            "acquired_at": "2026-01-01T00:00:00+00:00",
        }
        path.write_text(json.dumps(record), encoding="utf-8")
        with self.assertRaises(wo.WorkspaceOwnershipError) as ctx:
            wo.read_ownership(self.repo)
        self.assertEqual(wo.WORKSPACE_OWNERSHIP_UNKNOWN, ctx.exception.code)
        self.assertTrue(path.exists())

    def test_crash_residue_blocks_next_host(self):
        first = self.acquire(self.runtime("b"))
        # Simulate abnormal host exit by intentionally not releasing.
        with self.assertRaises(wo.WorkspaceOwnershipError) as ctx:
            self.acquire(self.runtime("c"), "c" * 32)
        self.assertEqual(wo.WORKSPACE_OWNERSHIP_HELD, ctx.exception.code)
        self.assertEqual(first, wo.read_ownership(self.repo))

    def test_two_process_race_has_exactly_one_winner(self):
        ctx = mp.get_context("spawn")
        start = ctx.Event()
        out = ctx.Queue()
        args1 = (
            str(self.repo), self.writer, self.workspace, self.runtime("d"),
            self.lease, start, out,
        )
        args2 = (
            str(self.repo), self.writer, self.workspace, self.runtime("e"),
            self.lease, start, out,
        )
        p1 = ctx.Process(target=_race_worker, args=args1)
        p2 = ctx.Process(target=_race_worker, args=args2)
        p1.start()
        p2.start()
        start.set()
        p1.join(10)
        p2.join(10)
        self.assertEqual(0, p1.exitcode)
        self.assertEqual(0, p2.exitcode)
        results = [out.get(timeout=2), out.get(timeout=2)]
        winners = [item for item in results if item[0] == "ok"]
        losers = [item for item in results if item[0] != "ok"]
        self.assertEqual(1, len(winners), results)
        self.assertEqual(1, len(losers), results)
        self.assertEqual(wo.WORKSPACE_OWNERSHIP_HELD, losers[0][0])
        live = wo.read_ownership(self.repo)
        self.assertIsNotNone(live)
        self.assertEqual(winners[0][1], live.runtime_instance_id)


if __name__ == "__main__":
    unittest.main()

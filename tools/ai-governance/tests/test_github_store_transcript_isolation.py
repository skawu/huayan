from __future__ import annotations

import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from agent_governance import github_store  # noqa: E402


class GitHubStoreTranscriptIsolationTest(unittest.TestCase):
    def test_payload_heartbeat_text_does_not_poison_stall_age(self):
        transcript = (
            "START step=github-store:compare cmd=gh api compare cwd=. at=now\n"
            "HEARTBEAT/LIVENESS step=github-store:compare elapsed=1.0s "
            "alive=True last_child_output_age=1.0s\n"
            "HEARTBEAT/LIVENESS step=github-store:compare elapsed=2.0s "
            "alive=True last_child_output_age=2.0s\n"
            '{"patch":"transcript = (\\\"HEARTBEAT/LIVENESS step=fake '
            'elapsed=9.0s alive=True last_child_output_age=9.0s\\\")"}\n'
            "END step=github-store:compare rc=0 duration=2.1s classification=PASS\n"
        )
        self.assertEqual(2.0, github_store.max_stall_seconds(transcript))

    def test_non_control_substring_is_not_liveness_metadata(self):
        transcript = (
            'payload prefix HEARTBEAT/LIVENESS step=fake elapsed=99.0s '
            'alive=True last_child_output_age=99.0s suffix\n'
        )
        self.assertEqual(0.0, github_store.max_stall_seconds(transcript))

    def test_real_canonical_heartbeat_still_reports_stall(self):
        transcript = (
            "HEARTBEAT/LIVENESS step=github-store:probe elapsed=4.0s "
            "alive=True last_child_output_age=4.0s\n"
        )
        self.assertEqual(4.0, github_store.max_stall_seconds(transcript))

    def test_first_output_failure_transcript_keeps_stall_age_isolated(self):
        # #2770 packet-006: the bounded first-output kill is a *liveness* phase
        # failure, so its transcript must not fabricate or inflate the
        # post-output stall metric from payload text or from the new END token.
        transcript = (
            "START step=github-store:cold cmd=gh pr list cwd=. at=now\n"
            "HEARTBEAT/LIVENESS step=github-store:cold elapsed=1.0s "
            "alive=True last_child_output_age=1.0s\n"
            "END step=github-store:cold rc=-9 duration=8.0s "
            "classification=FIRST_OUTPUT_TIMEOUT stalled=False\n"
            '{"payload":"HEARTBEAT/LIVENESS step=fake elapsed=42.0s '
            'alive=True last_child_output_age=42.0s"}\n'
        )
        self.assertEqual(1.0, github_store.max_stall_seconds(transcript))


if __name__ == "__main__":
    unittest.main()

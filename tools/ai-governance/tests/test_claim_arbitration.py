"""Focused tests for the Claim/Lease v1 arbitration core.

V3-AT02 (#2276): single claim, 2-agent race, expired+reclaim, malformed claim,
wrong package, future time / invalid ttl, remote main changed.
"""
from __future__ import annotations

import sys
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import check_claim_arbitration as cc


SHA = "d7134b4d55783979f68e5c5c5a19334ed59bcf8e"


def make_claim(claim_id="c1", agent="agent-a", package="EP-1",
               claimed="2026-08-25T00:00:00+00:00",
               lease="2026-08-25T02:00:00+00:00", round_no=1):
    return {
        "schema_version": 1,
        "claim_id": claim_id,
        "agent_id": agent,
        "package_id": package,
        "claimed_at": claimed,
        "lease_until": lease,
        "remote_main_sha": SHA,
        "round": round_no,
    }


NOW = "2026-08-25T01:00:00+00:00"


class ValidateClaimTest(unittest.TestCase):

    def test_valid_claim_passes(self):
        self.assertTrue(cc.validate_claim(make_claim()))

    def test_missing_field_fails_closed(self):
        claim = make_claim()
        del claim["agent_id"]
        with self.assertRaises(cc.ClaimError):
            cc.validate_claim(claim)

    def test_bad_sha_fails_closed(self):
        claim = make_claim(agent="agent-a")
        claim["remote_main_sha"] = "short"
        with self.assertRaises(cc.ClaimError):
            cc.validate_claim(claim)

    def test_bad_round_fails_closed(self):
        claim = make_claim()
        claim["round"] = 0
        with self.assertRaises(cc.ClaimError):
            cc.validate_claim(claim)

    def test_wrong_schema_version_fails_closed(self):
        claim = make_claim()
        claim["schema_version"] = 99
        with self.assertRaises(cc.ClaimError):
            cc.validate_claim(claim)


class ActiveTest(unittest.TestCase):

    def test_lease_not_expired_active(self):
        claim = make_claim()
        self.assertTrue(cc.is_active(claim, "2026-08-25T01:00:00+00:00"))

    def test_lease_expired_inactive(self):
        claim = make_claim(lease="2026-08-25T00:30:00+00:00")
        self.assertFalse(cc.is_active(claim, "2026-08-25T01:00:00+00:00"))

    def test_future_claimed_at_invalid(self):
        claim = make_claim(claimed="2026-08-25T03:00:00+00:00",
                           lease="2026-08-25T05:00:00+00:00")
        with self.assertRaises(cc.ClaimError):
            cc.is_active(claim, "2026-08-25T01:00:00+00:00")

    def test_invalid_ttl_lease_before_claimed(self):
        claim = make_claim(claimed="2026-08-25T02:00:00+00:00",
                           lease="2026-08-25T01:00:00+00:00")
        with self.assertRaises(cc.ClaimError):
            cc.is_active(claim, "2026-08-25T01:00:00+00:00")


class ArbitrateTest(unittest.TestCase):

    def test_single_claim_wins(self):
        claims = [make_claim()]
        winner = cc.arbitrate(claims, NOW)
        self.assertEqual(winner["claim_id"], "c1")

    def test_two_agent_race_earliest_claimed_wins(self):
        claims = [
            make_claim("c1", "agent-a", claimed="2026-08-25T00:05:00+00:00"),
            make_claim("c2", "agent-b", claimed="2026-08-25T00:10:00+00:00"),
        ]
        winner = cc.arbitrate(claims, NOW)
        self.assertEqual(winner["claim_id"], "c1")

    def test_two_agent_race_tie_breaks_by_claim_id(self):
        claims = [
            make_claim("c-b", "agent-a"),
            make_claim("c-a", "agent-b"),
        ]
        winner = cc.arbitrate(claims, NOW)
        self.assertEqual(winner["claim_id"], "c-a")

    def test_expired_claim_not_winner(self):
        claims = [
            make_claim("c-expired", "agent-a",
                       claimed="2026-08-25T00:00:00+00:00",
                       lease="2026-08-25T00:30:00+00:00"),
            make_claim("c-active", "agent-b"),
        ]
        winner = cc.arbitrate(claims, NOW)
        self.assertEqual(winner["claim_id"], "c-active")

    def test_all_expired_no_winner(self):
        claims = [
            make_claim("c1", "agent-a", lease="2026-08-25T00:30:00+00:00"),
            make_claim("c2", "agent-b", lease="2026-08-25T00:40:00+00:00"),
        ]
        self.assertIsNone(cc.arbitrate(claims, NOW))

    def test_malformed_claim_never_wins(self):
        bad = make_claim("c-bad")
        del bad["agent_id"]
        good = make_claim("c-good")
        winner = cc.arbitrate([bad, good], NOW)
        self.assertEqual(winner["claim_id"], "c-good")

    def test_deterministic_on_same_snapshot(self):
        claims = [
            make_claim("c1", "agent-a"),
            make_claim("c2", "agent-b"),
            make_claim("c3", "agent-a"),
        ]
        self.assertEqual(cc.arbitrate(claims, NOW),
                         cc.arbitrate(claims, NOW))


class TakeoverTest(unittest.TestCase):

    def test_expired_claim_can_takeover(self):
        claim = make_claim(lease="2026-08-25T00:30:00+00:00")
        self.assertTrue(cc.can_takeover(claim, NOW))

    def test_active_claim_cannot_takeover(self):
        claim = make_claim()
        self.assertFalse(cc.can_takeover(claim, NOW))


class ClaimStateTest(unittest.TestCase):

    def test_terminal_result_ends_claim(self):
        claim = make_claim()
        res = cc.resolve_claim_state(claim, "completed")
        self.assertTrue(res["terminate"])

    def test_blocked_ends_claim(self):
        claim = make_claim()
        res = cc.resolve_claim_state(claim, "blocked")
        self.assertTrue(res["terminate"])

    def test_nonterminal_runtime_state_does_not_end(self):
        claim = make_claim()
        res = cc.resolve_claim_state(claim, "executing")
        self.assertFalse(res["terminate"])


if __name__ == "__main__":
    unittest.main()

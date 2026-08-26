"""Focused tests for the Claim/Lease v1 arbitration core + protocol helpers.

V3-AT02 (#2276): single claim, 2-agent race, expired+reclaim, malformed claim,
wrong/mixed package, future time / invalid ttl, remote main changed, round-trip
identity, lease renewal, hex SHA, UTC/offset ordering, bool-as-int, invalid
takeover.
"""
from __future__ import annotations

import copy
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
               lease="2026-08-25T02:00:00+00:00", round_no=1, **overrides):
    claim = {
        "schema_version": 1,
        "claim_id": claim_id,
        "agent_id": agent,
        "package_id": package,
        "claimed_at": claimed,
        "lease_until": lease,
        "remote_main_sha": SHA,
        "round": round_no,
    }
    claim.update(overrides)
    return claim


NOW = "2026-08-25T01:00:00+00:00"


class ValidateClaimTest(unittest.TestCase):

    def test_valid_claim_passes(self):
        self.assertTrue(cc.validate_claim(make_claim()))

    def test_wrapped_comment_valid(self):
        wrapped = {"huayan_claim": make_claim()}
        self.assertTrue(cc.validate_claim(wrapped))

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

    def test_non_hex_sha_fails_closed(self):
        claim = make_claim(remote_main_sha="z" * 40)
        with self.assertRaises(cc.ClaimError):
            cc.validate_claim(claim)

    def test_uppercase_hex_sha_accepted(self):
        claim = make_claim(remote_main_sha=("A" * 40))
        self.assertTrue(cc.validate_claim(claim))

    def test_bad_round_fails_closed(self):
        claim = make_claim()
        claim["round"] = 0
        with self.assertRaises(cc.ClaimError):
            cc.validate_claim(claim)

    def test_bool_schema_version_rejected(self):
        claim = make_claim(schema_version=True)
        with self.assertRaises(cc.ClaimError):
            cc.validate_claim(claim)

    def test_bool_round_rejected(self):
        claim = make_claim(round_no=True)
        with self.assertRaises(cc.ClaimError):
            cc.validate_claim(claim)

    def test_naive_timestamp_rejected(self):
        claim = make_claim(claimed="2026-08-25T00:00:00")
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

    def test_wrapped_comment_active(self):
        wrapped = {"huayan_claim": make_claim()}
        self.assertTrue(cc.is_active(wrapped, "2026-08-25T01:00:00+00:00"))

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

    def test_offset_normalization_orders_by_true_time(self):
        # 00:00 UTC == 01:00 +01:00 == 02:00 +02:00; all equal, tie by claim_id.
        claims = [
            make_claim("c-b", "agent-a", claimed="2026-08-25T01:00:00+01:00"),
            make_claim("c-a", "agent-b", claimed="2026-08-25T00:00:00+00:00"),
        ]
        winner = cc.arbitrate(claims, NOW)
        self.assertEqual(winner["claim_id"], "c-a")

    def test_offset_later_true_time_loses(self):
        # c1 at 00:00 UTC, c2 at 23:00 -10:00 == 09:00 UTC next-day-late;
        # c1 is earlier in true UTC time.
        claims = [
            make_claim("c1", "agent-a", claimed="2026-08-25T00:00:00+00:00"),
            make_claim("c2", "agent-b", claimed="2026-08-25T23:00:00-10:00"),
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

    def test_mixed_package_fails_closed(self):
        claims = [
            make_claim("c1", "agent-a", package="EP-1"),
            make_claim("c2", "agent-b", package="EP-2"),
        ]
        with self.assertRaises(cc.ClaimError) as ctx:
            cc.arbitrate(claims, NOW)
        self.assertIn("per-package", str(ctx.exception))

    def test_wrapped_mixed_package_fails_closed(self):
        claims = [
            {"huayan_claim": make_claim("c1", "agent-a", package="EP-1")},
            {"huayan_claim": make_claim("c2", "agent-b", package="EP-2")},
        ]
        with self.assertRaises(cc.ClaimError):
            cc.arbitrate(claims, NOW)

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

    def test_invalid_ttl_cannot_takeover(self):
        claim = make_claim(claimed="2026-08-25T02:00:00+00:00",
                           lease="2026-08-25T01:00:00+00:00")
        with self.assertRaises(cc.ClaimError):
            cc.can_takeover(claim, NOW)

    def test_future_claimed_cannot_takeover(self):
        claim = make_claim(claimed="2026-08-25T03:00:00+00:00",
                           lease="2026-08-25T05:00:00+00:00")
        with self.assertRaises(cc.ClaimError):
            cc.can_takeover(claim, NOW)


class RemoteMainSafetyTest(unittest.TestCase):

    def test_match_passes(self):
        claim = make_claim()
        self.assertTrue(cc.check_remote_main(claim, SHA))

    def test_changed_fails_closed(self):
        claim = make_claim()
        with self.assertRaises(cc.ClaimError) as ctx:
            cc.check_remote_main(claim, "a" * 40)
        self.assertIn("changed", str(ctx.exception))

    def test_invalid_supplied_sha_fails_closed(self):
        claim = make_claim()
        with self.assertRaises(cc.ClaimError):
            cc.check_remote_main(claim, "not-a-sha")


class RenewLeaseTest(unittest.TestCase):

    def test_renew_preserves_identity(self):
        claim = make_claim()
        new_lease = "2026-08-25T05:00:00+00:00"
        res = cc.renew_lease(claim, new_lease, NOW)
        renewed = res["claim"]
        self.assertTrue(res["verified"])
        self.assertEqual(renewed["claim_id"], claim["claim_id"])
        self.assertEqual(renewed["agent_id"], claim["agent_id"])
        self.assertEqual(renewed["package_id"], claim["package_id"])
        self.assertEqual(renewed["remote_main_sha"], SHA)
        self.assertEqual(renewed["lease_until"], new_lease)

    def test_renew_must_exceed_now(self):
        claim = make_claim()
        with self.assertRaises(cc.ClaimError):
            cc.renew_lease(claim, "2026-08-25T00:59:00+00:00", NOW)

    def test_renew_must_exceed_old_lease(self):
        claim = make_claim()
        with self.assertRaises(cc.ClaimError):
            cc.renew_lease(claim, "2026-08-25T01:30:00+00:00", NOW)

    def test_renew_must_exceed_claimed(self):
        claim = make_claim()
        with self.assertRaises(cc.ClaimError):
            cc.renew_lease(claim, "2026-08-25T00:00:30+00:00", NOW)


class RoundTripTest(unittest.TestCase):

    def test_identical_roundtrip_passes(self):
        claim = make_claim()
        self.assertTrue(cc.verify_roundtrip(claim, claim))

    def test_wrapped_reread_passes(self):
        claim = make_claim()
        wrapped = {"huayan_claim": dict(claim)}
        self.assertTrue(cc.verify_roundtrip(claim, wrapped))

    def test_identity_change_fails(self):
        claim = make_claim()
        altered = dict(claim)
        altered["agent_id"] = "someone-else"
        self.assertFalse(cc.verify_roundtrip(claim, altered))

    def test_lease_tamper_fails(self):
        claim = make_claim()
        altered = dict(claim)
        altered["lease_until"] = "2026-08-25T09:00:00+00:00"
        self.assertFalse(cc.verify_roundtrip(claim, altered))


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

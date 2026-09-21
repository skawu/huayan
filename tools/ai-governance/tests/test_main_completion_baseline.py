from __future__ import annotations

import inspect
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
REPO_ROOT = ROOT.parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import native_v2_owner as owner_adapter  # noqa: E402


class GitFlowTwoLevelTruthContractTest(unittest.TestCase):
    """F30: develop is Development Truth; main+Tag is Release Truth."""

    def test_git_review_rule_freezes_two_truth_levels(self) -> None:
        text = (REPO_ROOT / ".agents/rules/git-review-rules.md").read_text(
            encoding="utf-8")
        self.assertIn("Level 1 — Development Truth / 开发事实", text)
        self.assertIn("`develop` 是常态开发集成基线", text)
        self.assertIn("`DEVELOPMENT_COMPLETE != RELEASED`", text)
        self.assertIn("Level 2 — Release Truth / 发布事实", text)
        self.assertIn("`main` 是最稳定发布基线", text)
        self.assertIn("immutable annotated Tag", text)
        self.assertNotIn("`main` 是 Huayan 唯一 accepted project baseline", text)

    def test_branch_lifecycle_distinguishes_development_and_release(self) -> None:
        text = (REPO_ROOT / ".agents/skills/branch-lifecycle/SKILL.md").read_text(
            encoding="utf-8")
        self.assertIn("Git Flow two-level truth / Completion Gate", text)
        self.assertIn("feature/Atomic Task", text)
        self.assertIn("merge result 为 current develop ancestor", text)
        self.assertIn("merge result 为 current main ancestor", text)
        self.assertIn("main -> develop", text)
        self.assertIn("`ads-v4.0` annotated Tag", text)
        self.assertNotIn("合入 `develop` 仅能形成 `INTEGRATED_CANDIDATE`", text)

    def test_pre_activation_control_plane_remains_safe(self) -> None:
        # F30 corrects the Git Flow truth model before F28 creates develop and
        # the maintained stage-aware selector.  Until activation, the accepted
        # runtime control plane remains origin/main rather than guessing a
        # non-existent or repository-default development branch.
        root = (REPO_ROOT / "AGENTS.md").read_text(encoding="utf-8")
        rule = (REPO_ROOT / ".agents/rules/git-review-rules.md").read_text(
            encoding="utf-8")
        self.assertIn("Huayan 当前为 `origin/main`", root)
        self.assertIn("F28 #2812 完成 Git Flow activation 前", rule)
        self.assertIn("maintained stage-aware selector", rule)

    def test_existing_runtime_gate_is_conservative_until_f28_activation(self) -> None:
        # The runtime gate still proves real release-truth inclusion, and F28
        # (#2812) reads that truth branch from the Registry instead of a literal.
        source = inspect.getsource(owner_adapter._require_completion_facts)
        self.assertIn("pr_detail.get(\"merged\") is not True", source)
        self.assertIn("read_truth_ref_sha", source)
        self.assertIn("load_completion_policy()", source)
        self.assertIn("ancestry_status(merge_sha, main_sha", source)

    def test_release_truth_never_allows_tag_to_replace_main(self) -> None:
        rule = (REPO_ROOT / ".agents/rules/git-review-rules.md").read_text(
            encoding="utf-8")
        self.assertIn("Tag 不能替代 main inclusion", rule)
        self.assertIn("RELEASE_ACCEPTED", rule)
        self.assertIn("RELEASED", rule)


class F28StageAwareCompletionTruthTest(unittest.TestCase):
    """F28 (#2812): the ONE production stage-aware completion selector.

    Stage is a mode fact (exact ``refs/heads/develop`` readback) and never
    completion evidence; the Completion Level is a canonical Issue fact and is
    never inferred from the default branch, workspace, PR base, client,
    provider, model or runtime location.
    """

    RELEASE = "c" * 40
    DEVELOP = "d" * 40

    def _refs(self, *shas):
        return [{"ref": f"refs/heads/{'develop' if i == 0 else 'other'}",
                 "object": {"sha": sha}} for i, sha in enumerate(shas)]

    def _tag(self, **over):
        base = dict(name="ads-v4.0", ref="refs/tags/ads-v4.0",
                    object_sha="e" * 40, object_type="tag",
                    target_commit=self.RELEASE)
        base.update(over)
        return owner_adapter.TagIdentity(**base)

    # --- stage selection -------------------------------------------------- #
    def test_develop_readback_selects_the_stage(self) -> None:
        self.assertEqual(owner_adapter.PRE_ACTIVATION_STAGE,
                         owner_adapter.resolve_completion_stage([]))
        self.assertEqual(owner_adapter.PRE_ACTIVATION_STAGE,
                         owner_adapter.resolve_completion_stage(
                             self._refs(self.DEVELOP)[1:]))
        self.assertEqual(owner_adapter.POST_ACTIVATION_STAGE,
                         owner_adapter.resolve_completion_stage(
                             self._refs(self.DEVELOP)))
        self.assertEqual(self.DEVELOP,
                         owner_adapter.develop_ref_sha(self._refs(self.DEVELOP)))
        with self.assertRaises(owner_adapter.CompletionTruthError):
            owner_adapter.resolve_completion_stage(
                [{"ref": "refs/heads/develop", "object": {"sha": self.DEVELOP}},
                 {"ref": "refs/heads/develop", "object": {"sha": self.DEVELOP}}])
        with self.assertRaises(owner_adapter.CompletionTruthError):
            owner_adapter.read_develop_refs(lambda cmd, ctx: {"ref": "x"})

    def test_completion_level_fact_is_strict(self) -> None:
        self.assertEqual("development",
                         owner_adapter.parse_completion_level(
                             "Completion Level: development\n"))
        self.assertEqual("release-accepted",
                         owner_adapter.parse_completion_level(
                             "Completion Level: release-accepted"))
        for body in ("", "completion level: unknown", "Completion Level:"):
            with self.subTest(body=body):
                self.assertIn(owner_adapter.parse_completion_level(body),
                              (None, "unknown"))

    # --- 1..4 PASS --------------------------------------------------------- #
    def test_pre_activation_still_requires_the_real_main_proof(self) -> None:
        proven = owner_adapter.evaluate_completion_truth(
            stage=owner_adapter.PRE_ACTIVATION_STAGE, completion_level=None,
            merged_in_truth=True, result_chain_exact=True)
        self.assertTrue(proven.ok)
        self.assertEqual("PRE_ACTIVATION_MAIN", proven.mode)
        # an absent develop ref is NOT completion evidence by itself
        unproven = owner_adapter.evaluate_completion_truth(
            stage=owner_adapter.PRE_ACTIVATION_STAGE, completion_level=None,
            merged_in_truth=False, result_chain_exact=True)
        self.assertFalse(unproven.ok)

    def test_development_release_accepted_and_released_pass(self) -> None:
        development = owner_adapter.evaluate_completion_truth(
            stage=owner_adapter.POST_ACTIVATION_STAGE,
            completion_level="development", merged_in_truth=True,
            result_chain_exact=True)
        self.assertTrue(development.ok)
        self.assertEqual("DEVELOPMENT_COMPLETE", development.mode)
        accepted = owner_adapter.evaluate_completion_truth(
            stage=owner_adapter.POST_ACTIVATION_STAGE,
            completion_level="release-accepted", merged_in_truth=True,
            result_chain_exact=True)
        self.assertTrue(accepted.ok)
        self.assertEqual("RELEASE_ACCEPTED", accepted.mode)
        released = owner_adapter.evaluate_completion_truth(
            stage=owner_adapter.POST_ACTIVATION_STAGE,
            completion_level="released", merged_in_truth=True,
            result_chain_exact=True, tag=self._tag(),
            release_commit=self.RELEASE)
        self.assertTrue(released.ok)
        self.assertEqual("RELEASED", released.mode)

    # --- 5..15 FAIL ------------------------------------------------------- #
    def test_negative_completion_matrix(self) -> None:
        post = owner_adapter.POST_ACTIVATION_STAGE
        cases = {
            "missing-level": dict(completion_level=None, merged_in_truth=True),
            "unknown-level": dict(completion_level="shipped",
                                  merged_in_truth=True),
            "development-not-in-develop": dict(completion_level="development",
                                               merged_in_truth=False),
            "release-not-in-main": dict(completion_level="release-accepted",
                                        merged_in_truth=False),
            "released-missing-tag": dict(completion_level="released",
                                         merged_in_truth=True, tag=None),
            "released-missing-ref": dict(
                completion_level="released", merged_in_truth=True,
                tag=self._tag(ref="")),
            "released-lightweight": dict(
                completion_level="released", merged_in_truth=True,
                tag=self._tag(object_type="commit")),
            "released-wrong-commit": dict(
                completion_level="released", merged_in_truth=True,
                tag=self._tag(target_commit="f" * 40)),
            "released-not-in-main": dict(
                completion_level="released", merged_in_truth=False,
                tag=self._tag()),
            "released-incomplete-identity": dict(
                completion_level="released", merged_in_truth=True,
                tag=self._tag(object_sha="")),
        }
        for label, fields in cases.items():
            with self.subTest(case=label):
                truth = owner_adapter.evaluate_completion_truth(
                    stage=post, result_chain_exact=True,
                    release_commit=self.RELEASE, **fields)
                self.assertFalse(truth.ok)
        # released never accepts a mismatched release commit binding
        self.assertFalse(owner_adapter.evaluate_completion_truth(
            stage=post, completion_level="released", merged_in_truth=True,
            result_chain_exact=True, tag=self._tag(),
            release_commit="9" * 40).ok)

    def test_tag_readback_fails_closed(self) -> None:
        for label, payload in {
            "unknown-ref": {},
            "mismatched-ref": {"ref": "refs/tags/v9.9.9.9",
                               "object": {"sha": "a" * 40, "type": "tag"}},
            "missing-object": {"ref": "refs/tags/ads-v4.0", "object": {}},
            "malformed-type": {"ref": "refs/tags/ads-v4.0",
                               "object": {"sha": "a" * 40, "type": "blob"}},
        }.items():
            with self.subTest(case=label):
                with self.assertRaises(owner_adapter.CompletionTruthError):
                    owner_adapter.read_tag_identity(
                        "ads-v4.0", lambda cmd, ctx: payload)
        lightweight = owner_adapter.read_tag_identity(
            "ads-v4.0", lambda cmd, ctx: {"ref": "refs/tags/ads-v4.0",
                                          "object": {"sha": "a" * 40,
                                                     "type": "commit"}})
        self.assertEqual("commit", lightweight.object_type)
        self.assertFalse(lightweight.object_type == "tag"
                         and lightweight.target_commit == self.RELEASE)
        with self.assertRaises(owner_adapter.CompletionTruthError):
            owner_adapter.read_tag_identity("", lambda cmd, ctx: {})
        malformed = {"ref": "refs/tags/ads-v4.0",
                     "object": {"sha": "a" * 40, "type": "tag"}}
        with self.assertRaises(owner_adapter.CompletionTruthError):
            owner_adapter.read_tag_identity(
                "ads-v4.0",
                lambda cmd, ctx: malformed if "git/ref" in cmd[-1] else "junk")

    def test_production_path_is_wired_to_the_single_selector(self) -> None:
        source = inspect.getsource(owner_adapter._require_completion_facts)
        for token in ("load_completion_policy(", "read_develop_refs(",
                      "resolve_completion_stage(", "parse_completion_level(",
                      "evaluate_completion_truth(", "read_tag_identity(",
                      "read_truth_ref_sha(", "ancestry_status(merge_sha, main_sha"):
            with self.subTest(token=token):
                self.assertIn(token, source)
        # develop inclusion uses the SAME selector, never a second judgement
        self.assertIn("ancestry_status(merge_sha, truth_sha", source)
        self.assertNotIn("evaluate_completion_truth_owner", source)
        # F28 (#2812) §31/§35: no truth-branch literal and the release binding
        # is the exact delivery merge commit, never an unrelated main tip.
        self.assertNotIn('"develop"', source)
        self.assertIn("release_commit=merge_sha", source)


if __name__ == "__main__":
    unittest.main()

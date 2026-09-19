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
        # The current Native-v2 completion adapter still proves main ancestry.
        # F30 intentionally does not invent a second lifecycle/store in this
        # correction. F28 owns the branch-aware runtime projection when develop
        # is created and activated.
        source = inspect.getsource(owner_adapter._require_completion_facts)
        self.assertIn("pr_detail.get(\"merged\") is not True", source)
        self.assertIn("fetch_remote_main_sha", source)
        self.assertIn("ancestry_status(merge_sha, main_sha", source)

    def test_release_truth_never_allows_tag_to_replace_main(self) -> None:
        rule = (REPO_ROOT / ".agents/rules/git-review-rules.md").read_text(
            encoding="utf-8")
        self.assertIn("Tag 不能替代 main inclusion", rule)
        self.assertIn("RELEASE_ACCEPTED", rule)
        self.assertIn("RELEASED", rule)


if __name__ == "__main__":
    unittest.main()

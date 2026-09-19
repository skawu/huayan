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


class MainCompletionBaselineContractTest(unittest.TestCase):
    """F29: main is the only accepted/completion baseline."""

    def test_root_contract_keeps_origin_main_as_accepted_control_plane(self) -> None:
        text = (REPO_ROOT / "AGENTS.md").read_text(encoding="utf-8")
        self.assertIn("Huayan 当前为 `origin/main`", text)
        self.assertIn("工作分支只承载候选源码", text)
        self.assertNotIn("accepted control plane = `origin/develop`", text)

    def test_git_review_rule_forbids_completion_before_main(self) -> None:
        text = (REPO_ROOT / ".agents/rules/git-review-rules.md").read_text(
            encoding="utf-8")
        self.assertIn("`main` 是 Huayan 唯一 accepted project baseline", text)
        self.assertIn("`INTEGRATED_CANDIDATE`", text)
        self.assertIn("Acceptance 不是 Completion", text)
        self.assertIn("merge result 是 current `main` 的可证明 ancestor", text)

    def test_branch_lifecycle_keeps_develop_non_terminal(self) -> None:
        text = (REPO_ROOT / ".agents/skills/branch-lifecycle/SKILL.md").read_text(
            encoding="utf-8")
        self.assertIn("Main baseline / Completion Gate", text)
        self.assertIn("合入 `develop` 仅能形成 `INTEGRATED_CANDIDATE`", text)
        self.assertIn("ADS accepted control plane 始终读取 accepted `origin/main`", text)

    def test_runtime_completion_requires_current_main_ancestry(self) -> None:
        source = inspect.getsource(owner_adapter._require_completion_facts)
        self.assertIn("pr_detail.get(\"merged\") is not True", source)
        self.assertIn("fetch_remote_main_sha", source)
        self.assertIn("ancestry_status(merge_sha, main_sha", source)
        self.assertIn("merge_sha is not a proven ancestor of current main", source)

    def test_existing_behavioral_suite_covers_unmerged_and_non_main(self) -> None:
        text = (REPO_ROOT / "tools/ai-governance/tests/test_task_evaluation.py").read_text(
            encoding="utf-8")
        self.assertIn("def test_unmerged_pr_blocks", text)
        self.assertIn("def test_non_ancestor_merge_blocks", text)


if __name__ == "__main__":
    unittest.main()

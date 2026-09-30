from __future__ import annotations

import inspect
import json
from pathlib import Path
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
REPO_ROOT = ROOT.parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import native_v2  # noqa: E402


class NativeV2StageAwareCarrierContractTest(unittest.TestCase):
    """#2945: Native-v2 must consume the accepted Git policy, not a main-only clone."""

    def _git_policy(self) -> dict:
        registry = json.loads(
            (REPO_ROOT / ".agents" / "registry.json").read_text(encoding="utf-8")
        )
        return dict(registry["governance_policies"]["git_policy"])

    def test_repository_policy_declares_development_truth_and_grandfathering(self) -> None:
        policy = self._git_policy()
        self.assertEqual("develop", policy["development_truth_branch"])
        self.assertEqual("main", policy["release_truth_branch"])
        self.assertIs(True, policy["existing_branches_grandfathered"])

    def test_build_resolver_input_does_not_hardcode_main_as_delivery_base(self) -> None:
        source = inspect.getsource(native_v2.build_resolver_input)
        self.assertNotIn('default_branch = "main"', source)
        self.assertNotIn("default_branch = 'main'", source)

    def test_correction_pr_discovery_is_not_limited_to_derived_governance_branch(self) -> None:
        source = inspect.getsource(native_v2.fetch_open_task_prs)
        # A correction generation already carries exact PR + reviewed_head
        # authority.  Looking only at canonical_branch_for(control) makes an
        # Owner-authorized, policy-grandfathered feature carrier invisible.
        self.assertIn("control.correction", source)
        self.assertIn("correction", source.lower())

    def test_remote_truth_reader_is_not_main_only_for_post_activation_work(self) -> None:
        source = inspect.getsource(native_v2.build_resolver_input)
        # The accepted bootstrap already owns stage-aware development truth.
        # Native-v2 must consume that policy/projection rather than selecting a
        # second unconditional main truth for feature->develop development.
        self.assertNotIn("fetch_remote_main_sha", source)


if __name__ == "__main__":
    unittest.main()

"""#2687 R2: repository/project identity is resolvable, injectable, and not
hard-coded across canonical production consumers.

Zero network: this only inspects the profile and the consumer sources.
"""

from __future__ import annotations

import os
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from agent_governance import repository_profile as rp  # noqa: E402

#: Canonical production consumers in the Developer + Owner execution path.
#: Legacy read-only CLIs may keep an argparse default; these may not.
CONSUMERS = (
    "native_v2.py",
    "native_v2_owner.py",
    "native_v2_execute.py",
    "native_v2_production_session.py",
    "owner_v2.py",
    "_bootstrap_remote_main_impl.py",
    "self_discovery.py",
    "agent_governance/ready_admission.py",
    "agent_governance/runtime_gate.py",
)


class RepositoryProfileTest(unittest.TestCase):
    def setUp(self):
        self._saved = {key: os.environ.get(key)
                       for key in (rp.ENV_REPOSITORY, rp.ENV_PROJECT_NUMBER)}

    def tearDown(self):
        for key, value in self._saved.items():
            if value is None:
                os.environ.pop(key, None)
            else:
                os.environ[key] = value

    def test_default_profile_is_the_huayan_execution_profile(self):
        profile = rp.resolve_profile()
        self.assertEqual(rp.DEFAULT_REPOSITORY, profile.repository)
        self.assertEqual(rp.DEFAULT_PROJECT_NUMBER, profile.project_number)

    def test_owner_and_name_split(self):
        profile = rp.resolve_profile(repository="acme/widgets")
        self.assertEqual("acme", profile.owner)
        self.assertEqual("widgets", profile.name)
        self.assertEqual(("acme", "widgets"), profile.owner_repo)

    def test_explicit_argument_beats_environment(self):
        os.environ[rp.ENV_REPOSITORY] = "env/from-env"
        self.assertEqual("acme/widgets",
                         rp.resolve_profile(repository="acme/widgets").repository)

    def test_environment_override_needs_no_code_edit(self):
        os.environ[rp.ENV_REPOSITORY] = "demo/other-project"
        os.environ[rp.ENV_PROJECT_NUMBER] = "7"
        profile = rp.resolve_profile()
        self.assertEqual("demo/other-project", profile.repository)
        self.assertEqual(7, profile.project_number)

    def test_invalid_identity_is_rejected(self):
        for bad in ("", "noslash", "/x", "x/", "a/b/c"):
            with self.subTest(bad=bad):
                with self.assertRaises(ValueError):
                    rp.resolve_profile(repository=bad)

    def test_non_numeric_project_env_falls_back_to_default(self):
        os.environ[rp.ENV_PROJECT_NUMBER] = "not-a-number"
        self.assertEqual(rp.DEFAULT_PROJECT_NUMBER,
                         rp.resolve_profile().project_number)

    def test_production_consumers_do_not_hardcode_the_repository(self):
        offenders = []
        for rel in CONSUMERS:
            path = ROOT / rel
            self.assertTrue(path.exists(), f"consumer missing: {rel}")
            for number, line in enumerate(
                    path.read_text(encoding="utf-8").splitlines(), 1):
                stripped = line.strip()
                if stripped.startswith(("#", "*", '"""', "'")):
                    continue
                if '"skawu/huayan"' in line or "'skawu/huayan'" in line:
                    offenders.append(f"{rel}:{number}")
        self.assertEqual([], offenders,
                         f"production consumers must resolve identity through "
                         f"repository_profile, not embed it: {offenders}")


if __name__ == "__main__":
    unittest.main()

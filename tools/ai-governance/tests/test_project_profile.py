import json
import tempfile
import unittest
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))

from agent_governance.project_profile import (  # noqa: E402
    ProjectProfileError, load_profile, validate_profile,
)


class ProjectProfileContractTest(unittest.TestCase):
    def _write(self, value):
        handle = tempfile.NamedTemporaryFile("w", suffix=".json",
                                             encoding="utf-8", delete=False)
        with handle:
            json.dump(value, handle)
        self.addCleanup(lambda: Path(handle.name).unlink(missing_ok=True))
        return handle.name

    def test_profile_is_project_driven_and_projectv2_optional(self):
        path = self._write({
            "schema_version": 1,
            "project": {"id": "hyremote", "name": "HyRemote"},
            "repository": {"full_name": "skawu/HyRemote",
                           "default_branch": "main"},
            "github_project": None,
            "authority_roles": {"developer": "owner-approved-developer"},
            "execution": {"carrier_namespace": "ai_execution"},
            "validation_profiles": {"governance": "profile-check"},
            "build_profiles": {"cpp": "profile-build"},
        })
        profile = load_profile(path)
        self.assertEqual("hyremote", profile.project_id)
        self.assertEqual("skawu/HyRemote", profile.repository_full_name)
        self.assertIsNone(profile.project_number)
        self.assertEqual("ai_execution",
                         profile.execution["carrier_namespace"])
        self.assertEqual("profile-check",
                         profile.validation_profile("governance"))
        self.assertEqual("profile-build",
                         profile.build_profile("cpp"))

    def test_invalid_profile_fails_closed(self):
        path = self._write({
            "schema_version": 1,
            "project": {"id": "x"},
            "repository": {"full_name": "not-a-repository",
                           "default_branch": "main"},
            "execution": {"carrier_namespace": "ai_execution"},
        })
        with self.assertRaises(ProjectProfileError):
            validate_profile(path)


if __name__ == "__main__":
    unittest.main()
